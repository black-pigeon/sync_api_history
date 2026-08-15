`timescale 1ns/1ps

module custom_tx_real_upack_tb;
    localparam [15:0] FLAGS = 16'hf000;

    reg clk = 1'b0;
    reg rst = 1'b1;
    always #5 clk = ~clk;

    reg [63:0] vita_time = 0;
    reg tx_tvalid = 0;
    reg [63:0] tx_tdata = 0;
    reg tx_tlast = 0;
    wire tx_tready;
    wire [15:0] tx_i;
    wire [15:0] tx_q;
    wire tx_valid;
    wire underrun;
    wire eob_ack;
    integer sample_count = 0;
    integer underrun_count = 0;
    integer ack_count = 0;

    always @(posedge clk) begin
        if (rst)
            vita_time <= 0;
        else
            vita_time <= vita_time + 1;
        if (tx_valid) begin
            sample_count <= sample_count + 1;
            $display("sample[%0d] t=%0d iq=%h_%h", sample_count, vita_time, tx_i, tx_q);
        end
        if (underrun) begin
            underrun_count <= underrun_count + 1;
            $display("UNDERRUN t=%0d state=%0d deframe_valid=%b", vita_time,
                     dut.tx_state, dut.deframe_tvalid);
        end
        if (eob_ack)
            ack_count <= ack_count + 1;
    end

    custom_tx_control dut (
        .radio_clk(clk), .bus_clk(clk), .radio_rst(rst),
        .ch0_dac_i(tx_i), .ch0_dac_q(tx_q), .ch0_dac_valid(tx_valid),
        .ch0_dac_ready(1'b1), .ch0_dac_data_valid(),
        .ch1_dac_i(), .ch1_dac_q(), .ch1_dac_valid(),
        .hb_filter_des_valid(1'b1), .vita_time(vita_time),
        .channel_enable(8'h01), .tx_samples_per_packet(32'd8),
        .tx_source_sel(3'd1), .ignore_tx_timestamps(1'b0),
        .tx_dds_freq_ctrl_word(0), .fc_window(32),
        .tx_tvalid(tx_tvalid), .tx_tdata(tx_tdata),
        .tx_tlast(tx_tlast), .tx_tready(tx_tready),
        .late_event(), .seq_error_event(),
        .underrun_event(underrun), .eob_ack_event(eob_ack)
    );

    task automatic send_word(input [63:0] data, input last);
        begin
            @(negedge clk);
            tx_tdata = data;
            tx_tlast = last;
            tx_tvalid = 1'b1;
            @(posedge clk);
            while (!tx_tready)
                @(posedge clk);
            @(negedge clk);
            tx_tvalid = 1'b0;
            tx_tlast = 1'b0;
        end
    endtask

    initial begin
        repeat (5) @(posedge clk);
        rst = 1'b0;
        send_word({16'h5504, FLAGS, 8'h50, 24'd48}, 1'b0);
        send_word(64'd50, 1'b0);
        send_word({32'h0002_1002, 32'h0001_1001}, 1'b0);
        send_word({32'h0004_1004, 32'h0003_1003}, 1'b0);
        send_word({32'h0006_1006, 32'h0005_1005}, 1'b0);
        send_word({32'h0008_1008, 32'h0007_1007}, 1'b1);
        repeat (100) @(posedge clk);
        if (sample_count != 8 || underrun_count != 0 || ack_count != 1)
            $fatal(1, "FAIL samples=%0d underrun=%0d ack=%0d",
                   sample_count, underrun_count, ack_count);
        $display("PASS custom_tx_real_upack_tb samples=%0d", sample_count);
        $finish;
    end
endmodule

module dds_source (
    input wire clk, input wire rst, input wire [31:0] tx_dds_freq_ctrl_word,
    output wire tx_dds_valid, output wire [15:0] tx_dds_real,
    output wire [15:0] tx_dds_imag);
    assign tx_dds_valid = 1'b0;
    assign tx_dds_real = 16'd0;
    assign tx_dds_imag = 16'd0;
endmodule

module SRLC32E (
    output wire Q, output wire Q31, input wire [4:0] A,
    input wire CE, input wire CLK, input wire D);
    reg [31:0] storage = 0;
    always @(posedge CLK) if (CE) storage <= {storage[30:0], D};
    assign Q = storage[A];
    assign Q31 = storage[31];
endmodule
