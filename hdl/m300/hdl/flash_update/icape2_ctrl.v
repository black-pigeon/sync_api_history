`timescale 1ns / 1ps
`default_nettype none

// 7-series ICAP warm-boot controller.
//
// For SPI 32-bit address mode, WBSTAR[23:0] carries flash address [31:8].
// Consequently a MultiBoot image must start on a 256-byte boundary and must
// contain the normal write_cfgmem padding/header at that address.
module multiboot_cdc_ctrl #(
    parameter [31:0] DEVICE_ID = 32'h0363_6093
) (
    input  wire        src_clk,
    input  wire        src_rst_n,
    input  wire        icap_clk,
    input  wire        multiboot_start,
    input  wire [31:0] multiboot_addr,
    output wire        busy
);

    reg         request_pending;
    reg  [31:0] request_addr;
    (* ASYNC_REG = "TRUE" *) reg [1:0] busy_sync;

    (* ASYNC_REG = "TRUE" *) reg [1:0] icap_reset_sync;
    (* ASYNC_REG = "TRUE" *) reg [1:0] request_sync;
    (* ASYNC_REG = "TRUE" *) reg [31:0] request_addr_sync1;
    (* ASYNC_REG = "TRUE" *) reg [31:0] request_addr_sync2;
    reg request_seen;

    wire icap_rst_n = icap_reset_sync[1];
    wire controller_busy;
    wire controller_start = request_sync[1] && !request_seen &&
                            !controller_busy;

    // Hold the address and request level until the destination controller has
    // acknowledged it by asserting busy.  This converts the one-cycle XDMA
    // register pulse into a request that cannot be missed by the 40 MHz clock.
    always @(posedge src_clk) begin
        if (!src_rst_n) begin
            request_pending <= 1'b0;
            request_addr <= 32'd0;
            busy_sync <= 2'b00;
        end else begin
            busy_sync <= {busy_sync[0], controller_busy};

            if (multiboot_start && !request_pending && !busy_sync[1]) begin
                request_pending <= 1'b1;
                request_addr <= multiboot_addr;
            end else if (busy_sync[1]) begin
                request_pending <= 1'b0;
            end
        end
    end

    assign busy = request_pending || busy_sync[1];

    // Asynchronously assert and synchronously release reset in the ICAP
    // domain.  The request and its held address then pass through matching
    // two-stage synchronizers before the destination accepts them.
    always @(posedge icap_clk or negedge src_rst_n) begin
        if (!src_rst_n)
            icap_reset_sync <= 2'b00;
        else
            icap_reset_sync <= {icap_reset_sync[0], 1'b1};
    end

    always @(posedge icap_clk) begin
        if (!icap_rst_n) begin
            request_sync <= 2'b00;
            request_addr_sync1 <= 32'd0;
            request_addr_sync2 <= 32'd0;
            request_seen <= 1'b0;
        end else begin
            request_sync <= {request_sync[0], request_pending};
            request_addr_sync1 <= request_addr;
            request_addr_sync2 <= request_addr_sync1;

            if (!request_sync[1])
                request_seen <= 1'b0;
            else if (controller_start)
                request_seen <= 1'b1;
        end
    end

    multiboot_ctrl #(
        .DEVICE_ID(DEVICE_ID)
    ) u_multiboot_ctrl (
        .clk(icap_clk),
        .rst_n(icap_rst_n),
        .multiboot_start(controller_start),
        .multiboot_addr(request_addr_sync2),
        .busy(controller_busy)
    );

endmodule

module multiboot_ctrl #(
    // XC7A200T.  DEVICE_ID is used only by the UNISIM simulation model.
    parameter [31:0] DEVICE_ID = 32'h0363_6093
) (
    input  wire        clk,
    input  wire        rst_n,
    input  wire        multiboot_start,
    input  wire [31:0] multiboot_addr,
    output wire        busy
);

    localparam [3:0] S_IDLE      = 4'd0;
    localparam [3:0] S_DUMMY     = 4'd1;
    localparam [3:0] S_SYNC      = 4'd2;
    localparam [3:0] S_NOOP1     = 4'd3;
    localparam [3:0] S_WR_WBSTAR = 4'd4;
    localparam [3:0] S_WBSTAR    = 4'd5;
    localparam [3:0] S_WR_CMD    = 4'd6;
    localparam [3:0] S_IPROG     = 4'd7;
    localparam [3:0] S_NOOP2     = 4'd8;
    localparam [3:0] S_STOP      = 4'd9;

    reg  [3:0]  state;
    reg  [31:0] target_addr;
    reg  [31:0] icap_word;
    reg         icap_csib;
    reg         icap_rdwrb;
    wire [31:0] icap_i;
    wire [31:0] icap_o;

    // ICAPE2 expects every byte to be bit-reversed.
    function [31:0] icap_bitswap;
        input [31:0] value;
        integer byte_index;
        integer bit_index;
        begin
            for (byte_index = 0; byte_index < 4; byte_index = byte_index + 1)
                for (bit_index = 0; bit_index < 8; bit_index = bit_index + 1)
                    icap_bitswap[(byte_index * 8) + bit_index] =
                        value[(byte_index * 8) + (7 - bit_index)];
        end
    endfunction

    assign busy = (state != S_IDLE);
    assign icap_i = icap_bitswap(icap_word);

    ICAPE2 #(
        .DEVICE_ID(DEVICE_ID),
        .ICAP_WIDTH("X32"),
        .SIM_CFG_FILE_NAME("NONE")
    ) u_icape2 (
        .O(icap_o),
        .CLK(clk),
        .CSIB(icap_csib),
        .I(icap_i),
        .RDWRB(icap_rdwrb)
    );

    always @(posedge clk) begin
        if (!rst_n) begin
            state       <= S_IDLE;
            target_addr <= 32'd0;
        end else begin
            case (state)
            S_IDLE: begin
                if (multiboot_start) begin
                    // WBSTAR cannot represent address bits [7:0].
                    target_addr <= {multiboot_addr[31:8], 8'h00};
                    state <= S_DUMMY;
                end
            end
            S_DUMMY:     state <= S_SYNC;
            S_SYNC:      state <= S_NOOP1;
            S_NOOP1:     state <= S_WR_WBSTAR;
            S_WR_WBSTAR: state <= S_WBSTAR;
            S_WBSTAR:    state <= S_WR_CMD;
            S_WR_CMD:    state <= S_IPROG;
            S_IPROG:     state <= S_NOOP2;
            S_NOOP2:     state <= S_STOP;
            S_STOP:      state <= S_IDLE;
            default:     state <= S_IDLE;
            endcase
        end
    end

    always @(*) begin
        icap_word  = 32'h0000_0000;
        icap_csib  = 1'b1;
        icap_rdwrb = 1'b1;

        case (state)
        S_DUMMY: begin
            icap_word  = 32'hffff_ffff;
            icap_csib  = 1'b0;
            icap_rdwrb = 1'b0;
        end
        S_SYNC: begin
            icap_word  = 32'haa99_5566;
            icap_csib  = 1'b0;
            icap_rdwrb = 1'b0;
        end
        S_NOOP1, S_NOOP2: begin
            icap_word  = 32'h2000_0000;
            icap_csib  = 1'b0;
            icap_rdwrb = 1'b0;
        end
        S_WR_WBSTAR: begin
            icap_word  = 32'h3002_0001;
            icap_csib  = 1'b0;
            icap_rdwrb = 1'b0;
        end
        S_WBSTAR: begin
            // RS[1:0] and reserved bits are zero; use address[31:8].
            icap_word  = {8'h00, target_addr[31:8]};
            icap_csib  = 1'b0;
            icap_rdwrb = 1'b0;
        end
        S_WR_CMD: begin
            icap_word  = 32'h3000_8001;
            icap_csib  = 1'b0;
            icap_rdwrb = 1'b0;
        end
        S_IPROG: begin
            icap_word  = 32'h0000_000f;
            icap_csib  = 1'b0;
            icap_rdwrb = 1'b0;
        end
        default: begin
        end
        endcase
    end

endmodule

`default_nettype wire
