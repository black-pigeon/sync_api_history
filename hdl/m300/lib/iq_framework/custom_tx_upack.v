`default_nettype none
`timescale 1ns / 1ps

module custom_tx_upack #(
    parameter   MAX_CHAN = 4,
    parameter   SAMPLE_WIDTH = 32
)(
    input   wire            radio_clk           ,
    input   wire            radio_rst           ,
    input   wire    [7:0]   channel_enable      ,/*synthesis keep*/
    input   wire            sample_ready        ,/*synthesis keep*/
    output  reg             ch0_dac_valid       ,/*synthesis keep*/
    output  reg             ch0_dac_data_valid  ,/*synthesis keep*/
    output  reg     [15:0]  ch0_dac_i           ,/*synthesis keep*/
    output  reg     [15:0]  ch0_dac_q           ,/*synthesis keep*/
    output  reg     [15:0]  ch1_dac_i           ,/*synthesis keep*/
    output  reg     [15:0]  ch1_dac_q           ,/*synthesis keep*/

    input   wire    [MAX_CHAN*SAMPLE_WIDTH-1:0]  upack_tdata          ,/*synthesis keep*/
    input   wire            upack_tvalid         ,/*synthesis keep*/
    output  wire            upack_tready         /*synthesis keep*/
    );

    localparam [7:0] CHAN_SINGLE = 8'h01;
    localparam [7:0] CHAN_DUAL   = 8'h03;

    reg     [MAX_CHAN*SAMPLE_WIDTH-1:0] word_data;
    reg     [1:0]                       phase;
    reg                                 active;

    wire                                dual_channel;
    wire                                last_phase;
    wire                                sample_accept;
    wire    [SAMPLE_WIDTH-1:0]          slot0;
    wire    [SAMPLE_WIDTH-1:0]          slot1;
    wire    [SAMPLE_WIDTH-1:0]          slot2;
    wire    [SAMPLE_WIDTH-1:0]          slot3;

    assign dual_channel = (channel_enable == CHAN_DUAL);
    assign last_phase = dual_channel ? phase[0] : &phase;
    assign sample_accept = active & sample_ready;
    assign upack_tready = ~active | (sample_accept & last_phase);

    assign slot0 = word_data[0*SAMPLE_WIDTH +: SAMPLE_WIDTH];
    assign slot1 = word_data[1*SAMPLE_WIDTH +: SAMPLE_WIDTH];
    assign slot2 = word_data[2*SAMPLE_WIDTH +: SAMPLE_WIDTH];
    assign slot3 = word_data[3*SAMPLE_WIDTH +: SAMPLE_WIDTH];

    always @(posedge radio_clk) begin
        if (radio_rst) begin
            word_data <= {MAX_CHAN*SAMPLE_WIDTH{1'b0}};
            phase <= 2'd0;
            active <= 1'b0;
        end else if (sample_accept) begin
            if (last_phase) begin
                phase <= 2'd0;
                active <= upack_tvalid;
                if (upack_tvalid) begin
                    word_data <= upack_tdata;
                end
            end else begin
                phase <= phase + 1'b1;
            end
        end else if (upack_tvalid) begin
            word_data <= upack_tdata;
            phase <= 2'd0;
            active <= 1'b1;
        end
    end

    always @(*) begin
        ch0_dac_valid = active;
        ch0_dac_data_valid = active;
        ch0_dac_i = 16'd0;
        ch0_dac_q = 16'd0;
        ch1_dac_i = 16'd0;
        ch1_dac_q = 16'd0;

        if (channel_enable == CHAN_SINGLE) begin
            case (phase)
                2'd0: {ch0_dac_i, ch0_dac_q} = slot0;
                2'd1: {ch0_dac_i, ch0_dac_q} = slot1;
                2'd2: {ch0_dac_i, ch0_dac_q} = slot2;
                default: {ch0_dac_i, ch0_dac_q} = slot3;
            endcase
        end else if (channel_enable == CHAN_DUAL) begin
            if (phase[0] == 1'b0) begin
                {ch0_dac_i, ch0_dac_q} = slot0;
                {ch1_dac_i, ch1_dac_q} = slot1;
            end else begin
                {ch0_dac_i, ch0_dac_q} = slot2;
                {ch1_dac_i, ch1_dac_q} = slot3;
            end
        end
    end

endmodule

`default_nettype wire
