`timescale 1ns/1ps

module custom_tx_burst_tb;
    localparam [15:0] FLAG_HAS_TIME = 16'h1000;
    localparam [15:0] FLAG_EOB      = 16'h2000;
    localparam [15:0] FLAG_SOB      = 16'h4000;
    localparam [15:0] FLAG_V1       = 16'h8000;

    reg clk = 1'b0;
    reg rst = 1'b1;
    always #5 clk = ~clk;

    reg [63:0] vita_time = 64'd0;
    reg        tx_tvalid = 1'b0;
    reg [63:0] tx_tdata = 64'd0;
    reg        tx_tlast = 1'b0;
    wire       tx_tready;

    wire [15:0] ch0_i;
    wire [15:0] ch0_q;
    wire        ch0_valid;
    wire        late_event;
    wire        seq_error_event;
    wire        underrun_event;
    wire        eob_ack_event;
    wire [63:0] event_time;

    integer sample_count = 0;
    integer late_count = 0;
    integer seq_error_count = 0;
    integer underrun_count = 0;
    integer eob_ack_count = 0;
    reg [31:0] captured_samples [0:15];
    reg [63:0] captured_times [0:15];
    reg [63:0] second_burst_time;
    reg [63:0] last_late_time;
    reg [63:0] last_underrun_time;

    always @(posedge clk) begin
        if (rst)
            vita_time <= 64'd0;
        else
            vita_time <= vita_time + 64'd1;

        if (ch0_valid) begin
            captured_samples[sample_count] <= {ch0_q, ch0_i};
            captured_times[sample_count] <= vita_time;
            sample_count <= sample_count + 1;
        end
        if (late_event) begin
            late_count <= late_count + 1;
            last_late_time <= event_time;
        end
        if (seq_error_event)
            seq_error_count <= seq_error_count + 1;
        if (underrun_event) begin
            underrun_count <= underrun_count + 1;
            last_underrun_time <= event_time;
        end
        if (eob_ack_event)
            eob_ack_count <= eob_ack_count + 1;
    end

    custom_tx_control dut (
        .radio_clk(clk),
        .bus_clk(clk),
        .radio_rst(rst),
        .ch0_dac_i(ch0_i),
        .ch0_dac_q(ch0_q),
        .ch0_dac_valid(ch0_valid),
        .ch0_dac_ready(1'b1),
        .ch0_dac_data_valid(),
        .ch1_dac_i(),
        .ch1_dac_q(),
        .ch1_dac_valid(),
        .hb_filter_des_valid(1'b1),
        .vita_time(vita_time),
        .channel_enable(8'h01),
        .tx_samples_per_packet(32'd1),
        .tx_source_sel(3'd1),
        .ignore_tx_timestamps(1'b0),
        .tx_dds_freq_ctrl_word(32'd0),
        .fc_window(32'd32),
        .tx_tvalid(tx_tvalid),
        .tx_tdata(tx_tdata),
        .tx_tlast(tx_tlast),
        .tx_tready(tx_tready),
        .late_event(late_event),
        .seq_error_event(seq_error_event),
        .underrun_event(underrun_event),
        .eob_ack_event(eob_ack_event),
        .event_time(event_time)
    );

    task automatic send_word(input [63:0] data, input last);
        begin
            @(negedge clk);
            tx_tdata = data;
            tx_tlast = last;
            tx_tvalid = 1'b1;
            do begin
                @(posedge clk);
            end while (!tx_tready);
            @(negedge clk);
            tx_tvalid = 1'b0;
            tx_tlast = 1'b0;
        end
    endtask

    task automatic send_packet(
        input [15:0] seq_flags,
        input [63:0] timestamp,
        input [63:0] payload);
        begin
            send_word({16'h5504, seq_flags, 8'h50, 24'd24}, 1'b0);
            send_word(timestamp, 1'b0);
            send_word(payload, 1'b1);
        end
    endtask

    task automatic wait_for_count(input integer selector, input integer value);
        integer timeout;
        begin
            timeout = 0;
            while (timeout < 200 &&
                  !((selector == 0 && sample_count >= value) ||
                    (selector == 1 && late_count >= value) ||
                    (selector == 2 && seq_error_count >= value) ||
                    (selector == 3 && eob_ack_count >= value))) begin
                @(posedge clk);
                timeout = timeout + 1;
            end
            if (timeout == 200)
                $fatal(1, "timeout selector=%0d value=%0d", selector, value);
        end
    endtask

    initial begin
        repeat (5) @(posedge clk);
        rst = 1'b0;

        // Packet 0 is a timed SOB. Packet 1 has an intentionally absurd
        // timestamp: It must still follow packet 0 because EOP is not EOB.
        // Packet 1's zero payload models UHD's padded zero-length EOB call.
        fork
            begin
                send_packet(FLAG_V1 | FLAG_HAS_TIME | FLAG_SOB | 16'd0,
                            64'd30, 64'h0000_0000_1111_2222);
                send_packet(FLAG_V1 | FLAG_HAS_TIME | FLAG_EOB | 16'd1,
                            64'd1000, 64'h0000_0000_0000_0000);
            end
        join

        wait_for_count(0, 2);
        wait_for_count(3, 1);
        if (captured_times[0] < 64'd30)
            $fatal(1, "timed SOB emitted early at %0d", captured_times[0]);
        if (captured_times[1] >= 64'd1000)
            $fatal(1, "middle packet was incorrectly retimed");
        if (captured_samples[0] !== 32'h1111_2222)
            $fatal(1, "first payload corrupted: %h", captured_samples[0]);
        if (captured_samples[1] !== 32'h0000_0000)
            $fatal(1, "padded EOB marker was not transmitted as zero");

        // EOB returned the state machine to IDLE, so a new SOB must wait for
        // its own timestamp.
        second_burst_time = vita_time + 64'd12;
        send_packet(FLAG_V1 | FLAG_HAS_TIME | FLAG_SOB | FLAG_EOB | 16'd2,
                    second_burst_time, 64'h0000_0000_3333_4444);
        wait_for_count(0, 3);
        wait_for_count(3, 2);
        if (captured_times[2] < second_burst_time)
            $fatal(1, "next SOB did not wait for its timestamp");

        // A late timed burst must be discarded, never converted to ASAP.
        send_packet(FLAG_V1 | FLAG_HAS_TIME | FLAG_SOB | FLAG_EOB | 16'd3,
                    vita_time - 64'd4, 64'h0000_0000_5555_6666);
        wait_for_count(1, 1);
        wait_for_count(3, 3);
        repeat (5) @(posedge clk);
        if (sample_count != 3)
            $fatal(1, "late burst leaked a sample");
        if (last_late_time == 64'd0)
            $fatal(1, "late event did not carry a timestamp");

        // A new SOB is a legal sequence resynchronization point.  This models
        // destroying and recreating a UHD TX streamer without resetting FPGA.
        second_burst_time = vita_time + 64'd12;
        send_packet(FLAG_V1 | FLAG_HAS_TIME | FLAG_SOB | FLAG_EOB | 16'd5,
                    second_burst_time, 64'h0000_0000_7777_8888);
        wait_for_count(0, 4);
        wait_for_count(3, 4);
        if (captured_samples[3] !== 32'h7777_8888)
            $fatal(1, "SOB sequence resynchronization corrupted payload");

        // A mid-burst starvation reports UNDERRUN.  The explicit EOB is
        // discarded, but still acknowledged so UHD can start a clean burst.
        second_burst_time = vita_time + 64'd12;
        send_packet(FLAG_V1 | FLAG_HAS_TIME | FLAG_SOB | 16'd6,
                    second_burst_time, 64'h0000_0000_9999_aaaa);
        wait_for_count(0, 5);
        while (underrun_count < 1)
            @(posedge clk);
        if (last_underrun_time == 64'd0)
            $fatal(1, "underrun event did not carry a timestamp");
        send_packet(FLAG_V1 | FLAG_EOB | 16'd7,
                    64'd0, 64'h0000_0000_0000_0000);
        wait_for_count(3, 5);

        second_burst_time = vita_time + 64'd12;
        send_packet(FLAG_V1 | FLAG_HAS_TIME | FLAG_SOB | FLAG_EOB | 16'd8,
                    second_burst_time, 64'h0000_0000_bbbb_cccc);
        wait_for_count(0, 6);
        wait_for_count(3, 6);

        // Sequence continuity is still mandatory between packets in one
        // burst.  Packet 10 is deliberately skipped here.
        second_burst_time = vita_time + 64'd50;
        send_packet(FLAG_V1 | FLAG_HAS_TIME | FLAG_SOB | 16'd9,
                    second_burst_time, 64'h0000_0000_9999_aaaa);
        send_packet(FLAG_V1 | FLAG_EOB | 16'd11,
                    64'd0, 64'h0000_0000_bbbb_cccc);
        wait_for_count(0, 7);
        wait_for_count(2, 1);
        wait_for_count(3, 7);
        repeat (5) @(posedge clk);
        if (sample_count != 7)
            $fatal(1, "sequence-error burst leaked a sample");
        if (underrun_count != 1)
            $fatal(1, "unexpected underrun count %0d", underrun_count);

        $display("PASS custom_tx_burst_tb samples=%0d eob=%0d late=%0d seq=%0d",
                 sample_count, eob_ack_count, late_count, seq_error_count);
        $finish;
    end
endmodule

// The burst test is about metadata/timing.  This lightweight unpack stub
// consumes one 64-bit word per sample strobe and exposes its low complex sample.
module custom_tx_upack #(
    parameter MAX_CHAN = 2,
    parameter SAMPLE_WIDTH = 32
) (
    input  wire radio_clk,
    input  wire radio_rst,
    input  wire [7:0] channel_enable,
    input  wire hb_filter_des_valid,
    output wire ch0_dac_valid,
    output wire ch0_dac_data_valid,
    output wire [15:0] ch0_dac_i,
    output wire [15:0] ch0_dac_q,
    output wire [15:0] ch1_dac_i,
    output wire [15:0] ch1_dac_q,
    input  wire [MAX_CHAN*SAMPLE_WIDTH-1:0] upack_tdata,
    input  wire upack_tvalid,
    output wire upack_tready
);
    assign upack_tready = upack_tvalid & hb_filter_des_valid;
    assign ch0_dac_valid = upack_tready;
    assign ch0_dac_data_valid = upack_tready;
    assign ch0_dac_i = upack_tdata[15:0];
    assign ch0_dac_q = upack_tdata[31:16];
    assign ch1_dac_i = 16'd0;
    assign ch1_dac_q = 16'd0;
endmodule

module dds_source (
    input  wire clk,
    input  wire rst,
    input  wire [31:0] tx_dds_freq_ctrl_word,
    output wire tx_dds_valid,
    output wire [15:0] tx_dds_real,
    output wire [15:0] tx_dds_imag
);
    assign tx_dds_valid = 1'b0;
    assign tx_dds_real = 16'd0;
    assign tx_dds_imag = 16'd0;
endmodule

// Behavioural replacement for the Xilinx SRL primitive used by axi_fifo_short.
module SRLC32E (
    output wire Q,
    output wire Q31,
    input  wire [4:0] A,
    input  wire CE,
    input  wire CLK,
    input  wire D
);
    reg [31:0] storage = 32'd0;
    always @(posedge CLK) begin
        if (CE)
            storage <= {storage[30:0], D};
    end
    assign Q = storage[A];
    assign Q31 = storage[31];
endmodule
