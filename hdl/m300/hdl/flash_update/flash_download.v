`timescale 1ns / 1ps
`default_nettype none

// M300 online configuration-Flash updater.
//
// While flash_update_mode is asserted, raw bytes written to XDMA h2c_1 are
// buffered here and consumed as 256-byte page-program payloads.  Normal IQ TX
// routing is selected in system_top when flash_update_mode is deasserted.
module flash_download (
    input  wire         clk,
    input  wire         rst,
    input  wire         flash_update_mode,

    input  wire [127:0] s_axis_tdata,
    input  wire [15:0]  s_axis_tkeep,
    input  wire         s_axis_tlast,
    input  wire         s_axis_tvalid,
    output wire         s_axis_tready,

    input  wire [31:0]  erase_block_base_addr,
    input  wire [31:0]  erase_block_num,
    input  wire         erase_start,
    output wire         erase_done,

    input  wire [31:0]  update_base_addr,
    input  wire         update_start,
    input  wire         update_stop,
    input  wire         update_4k_ack,
    output wire         update_4k_done,

    input  wire [31:0]  read_base_addr,
    input  wire [31:0]  read_bytes,
    input  wire         read_start,
    output wire         read_active,
    output wire         read_done,
    output wire         read_overflow,

    output wire [127:0] m_axis_tdata,
    output wire [15:0]  m_axis_tkeep,
    output wire         m_axis_tlast,
    input  wire         m_axis_tready,
    output wire         m_axis_tvalid,

    output wire         busy,
    output wire [13:0]  fifo_level,
    output wire [15:0]  debug_status,

    output wire         o_spi_clk,
    output wire         o_spi_cs_n,
    input  wire         i_spi_miso,
    output wire         o_spi_mosi
);

    wire [7:0] flash_pp_data;
    wire       flash_pp_valid;
    wire       flash_pp_ready;
    wire       spi_sector_erase_start;
    wire [31:0] spi_block_erase_addr;
    wire       spi_page_program_start;
    wire [31:0] spi_sector_pp_addr;
    wire       spi_pp256_done;
    wire       spi_block_erase_done;
    wire       spi_controller_ready;
    wire       controller_spi_clk;
    wire [3:0] controller_debug_state;
    wire [3:0] spi_debug_state;
    wire [7:0] last_flash_status;
    wire       update_busy;
    wire       flash_rd_done;
    wire [7:0] flash_rd_data;
    wire       flash_rd_data_valid;
    wire       read_busy;

    // tlast is intentionally not used: XDMA may split a host write into
    // multiple AXI packets.  The control plane defines image boundaries.
    wire unused_tlast = s_axis_tlast;

    m300_flash_stream_fifo u_flash_stream_fifo (
        .clk            (clk),
        .rst            (rst || !flash_update_mode),
        .s_axis_tdata   (s_axis_tdata),
        .s_axis_tkeep   (s_axis_tkeep),
        .s_axis_tvalid  (s_axis_tvalid && flash_update_mode),
        .s_axis_tready  (s_axis_tready),
        .byte_data      (flash_pp_data),
        .byte_valid     (flash_pp_valid),
        .byte_ready     (flash_pp_ready),
        .byte_count     (fifo_level)
    );

    update_handler u_update_handler (
        .clk                    (clk),
        .rst                    (rst),
        .flash_update_mode      (flash_update_mode),
        .flash_buffer_count     (fifo_level),
        .erase_block_base_addr  (erase_block_base_addr),
        .erase_block_num        (erase_block_num),
        .erase_start            (erase_start),
        .spi_block_erase_done   (spi_block_erase_done),
        .erase_done             (erase_done),
        .update_base_addr       (update_base_addr),
        .update_start           (update_start),
        .update_stop            (update_stop),
        .update_4k_ack          (update_4k_ack),
        .spi_pp256_done         (spi_pp256_done),
        .spi_controller_ready   (spi_controller_ready),
        .update_4k_done         (update_4k_done),
        .spi_sector_erase_start (spi_sector_erase_start),
        .spi_block_erase_addr   (spi_block_erase_addr),
        .spi_page_program_start (spi_page_program_start),
        .spi_sector_pp_addr     (spi_sector_pp_addr),
        .busy                   (update_busy)
    );

    m300_flash_read_stream_128 u_flash_read_stream (
        .clk               (clk),
        .rst               (rst || !flash_update_mode),
        .start             (read_start),
        .base_addr         (read_base_addr),
        .read_bytes        (read_bytes),
        .flash_data        (flash_rd_data),
        .flash_data_valid  (flash_rd_data_valid),
        .spi_read_done     (flash_rd_done),
        .busy              (read_busy),
        .done              (read_done),
        .overflow          (read_overflow),
        .m_axis_tdata      (m_axis_tdata),
        .m_axis_tkeep      (m_axis_tkeep),
        .m_axis_tlast      (m_axis_tlast),
        .m_axis_tready     (m_axis_tready),
        .m_axis_tvalid     (m_axis_tvalid)
    );

    // The verified HXL controller runs from 100 MHz and produces a 50 MHz
    // SPI clock.  M300 bus_clk is 125 MHz, so divide by four here to preserve
    // comfortable MISO sampling margin (31.25 MHz) without a clock-domain
    // crossing in the control/FIFO path.
    flash_controller #(
        .SPI_CLK_DIV(4)
    ) u_flash_controller (
        .clk                    (clk),
        .rst                    (rst || !flash_update_mode),
        .erase_block_base_addr  (spi_block_erase_addr),
        .erase_start            (spi_sector_erase_start),
        .erase_done             (spi_block_erase_done),
        .update_base_addr       (spi_sector_pp_addr),
        .update_start           (spi_page_program_start),
        .update_pp256_done      (spi_pp256_done),
        .controller_ready       (spi_controller_ready),
        .flash_pp_data          (flash_pp_valid ? flash_pp_data : 8'hff),
        .flash_pp_ready         (flash_pp_ready),
        .rd_base_addr           (read_base_addr),
        .rd_bytes               (read_bytes),
        .rd_start               (read_start),
        .rd_done                (flash_rd_done),
        .rd_data                (flash_rd_data),
        .rd_data_valid          (flash_rd_data_valid),
        .spi_clk                (controller_spi_clk),
        .spi_cs_n               (o_spi_cs_n),
        .spi_mosi               (o_spi_mosi),
        .spi_miso               (i_spi_miso),
        .debug_state            (controller_debug_state),
        .debug_spi_state        (spi_debug_state),
        .debug_last_status      (last_flash_status)
    );

    assign o_spi_clk = controller_spi_clk;
    assign busy = update_busy || read_busy;
    assign read_active = read_busy;
    assign debug_status = {last_flash_status, spi_debug_state,
                           controller_debug_state};

    // CCLK is a dedicated configuration pin and must be driven through
    // STARTUPE2.  Release it whenever the updater is not active.
    STARTUPE2 #(
        .PROG_USR("FALSE"),
        .SIM_CCLK_FREQ(0.0)
    ) u_startupe2 (
        .CFGCLK(),
        .CFGMCLK(),
        .EOS(),
        .PREQ(),
        .CLK(1'b0),
        .GSR(1'b0),
        .GTS(1'b0),
        .KEYCLEARB(1'b1),
        .PACK(1'b1),
        .USRCCLKO(controller_spi_clk),
        .USRCCLKTS(!flash_update_mode),
        .USRDONEO(1'b1),
        .USRDONETS(1'b1)
    );

endmodule

`default_nettype wire
