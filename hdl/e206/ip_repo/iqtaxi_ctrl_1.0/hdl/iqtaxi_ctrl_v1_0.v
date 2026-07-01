`default_nettype none
`timescale 1 ns / 1 ps

module iqtaxi_ctrl_v1_0 #(
    parameter integer C_S_AXI_DATA_WIDTH = 32,
    parameter integer C_S_AXI_ADDR_WIDTH = 8
) (
    output wire        core_enable,
    output wire        soft_reset,

    output wire        rx_enable,
    output wire        rx_resetn,
    output reg         rx_start,
    output reg         rx_stop,
    output reg         rx_clear_status,
    output wire [7:0]  rx_channel_enable,
    output wire [7:0]  rx_sample_bytes,
    output wire [7:0]  rx_sample_format,
    output wire [31:0] rx_packet_bytes,
    input  wire        rx_ready,
    input  wire        rx_active,
    input  wire        rx_overflow,
    input  wire        rx_fifo_full,
    input  wire        rx_fifo_empty,
    input  wire [31:0] rx_transfer_count,

    output wire        tx_enable,
    output wire        tx_resetn,
    output reg         tx_start,
    output reg         tx_stop,
    output reg         tx_clear_status,
    output wire [7:0]  tx_channel_enable,
    output wire [7:0]  tx_sample_bytes,
    output wire [7:0]  tx_sample_format,
    output wire [31:0] tx_packet_bytes,
    input  wire        tx_ready,
    input  wire        tx_active,
    input  wire        tx_underflow,
    input  wire        tx_fifo_full,
    input  wire        tx_fifo_empty,
    input  wire [31:0] tx_transfer_count,

    output wire        irq,

    input  wire                                S_AXI_ACLK,
    input  wire                                S_AXI_ARESETN,
    input  wire [C_S_AXI_ADDR_WIDTH-1:0]       S_AXI_AWADDR,
    input  wire [2:0]                          S_AXI_AWPROT,
    input  wire                                S_AXI_AWVALID,
    output wire                                S_AXI_AWREADY,
    input  wire [C_S_AXI_DATA_WIDTH-1:0]       S_AXI_WDATA,
    input  wire [(C_S_AXI_DATA_WIDTH/8)-1:0]   S_AXI_WSTRB,
    input  wire                                S_AXI_WVALID,
    output wire                                S_AXI_WREADY,
    output wire [1:0]                          S_AXI_BRESP,
    output wire                                S_AXI_BVALID,
    input  wire                                S_AXI_BREADY,
    input  wire [C_S_AXI_ADDR_WIDTH-1:0]       S_AXI_ARADDR,
    input  wire [2:0]                          S_AXI_ARPROT,
    input  wire                                S_AXI_ARVALID,
    output wire                                S_AXI_ARREADY,
    output wire [C_S_AXI_DATA_WIDTH-1:0]       S_AXI_RDATA,
    output wire [1:0]                          S_AXI_RRESP,
    output wire                                S_AXI_RVALID,
    input  wire                                S_AXI_RREADY
);

    localparam [31:0] CORE_ID      = 32'h49515458; // "IQTX"
    localparam [31:0] CORE_VERSION = 32'h0001_0000;

    localparam [7:0] REG_CORE_ID       = 8'h00;
    localparam [7:0] REG_CORE_VERSION  = 8'h04;
    localparam [7:0] REG_SCRATCH       = 8'h08;
    localparam [7:0] REG_GLOBAL_CTRL   = 8'h0c;
    localparam [7:0] REG_IRQ_STATUS    = 8'h10;
    localparam [7:0] REG_IRQ_ENABLE    = 8'h14;
    localparam [7:0] REG_IRQ_PENDING   = 8'h18;

    localparam [7:0] REG_RX_CTRL       = 8'h20;
    localparam [7:0] REG_RX_CONFIG     = 8'h24;
    localparam [7:0] REG_RX_PKT_BYTES  = 8'h28;
    localparam [7:0] REG_RX_STATUS     = 8'h2c;
    localparam [7:0] REG_RX_XFER_COUNT = 8'h30;
    localparam [7:0] REG_RX_ERR_COUNT  = 8'h34;

    localparam [7:0] REG_TX_CTRL       = 8'h40;
    localparam [7:0] REG_TX_CONFIG     = 8'h44;
    localparam [7:0] REG_TX_PKT_BYTES  = 8'h48;
    localparam [7:0] REG_TX_STATUS     = 8'h4c;
    localparam [7:0] REG_TX_XFER_COUNT = 8'h50;
    localparam [7:0] REG_TX_ERR_COUNT  = 8'h54;

    localparam [31:0] IRQ_RX_OVERFLOW  = 32'h0000_0001;
    localparam [31:0] IRQ_TX_UNDERFLOW = 32'h0000_0002;

    reg [C_S_AXI_ADDR_WIDTH-1:0] axi_awaddr;
    reg                          axi_awready;
    reg                          axi_wready;
    reg [1:0]                    axi_bresp;
    reg                          axi_bvalid;
    reg [C_S_AXI_ADDR_WIDTH-1:0] axi_araddr;
    reg                          axi_arready;
    reg [C_S_AXI_DATA_WIDTH-1:0] axi_rdata;
    reg [1:0]                    axi_rresp;
    reg                          axi_rvalid;
    reg                          aw_en;

    reg [31:0] scratch_reg;
    reg [31:0] global_ctrl_reg;
    reg [31:0] irq_status_reg;
    reg [31:0] irq_enable_reg;
    reg [31:0] rx_ctrl_reg;
    reg [31:0] rx_config_reg;
    reg [31:0] rx_packet_bytes_reg;
    reg [31:0] rx_error_count_reg;
    reg [31:0] tx_ctrl_reg;
    reg [31:0] tx_config_reg;
    reg [31:0] tx_packet_bytes_reg;
    reg [31:0] tx_error_count_reg;

    reg rx_overflow_d;
    reg tx_underflow_d;

    wire slv_reg_wren;
    wire slv_reg_rden;
    wire rx_overflow_rise;
    wire tx_underflow_rise;
    wire [31:0] irq_events;
    wire [31:0] irq_pending;
    wire [7:0] wr_addr;
    wire [7:0] rd_addr;

    function [31:0] apply_wstrb;
        input [31:0] old_value;
        input [31:0] new_value;
        input [(C_S_AXI_DATA_WIDTH/8)-1:0] strb;
        integer i;
        begin
            apply_wstrb = old_value;
            for (i = 0; i < (C_S_AXI_DATA_WIDTH/8); i = i + 1) begin
                if (strb[i]) begin
                    apply_wstrb[(i*8) +: 8] = new_value[(i*8) +: 8];
                end
            end
        end
    endfunction

    assign S_AXI_AWREADY = axi_awready;
    assign S_AXI_WREADY  = axi_wready;
    assign S_AXI_BRESP   = axi_bresp;
    assign S_AXI_BVALID  = axi_bvalid;
    assign S_AXI_ARREADY = axi_arready;
    assign S_AXI_RDATA   = axi_rdata;
    assign S_AXI_RRESP   = axi_rresp;
    assign S_AXI_RVALID  = axi_rvalid;

    assign wr_addr = axi_awaddr[7:0];
    assign rd_addr = axi_araddr[7:0];

    assign slv_reg_wren = axi_wready && S_AXI_WVALID && axi_awready && S_AXI_AWVALID;
    assign slv_reg_rden = axi_arready && S_AXI_ARVALID && !axi_rvalid;

    assign rx_overflow_rise = rx_overflow && !rx_overflow_d;
    assign tx_underflow_rise = tx_underflow && !tx_underflow_d;
    assign irq_events = ({32{rx_overflow_rise}} & IRQ_RX_OVERFLOW) |
                        ({32{tx_underflow_rise}} & IRQ_TX_UNDERFLOW);
    assign irq_pending = irq_status_reg & irq_enable_reg;
    assign irq = |irq_pending;

    assign core_enable = global_ctrl_reg[0];
    assign soft_reset = global_ctrl_reg[1];

    assign rx_enable = rx_ctrl_reg[0];
    assign rx_resetn = rx_ctrl_reg[1];
    assign rx_channel_enable = rx_config_reg[7:0];
    assign rx_sample_bytes = rx_config_reg[15:8];
    assign rx_sample_format = rx_config_reg[23:16];
    assign rx_packet_bytes = rx_packet_bytes_reg;

    assign tx_enable = tx_ctrl_reg[0];
    assign tx_resetn = tx_ctrl_reg[1];
    assign tx_channel_enable = tx_config_reg[7:0];
    assign tx_sample_bytes = tx_config_reg[15:8];
    assign tx_sample_format = tx_config_reg[23:16];
    assign tx_packet_bytes = tx_packet_bytes_reg;

    always @(posedge S_AXI_ACLK) begin
        if (!S_AXI_ARESETN) begin
            axi_awready <= 1'b0;
            aw_en <= 1'b1;
        end else if (!axi_awready && S_AXI_AWVALID && S_AXI_WVALID && aw_en) begin
            axi_awready <= 1'b1;
            aw_en <= 1'b0;
        end else if (S_AXI_BREADY && axi_bvalid) begin
            axi_awready <= 1'b0;
            aw_en <= 1'b1;
        end else begin
            axi_awready <= 1'b0;
        end
    end

    always @(posedge S_AXI_ACLK) begin
        if (!S_AXI_ARESETN) begin
            axi_awaddr <= {C_S_AXI_ADDR_WIDTH{1'b0}};
        end else if (!axi_awready && S_AXI_AWVALID && S_AXI_WVALID && aw_en) begin
            axi_awaddr <= S_AXI_AWADDR;
        end
    end

    always @(posedge S_AXI_ACLK) begin
        if (!S_AXI_ARESETN) begin
            axi_wready <= 1'b0;
        end else if (!axi_wready && S_AXI_WVALID && S_AXI_AWVALID && aw_en) begin
            axi_wready <= 1'b1;
        end else begin
            axi_wready <= 1'b0;
        end
    end

    always @(posedge S_AXI_ACLK) begin
        if (!S_AXI_ARESETN) begin
            axi_bvalid <= 1'b0;
            axi_bresp <= 2'b00;
        end else if (slv_reg_wren && !axi_bvalid) begin
            axi_bvalid <= 1'b1;
            axi_bresp <= 2'b00;
        end else if (S_AXI_BREADY && axi_bvalid) begin
            axi_bvalid <= 1'b0;
        end
    end

    always @(posedge S_AXI_ACLK) begin
        if (!S_AXI_ARESETN) begin
            axi_arready <= 1'b0;
            axi_araddr <= {C_S_AXI_ADDR_WIDTH{1'b0}};
        end else if (!axi_arready && S_AXI_ARVALID) begin
            axi_arready <= 1'b1;
            axi_araddr <= S_AXI_ARADDR;
        end else begin
            axi_arready <= 1'b0;
        end
    end

    always @(posedge S_AXI_ACLK) begin
        if (!S_AXI_ARESETN) begin
            axi_rvalid <= 1'b0;
            axi_rresp <= 2'b00;
        end else if (slv_reg_rden) begin
            axi_rvalid <= 1'b1;
            axi_rresp <= 2'b00;
        end else if (axi_rvalid && S_AXI_RREADY) begin
            axi_rvalid <= 1'b0;
        end
    end

    always @(posedge S_AXI_ACLK) begin
        if (!S_AXI_ARESETN) begin
            rx_overflow_d <= 1'b0;
            tx_underflow_d <= 1'b0;
        end else begin
            rx_overflow_d <= rx_overflow;
            tx_underflow_d <= tx_underflow;
        end
    end

    always @(posedge S_AXI_ACLK) begin
        if (!S_AXI_ARESETN) begin
            scratch_reg <= 32'd0;
            global_ctrl_reg <= 32'd0;
            irq_status_reg <= 32'd0;
            irq_enable_reg <= 32'd0;
            rx_ctrl_reg <= 32'h0000_0002;
            rx_config_reg <= 32'h0000_0401;
            rx_packet_bytes_reg <= 32'd0;
            rx_error_count_reg <= 32'd0;
            tx_ctrl_reg <= 32'h0000_0002;
            tx_config_reg <= 32'h0000_0401;
            tx_packet_bytes_reg <= 32'd0;
            tx_error_count_reg <= 32'd0;
            rx_start <= 1'b0;
            rx_stop <= 1'b0;
            rx_clear_status <= 1'b0;
            tx_start <= 1'b0;
            tx_stop <= 1'b0;
            tx_clear_status <= 1'b0;
        end else begin
            irq_status_reg <= irq_status_reg | irq_events;
            rx_start <= 1'b0;
            rx_stop <= 1'b0;
            rx_clear_status <= 1'b0;
            tx_start <= 1'b0;
            tx_stop <= 1'b0;
            tx_clear_status <= 1'b0;

            if (rx_overflow_rise) begin
                rx_error_count_reg <= rx_error_count_reg + 1'b1;
            end

            if (tx_underflow_rise) begin
                tx_error_count_reg <= tx_error_count_reg + 1'b1;
            end

            if (slv_reg_wren) begin
                case (wr_addr)
                    REG_SCRATCH: begin
                        scratch_reg <= apply_wstrb(scratch_reg, S_AXI_WDATA[31:0], S_AXI_WSTRB);
                    end
                    REG_GLOBAL_CTRL: begin
                        global_ctrl_reg <= apply_wstrb(global_ctrl_reg, S_AXI_WDATA[31:0], S_AXI_WSTRB);
                    end
                    REG_IRQ_STATUS: begin
                        irq_status_reg <= (irq_status_reg | irq_events) &
                                          ~apply_wstrb(32'd0, S_AXI_WDATA[31:0], S_AXI_WSTRB);
                    end
                    REG_IRQ_ENABLE: begin
                        irq_enable_reg <= apply_wstrb(irq_enable_reg, S_AXI_WDATA[31:0], S_AXI_WSTRB);
                    end
                    REG_RX_CTRL: begin
                        rx_ctrl_reg <= apply_wstrb(rx_ctrl_reg, S_AXI_WDATA[31:0],
                                                   S_AXI_WSTRB) & 32'h0000_0003;
                        rx_start <= S_AXI_WDATA[8] && S_AXI_WSTRB[1];
                        rx_stop <= S_AXI_WDATA[9] && S_AXI_WSTRB[1];
                        rx_clear_status <= S_AXI_WDATA[10] && S_AXI_WSTRB[1];
                        if (S_AXI_WDATA[10] && S_AXI_WSTRB[1]) begin
                            rx_error_count_reg <= 32'd0;
                        end
                    end
                    REG_RX_CONFIG: begin
                        rx_config_reg <= apply_wstrb(rx_config_reg, S_AXI_WDATA[31:0], S_AXI_WSTRB);
                    end
                    REG_RX_PKT_BYTES: begin
                        rx_packet_bytes_reg <= apply_wstrb(rx_packet_bytes_reg, S_AXI_WDATA[31:0], S_AXI_WSTRB);
                    end
                    REG_TX_CTRL: begin
                        tx_ctrl_reg <= apply_wstrb(tx_ctrl_reg, S_AXI_WDATA[31:0],
                                                   S_AXI_WSTRB) & 32'h0000_0003;
                        tx_start <= S_AXI_WDATA[8] && S_AXI_WSTRB[1];
                        tx_stop <= S_AXI_WDATA[9] && S_AXI_WSTRB[1];
                        tx_clear_status <= S_AXI_WDATA[10] && S_AXI_WSTRB[1];
                        if (S_AXI_WDATA[10] && S_AXI_WSTRB[1]) begin
                            tx_error_count_reg <= 32'd0;
                        end
                    end
                    REG_TX_CONFIG: begin
                        tx_config_reg <= apply_wstrb(tx_config_reg, S_AXI_WDATA[31:0], S_AXI_WSTRB);
                    end
                    REG_TX_PKT_BYTES: begin
                        tx_packet_bytes_reg <= apply_wstrb(tx_packet_bytes_reg, S_AXI_WDATA[31:0], S_AXI_WSTRB);
                    end
                    default: begin
                    end
                endcase
            end
        end
    end

    always @(*) begin
        case (rd_addr)
            REG_CORE_ID: begin
                axi_rdata = CORE_ID;
            end
            REG_CORE_VERSION: begin
                axi_rdata = CORE_VERSION;
            end
            REG_SCRATCH: begin
                axi_rdata = scratch_reg;
            end
            REG_GLOBAL_CTRL: begin
                axi_rdata = global_ctrl_reg;
            end
            REG_IRQ_STATUS: begin
                axi_rdata = irq_status_reg;
            end
            REG_IRQ_ENABLE: begin
                axi_rdata = irq_enable_reg;
            end
            REG_IRQ_PENDING: begin
                axi_rdata = irq_pending;
            end
            REG_RX_CTRL: begin
                axi_rdata = rx_ctrl_reg;
            end
            REG_RX_CONFIG: begin
                axi_rdata = rx_config_reg;
            end
            REG_RX_PKT_BYTES: begin
                axi_rdata = rx_packet_bytes_reg;
            end
            REG_RX_STATUS: begin
                axi_rdata = {27'd0, rx_fifo_empty, rx_fifo_full, rx_overflow, rx_active, rx_ready};
            end
            REG_RX_XFER_COUNT: begin
                axi_rdata = rx_transfer_count;
            end
            REG_RX_ERR_COUNT: begin
                axi_rdata = rx_error_count_reg;
            end
            REG_TX_CTRL: begin
                axi_rdata = tx_ctrl_reg;
            end
            REG_TX_CONFIG: begin
                axi_rdata = tx_config_reg;
            end
            REG_TX_PKT_BYTES: begin
                axi_rdata = tx_packet_bytes_reg;
            end
            REG_TX_STATUS: begin
                axi_rdata = {27'd0, tx_fifo_empty, tx_fifo_full, tx_underflow, tx_active, tx_ready};
            end
            REG_TX_XFER_COUNT: begin
                axi_rdata = tx_transfer_count;
            end
            REG_TX_ERR_COUNT: begin
                axi_rdata = tx_error_count_reg;
            end
            default: begin
                axi_rdata = 32'd0;
            end
        endcase
    end

    wire unused_axi_inputs = |S_AXI_AWPROT | |S_AXI_ARPROT;

endmodule

`default_nettype wire
