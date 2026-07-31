`timescale 1ns / 1ps

module fnic_protocol_core_256(
    input  wire         clk,
    input  wire         rst,

    input  wire [127:0] ctrl_tdata,
    input  wire [15:0]  ctrl_tkeep,
    input  wire         ctrl_tlast,
    output wire         ctrl_tready,
    input  wire         ctrl_tvalid,

    output wire [127:0] resp_tdata,
    output wire [15:0]  resp_tkeep,
    output wire         resp_tlast,
    input  wire         resp_tready,
    output wire         resp_tvalid,

    output wire         rx_enable,
    output wire         rx_restart,
    output wire [23:0]  rx_packet_bytes,
    output wire [7:0]   rx_sid,
    output wire [1:0]   rx_source_sel,
    output wire [63:0]  timestamp_counter,
    output wire [31:0]  gpio_out,
    output wire [31:0]  gpio_oe,
    input  wire [31:0]  gpio_in,

    output wire         multiboot_start,
    output wire [31:0]  multiboot_addr,
    input  wire         multiboot_busy,

    output wire         flash_update_mode,
    output wire [31:0]  flash_erase_addr,
    output wire [31:0]  flash_erase_count,
    output wire         flash_erase_start,
    output wire [31:0]  flash_program_addr,
    output wire         flash_program_start,
    output wire         flash_program_stop,
    output wire         flash_update_4k_ack,
    output wire [31:0]  flash_read_addr,
    output wire [31:0]  flash_read_bytes,
    output wire         flash_read_start,
    input  wire         flash_busy,
    input  wire         flash_erase_done,
    input  wire         flash_update_4k_done,
    input  wire         flash_read_done,
    input  wire         flash_read_overflow,
    input  wire [13:0]  flash_fifo_level,
    input  wire [15:0]  flash_debug_status,

    input  wire [31:0]  xdma_status,
    input  wire [15:0]  rx_fifo_wr_level,
    input  wire [15:0]  rx_fifo_rd_level,
    input  wire [31:0]  xdma_rx_frames,
    input  wire [31:0]  xdma_rx_backpressure,

    output wire [31:0]  center_axi_awaddr,
    output wire [2:0]   center_axi_awprot,
    output wire         center_axi_awvalid,
    input  wire         center_axi_awready,
    output wire [31:0]  center_axi_wdata,
    output wire [3:0]   center_axi_wstrb,
    output wire         center_axi_wvalid,
    input  wire         center_axi_wready,
    input  wire [1:0]   center_axi_bresp,
    input  wire         center_axi_bvalid,
    output wire         center_axi_bready,
    output wire [31:0]  center_axi_araddr,
    output wire [2:0]   center_axi_arprot,
    output wire         center_axi_arvalid,
    input  wire         center_axi_arready,
    input  wire [31:0]  center_axi_rdata,
    input  wire [1:0]   center_axi_rresp,
    input  wire         center_axi_rvalid,
    output wire         center_axi_rready,

    output wire         ad9361_spi_csn,
    output wire         ad9361_spi_clk,
    output wire         ad9361_spi_mosi,
    input  wire         ad9361_spi_miso
    );

    wire        cmd_valid;
    wire        cmd_ready;
    wire [15:0] cmd_status;
    wire [15:0] cmd_seq;
    wire [7:0]  cmd_sid;
    wire [63:0] cmd_timestamp;
    wire [15:0] cmd_id;
    wire [7:0]  cmd_flags;
    wire [7:0]  cmd_target;
    wire [31:0] cmd_arg0;
    wire [31:0] cmd_arg1;
    wire [31:0] cmd_arg2;

    wire        resp_req_valid;
    wire        resp_req_ready;
    wire [15:0] resp_req_seq;
    wire [7:0]  resp_req_sid;
    wire [63:0] resp_req_timestamp;
    wire [15:0] resp_req_cmd_id;
    wire [15:0] resp_req_status;
    wire [31:0] resp_req_value0;
    wire [31:0] resp_req_value1;
    wire [31:0] resp_req_value2;

    wire        local_cmd_ready;
    wire        local_cmd_valid;
    wire        center_cmd_ready;
    wire        center_cmd_valid;
    wire        center_busy;
    wire        cmd_to_center;
    wire        spi_cmd_ready;
    wire        spi_cmd_valid;
    wire        spi_busy;
    wire        cmd_to_spi;

    wire        center_resp_req_valid;
    wire        center_resp_req_ready;
    wire [15:0] center_resp_req_seq;
    wire [7:0]  center_resp_req_sid;
    wire [63:0] center_resp_req_timestamp;
    wire [15:0] center_resp_req_cmd_id;
    wire [15:0] center_resp_req_status;
    wire [31:0] center_resp_req_value0;
    wire [31:0] center_resp_req_value1;
    wire [31:0] center_resp_req_value2;

    wire        spi_resp_req_valid;
    wire        spi_resp_req_ready;
    wire [15:0] spi_resp_req_seq;
    wire [7:0]  spi_resp_req_sid;
    wire [63:0] spi_resp_req_timestamp;
    wire [15:0] spi_resp_req_cmd_id;
    wire [15:0] spi_resp_req_status;
    wire [31:0] spi_resp_req_value0;
    wire [31:0] spi_resp_req_value1;
    wire [31:0] spi_resp_req_value2;

    wire        mux_resp_valid;
    wire        mux_resp_ready;
    wire [15:0] mux_resp_seq;
    wire [7:0]  mux_resp_sid;
    wire [63:0] mux_resp_timestamp;
    wire [15:0] mux_resp_cmd_id;
    wire [15:0] mux_resp_status;
    wire [31:0] mux_resp_value0;
    wire [31:0] mux_resp_value1;
    wire [31:0] mux_resp_value2;

    // Target map:
    //   0x20 : design_1 AXI-Lite control path
    //   0x21 : AD9361 SPI register access
    // Other valid commands are handled by local FNIC registers.
    assign cmd_to_center =
        (cmd_status == 16'h0000) && (cmd_target == 8'h20);
    assign cmd_to_spi =
        (cmd_status == 16'h0000) && (cmd_target == 8'h21);
    assign local_cmd_valid = cmd_valid && !cmd_to_center && !cmd_to_spi &&
                             !center_busy && !spi_busy;
    assign center_cmd_valid = cmd_valid && cmd_to_center && !spi_busy;
    assign spi_cmd_valid = cmd_valid && cmd_to_spi && !center_busy;
    assign center_busy = !center_cmd_ready || center_resp_req_valid;
    assign spi_busy = !spi_cmd_ready || spi_resp_req_valid;
    assign cmd_ready = cmd_to_center ? (center_cmd_ready && !spi_busy) :
                       (cmd_to_spi ? (spi_cmd_ready && !center_busy) :
                        ((center_busy || spi_busy) ? 1'b0 : local_cmd_ready));

    // Local register responses have priority.  Each AXI bridge only accepts one
    // command at a time, so a fixed priority mux is enough for the response
    // stream.
    assign mux_resp_valid = resp_req_valid || center_resp_req_valid ||
                            spi_resp_req_valid;
    assign mux_resp_seq = resp_req_valid ? resp_req_seq :
                          (center_resp_req_valid ? center_resp_req_seq :
                           spi_resp_req_seq);
    assign mux_resp_sid = resp_req_valid ? resp_req_sid :
                          (center_resp_req_valid ? center_resp_req_sid :
                           spi_resp_req_sid);
    assign mux_resp_timestamp = resp_req_valid ? resp_req_timestamp :
                                (center_resp_req_valid ? center_resp_req_timestamp :
                                 spi_resp_req_timestamp);
    assign mux_resp_cmd_id = resp_req_valid ? resp_req_cmd_id :
                             (center_resp_req_valid ? center_resp_req_cmd_id :
                              spi_resp_req_cmd_id);
    assign mux_resp_status = resp_req_valid ? resp_req_status :
                             (center_resp_req_valid ? center_resp_req_status :
                              spi_resp_req_status);
    assign mux_resp_value0 = resp_req_valid ? resp_req_value0 :
                             (center_resp_req_valid ? center_resp_req_value0 :
                              spi_resp_req_value0);
    assign mux_resp_value1 = resp_req_valid ? resp_req_value1 :
                             (center_resp_req_valid ? center_resp_req_value1 :
                              spi_resp_req_value1);
    assign mux_resp_value2 = resp_req_valid ? resp_req_value2 :
                             (center_resp_req_valid ? center_resp_req_value2 :
                              spi_resp_req_value2);
    assign resp_req_ready = mux_resp_ready && resp_req_valid;
    assign center_resp_req_ready = mux_resp_ready && !resp_req_valid &&
                                   center_resp_req_valid;
    assign spi_resp_req_ready = mux_resp_ready && !resp_req_valid &&
                                !center_resp_req_valid && spi_resp_req_valid;

    // Keep each ILA port as one logical signal so the waveform window does not
    // collapse everything into a single wide probe0 bus.
                            

    
    fnic_ctrl_parser_256 u_ctrl_parser (
        .clk(clk),
        .rst(rst),
        .s_axis_tdata(ctrl_tdata),
        .s_axis_tkeep(ctrl_tkeep),
        .s_axis_tlast(ctrl_tlast),
        .s_axis_tvalid(ctrl_tvalid),
        .s_axis_tready(ctrl_tready),
        .cmd_valid(cmd_valid),
        .cmd_ready(cmd_ready),
        .cmd_status(cmd_status),
        .cmd_seq(cmd_seq),
        .cmd_sid(cmd_sid),
        .cmd_timestamp(cmd_timestamp),
        .cmd_id(cmd_id),
        .cmd_flags(cmd_flags),
        .cmd_target(cmd_target),
        .cmd_arg0(cmd_arg0),
        .cmd_arg1(cmd_arg1),
        .cmd_arg2(cmd_arg2)
    );

    fnic_ctrl_regs u_ctrl_regs (
        .clk(clk),
        .rst(rst),
        .cmd_valid(local_cmd_valid),
        .cmd_ready(local_cmd_ready),
        .cmd_status(cmd_status),
        .cmd_seq(cmd_seq),
        .cmd_sid(cmd_sid),
        .cmd_timestamp(cmd_timestamp),
        .cmd_id(cmd_id),
        .cmd_flags(cmd_flags),
        .cmd_target(cmd_target),
        .cmd_arg0(cmd_arg0),
        .cmd_arg1(cmd_arg1),
        .cmd_arg2(cmd_arg2),
        .resp_valid(resp_req_valid),
        .resp_ready(resp_req_ready),
        .resp_seq(resp_req_seq),
        .resp_sid(resp_req_sid),
        .resp_timestamp(resp_req_timestamp),
        .resp_cmd_id(resp_req_cmd_id),
        .resp_status(resp_req_status),
        .resp_value0(resp_req_value0),
        .resp_value1(resp_req_value1),
        .resp_value2(resp_req_value2),
        .rx_enable(rx_enable),
        .rx_restart(rx_restart),
        .rx_packet_bytes(rx_packet_bytes),
        .rx_sid(rx_sid),
        .rx_source_sel(rx_source_sel),
        .timestamp_counter(timestamp_counter),
        .gpio_out(gpio_out),
        .gpio_oe(gpio_oe),
        .gpio_in(gpio_in),
        .multiboot_start(multiboot_start),
        .multiboot_addr(multiboot_addr),
        .multiboot_busy(multiboot_busy),
        .flash_update_mode(flash_update_mode),
        .flash_erase_addr(flash_erase_addr),
        .flash_erase_count(flash_erase_count),
        .flash_erase_start(flash_erase_start),
        .flash_program_addr(flash_program_addr),
        .flash_program_start(flash_program_start),
        .flash_program_stop(flash_program_stop),
        .flash_update_4k_ack(flash_update_4k_ack),
        .flash_read_addr(flash_read_addr),
        .flash_read_bytes(flash_read_bytes),
        .flash_read_start(flash_read_start),
        .flash_busy(flash_busy),
        .flash_erase_done(flash_erase_done),
        .flash_update_4k_done(flash_update_4k_done),
        .flash_read_done(flash_read_done),
        .flash_read_overflow(flash_read_overflow),
        .flash_fifo_level(flash_fifo_level),
        .flash_debug_status(flash_debug_status),
        .aurora_status(32'd0),
        .xdma_status(xdma_status),
        .rx_fifo_wr_level(rx_fifo_wr_level),
        .rx_fifo_rd_level(rx_fifo_rd_level),
        .aurora_rx_frames(32'd0),
        .aurora_rx_drops(32'd0),
        .aurora_rx_overflows(32'd0),
        .aurora_rx_seq_jumps(32'd0),
        .xdma_rx_frames(xdma_rx_frames),
        .xdma_rx_backpressure(xdma_rx_backpressure)
    );

    fnic_center_ctrl_bridge_256 #(
        .AXI_ADDR_WIDTH(32)
    ) u_center_ctrl_bridge (
        .clk(clk),
        .rst(rst),
        .cmd_valid(center_cmd_valid),
        .cmd_ready(center_cmd_ready),
        .cmd_status(cmd_status),
        .cmd_seq(cmd_seq),
        .cmd_sid(cmd_sid),
        .cmd_timestamp(cmd_timestamp),
        .cmd_id(cmd_id),
        .cmd_arg0(cmd_arg0),
        .cmd_arg1(cmd_arg1),
        .resp_valid(center_resp_req_valid),
        .resp_ready(center_resp_req_ready),
        .resp_seq(center_resp_req_seq),
        .resp_sid(center_resp_req_sid),
        .resp_timestamp(center_resp_req_timestamp),
        .resp_cmd_id(center_resp_req_cmd_id),
        .resp_status(center_resp_req_status),
        .resp_value0(center_resp_req_value0),
        .resp_value1(center_resp_req_value1),
        .resp_value2(center_resp_req_value2),
        .m_axi_awaddr(center_axi_awaddr),
        .m_axi_awprot(center_axi_awprot),
        .m_axi_awvalid(center_axi_awvalid),
        .m_axi_awready(center_axi_awready),
        .m_axi_wdata(center_axi_wdata),
        .m_axi_wstrb(center_axi_wstrb),
        .m_axi_wvalid(center_axi_wvalid),
        .m_axi_wready(center_axi_wready),
        .m_axi_bresp(center_axi_bresp),
        .m_axi_bvalid(center_axi_bvalid),
        .m_axi_bready(center_axi_bready),
        .m_axi_araddr(center_axi_araddr),
        .m_axi_arprot(center_axi_arprot),
        .m_axi_arvalid(center_axi_arvalid),
        .m_axi_arready(center_axi_arready),
        .m_axi_rdata(center_axi_rdata),
        .m_axi_rresp(center_axi_rresp),
        .m_axi_rvalid(center_axi_rvalid),
        .m_axi_rready(center_axi_rready)
    );

    fnic_ad9361_spi_bridge_256 #(
        .SCLK_HALF_PERIOD(5)
    ) u_ad9361_spi_bridge (
        .clk(clk),
        .rst(rst),
        .cmd_valid(spi_cmd_valid),
        .cmd_ready(spi_cmd_ready),
        .cmd_status(cmd_status),
        .cmd_seq(cmd_seq),
        .cmd_sid(cmd_sid),
        .cmd_timestamp(cmd_timestamp),
        .cmd_id(cmd_id),
        .cmd_flags(cmd_flags),
        .cmd_arg0(cmd_arg0),
        .cmd_arg1(cmd_arg1),
        .cmd_arg2(cmd_arg2),
        .resp_valid(spi_resp_req_valid),
        .resp_ready(spi_resp_req_ready),
        .resp_seq(spi_resp_req_seq),
        .resp_sid(spi_resp_req_sid),
        .resp_timestamp(spi_resp_req_timestamp),
        .resp_cmd_id(spi_resp_req_cmd_id),
        .resp_status(spi_resp_req_status),
        .resp_value0(spi_resp_req_value0),
        .resp_value1(spi_resp_req_value1),
        .resp_value2(spi_resp_req_value2),
        .spi_csn(ad9361_spi_csn),
        .spi_clk(ad9361_spi_clk),
        .spi_mosi(ad9361_spi_mosi),
        .spi_miso(ad9361_spi_miso)
    );

    fnic_resp_builder_256 u_resp_builder (
        .clk(clk),
        .rst(rst),
        .resp_valid(mux_resp_valid),
        .resp_ready(mux_resp_ready),
        .resp_seq(mux_resp_seq),
        .resp_sid(mux_resp_sid),
        .resp_timestamp(mux_resp_timestamp),
        .resp_cmd_id(mux_resp_cmd_id),
        .resp_status(mux_resp_status),
        .resp_value0(mux_resp_value0),
        .resp_value1(mux_resp_value1),
        .resp_value2(mux_resp_value2),
        .m_axis_tdata(resp_tdata),
        .m_axis_tkeep(resp_tkeep),
        .m_axis_tlast(resp_tlast),
        .m_axis_tvalid(resp_tvalid),
        .m_axis_tready(resp_tready)
    );

`ifdef ENABLE_M300_CTRL_SPI_ILA
    wire    [255:0] probe0;
    assign probe0 = {
        ctrl_tvalid,
        ctrl_tready,
        ctrl_tlast,
        ctrl_tkeep,
        ctrl_tdata,
        cmd_valid,
        cmd_ready,
        cmd_status,
        cmd_seq,
        cmd_sid,
        cmd_timestamp,
        cmd_id,
        cmd_flags,
        cmd_target,
        cmd_arg0,
        cmd_arg1,
        cmd_arg2,
        cmd_to_spi,
        cmd_to_center,
        local_cmd_valid,
        local_cmd_ready,
        center_cmd_valid,
        center_cmd_ready,
        spi_cmd_valid,
        spi_cmd_ready,
        center_busy,
        spi_busy,
        spi_resp_req_valid,
        spi_resp_req_ready,
        spi_resp_req_status,
        spi_resp_req_value0,
        mux_resp_valid,
        mux_resp_ready,
        resp_tvalid,
        resp_tready,
        resp_tlast,
        resp_tdata,
        ad9361_spi_csn,
        ad9361_spi_clk,
        ad9361_spi_mosi,
        ad9361_spi_miso,
        rst,
        gpio_oe[0],
        gpio_out[0],
        gpio_in[0],
        rx_enable,
        rx_restart,
        rx_packet_bytes
    };
    ila_0 u_ila_m300_ctrl_spi (
        .clk(clk),
        .probe0(probe0)
    );
`endif


endmodule
