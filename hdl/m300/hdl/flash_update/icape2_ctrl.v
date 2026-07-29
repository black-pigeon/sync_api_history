`timescale 1ns / 1ps
`default_nettype none

// 7-series ICAP warm-boot controller.
//
// For SPI 32-bit address mode, WBSTAR[23:0] carries flash address [31:8].
// Consequently a MultiBoot image must start on a 256-byte boundary and must
// contain the normal write_cfgmem padding/header at that address.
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
