`default_nettype none
`timescale 1ns / 1ps

module ad9361_iq_clock_convert #(
    parameter RADIO_CLK_DIV4 = 0
) (
    input  wire        ad9361_clk,
    input  wire        ad9361_rst,
    input  wire [15:0] adc_data_i0,
    input  wire [15:0] adc_data_q0,
    input  wire [15:0] adc_data_i1,
    input  wire [15:0] adc_data_q1,
    input  wire        adc_valid,
    output wire [15:0] dac_data_i0,
    output wire [15:0] dac_data_q0,
    output wire [15:0] dac_data_i1,
    output wire [15:0] dac_data_q1,
    input  wire        dac_valid,

    output wire        radio_clk,
    output wire        radio_rst,
    output wire [15:0] sample_rx_ext_i0,
    output wire [15:0] sample_rx_ext_q0,
    output wire [15:0] sample_rx_ext_i1,
    output wire [15:0] sample_rx_ext_q1,
    output wire        sample_rx_ext_valid,
    input  wire [15:0] sample_tx_ext_i0,
    input  wire [15:0] sample_tx_ext_q0,
    input  wire [15:0] sample_tx_ext_i1,
    input  wire [15:0] sample_tx_ext_q1,
    input  wire        sample_tx_ext_valid,
    output wire        sample_tx_ext_ready
);

    generate
        if (RADIO_CLK_DIV4 != 0) begin : gen_div4_radio_clk
            wire sdr_clk;

            BUFR #(
                .BUFR_DIVIDE("4"),
                .SIM_DEVICE("7SERIES")
            ) u_sdr_clk_bufr (
                .O(sdr_clk),
                .CE(1'b1),
                .CLR(1'b0),
                .I(ad9361_clk)
            );

            BUFG u_radio_clk_bufg (
                .O(radio_clk),
                .I(sdr_clk)
            );
        end else begin : gen_passthrough_radio_clk
            assign radio_clk = ad9361_clk;
        end
    endgenerate

    wire        rx_fifo_full;
    wire        rx_fifo_empty;
    wire        rx_fifo_awfull;
    wire [63:0] rx_fifo_dout;
    wire        rx_fifo_wr_en;
    wire        rx_fifo_rd_en;

    assign rx_fifo_wr_en = adc_valid & ~rx_fifo_full;
    assign rx_fifo_rd_en = ~rx_fifo_empty;
    assign sample_rx_ext_valid = ~rx_fifo_empty;

    async_fifo #(
        .DSIZE(64),
        .ASIZE(6),
        .FALLTHROUGH("TRUE")
    ) u_rx_fifo (
        .wclk(ad9361_clk),
        .wrst_n(~ad9361_rst),
        .winc(rx_fifo_wr_en),
        .wdata({adc_data_q1, adc_data_i1, adc_data_q0, adc_data_i0}),
        .wfull(rx_fifo_full),
        .awfull(rx_fifo_awfull),
        .rclk(radio_clk),
        .rrst_n(~ad9361_rst),
        .rinc(rx_fifo_rd_en),
        .rdata(rx_fifo_dout),
        .rempty(rx_fifo_empty),
        .arempty()
    );

    assign {sample_rx_ext_q1, sample_rx_ext_i1, sample_rx_ext_q0, sample_rx_ext_i0} = rx_fifo_dout;

    wire        tx_fifo_full;
    wire        tx_fifo_empty;
    wire        tx_fifo_awfull;
    wire [63:0] tx_fifo_dout;
    wire        tx_fifo_wr_en;
    wire        tx_fifo_rd_en;
    reg  [63:0] tx_fifo_dout_r = 64'd0;

    assign tx_fifo_wr_en = sample_tx_ext_valid & sample_tx_ext_ready & ~tx_fifo_full;
    assign tx_fifo_rd_en = dac_valid & ~tx_fifo_empty;
    assign sample_tx_ext_ready = ~tx_fifo_awfull;

    async_fifo #(
        .DSIZE(64),
        .ASIZE(6),
        .FALLTHROUGH("TRUE")
    ) u_tx_fifo (
        .wclk(radio_clk),
        .wrst_n(~ad9361_rst),
        .winc(tx_fifo_wr_en),
        .wdata({sample_tx_ext_q1, sample_tx_ext_i1, sample_tx_ext_q0, sample_tx_ext_i0}),
        .wfull(tx_fifo_full),
        .awfull(tx_fifo_awfull),
        .rclk(ad9361_clk),
        .rrst_n(~ad9361_rst),
        .rinc(tx_fifo_rd_en),
        .rdata(tx_fifo_dout),
        .rempty(tx_fifo_empty),
        .arempty()
    );

    always @(posedge ad9361_clk) begin
        if (ad9361_rst) begin
            tx_fifo_dout_r <= 64'd0;
        end else if (tx_fifo_rd_en) begin
            tx_fifo_dout_r <= tx_fifo_dout;
        end else if (dac_valid && tx_fifo_empty) begin
            tx_fifo_dout_r <= 64'd0;
        end
    end

    assign {dac_data_q1, dac_data_i1, dac_data_q0, dac_data_i0} = tx_fifo_dout_r;
    assign radio_rst = ad9361_rst;

// `ifndef SIMULATION
//     wire rx_fifo_wr_blocked = adc_valid & rx_fifo_full;
//     wire tx_fifo_wr_blocked = sample_tx_ext_valid & tx_fifo_full;
//     wire tx_fifo_has_data = ~tx_fifo_empty;

//     wire [255:0] probe0;
//     assign probe0 = {
//         14'd0,
//         rx_fifo_wr_blocked,
//         tx_fifo_has_data,
//         tx_fifo_wr_blocked,
//         tx_fifo_awfull,
//         tx_fifo_empty,
//         tx_fifo_full,
//         tx_fifo_rd_en,
//         tx_fifo_wr_en,
//         rx_fifo_awfull,
//         rx_fifo_empty,
//         rx_fifo_full,
//         rx_fifo_rd_en,
//         rx_fifo_wr_en,
//         sample_tx_ext_valid,
//         sample_rx_ext_valid,
//         dac_valid,
//         adc_valid,
//         ad9361_rst,
//         sample_rx_ext_q0,
//         sample_rx_ext_i0,
//         sample_tx_ext_q1,
//         sample_tx_ext_i1,
//         sample_tx_ext_q0,
//         sample_tx_ext_i0,
//         dac_data_q1,
//         dac_data_i1,
//         dac_data_q0,
//         dac_data_i0,
//         adc_data_q1,
//         adc_data_i1,
//         adc_data_q0,
//         adc_data_i0
//     };

//     ila_0 u_ila_ad9361_iq (
//         .clk(ad9361_clk),
//         .probe0(probe0)
//     );
// `endif

endmodule

`default_nettype wire
