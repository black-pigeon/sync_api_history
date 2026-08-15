`timescale 1ns/1ps

module tx_fc_gen_tb;
    reg clk = 1'b0;
    reg rst = 1'b1;
    always #5 clk = ~clk;

    reg above = 1'b0;
    reg below = 1'b0;
    reg late_event = 1'b0;
    reg seq_event = 1'b0;
    reg underrun_event = 1'b0;
    reg eob_event = 1'b0;
    wire [63:0] data;
    wire valid;
    wire last;

    integer body_count = 0;
    reg [31:0] bodies [0:7];
    reg [63:0] event_times [0:7];

    tx_fc_gen dut (
        .clk(clk),
        .rst(rst),
        .above_fifo_threshold(above),
        .below_fifo_threshold(below),
        .tx_late_event(late_event),
        .tx_seq_error_event(seq_event),
        .tx_underrun_event(underrun_event),
        .tx_eob_ack_event(eob_event),
        .tx_late_event_time(64'h1111_0000_0000_0008),
        .tx_seq_error_event_time(64'h2222_0000_0000_0004),
        .tx_underrun_event_time(64'h3333_0000_0000_0002),
        .tx_eob_ack_event_time(64'h4444_0000_0000_0001),
        .fc_tdata(data),
        .fc_tvalid(valid),
        .fc_tlast(last),
        .fc_tready(1'b1)
    );

    always @(posedge clk) begin
        if (valid && dut.state == dut.TD_TIME)
            event_times[body_count] <= data;
        if (valid && dut.state == dut.TD_BODY) begin
            bodies[body_count] <= data[31:0];
            body_count <= body_count + 1;
        end
    end

    task automatic pulse_two(input integer which_a, input integer which_b);
        begin
            @(negedge clk);
            late_event = (which_a == 0 || which_b == 0);
            seq_event = (which_a == 1 || which_b == 1);
            underrun_event = (which_a == 2 || which_b == 2);
            eob_event = (which_a == 3 || which_b == 3);
            @(negedge clk);
            late_event = 1'b0;
            seq_event = 1'b0;
            underrun_event = 1'b0;
            eob_event = 1'b0;
        end
    endtask

    initial begin
        repeat (4) @(posedge clk);
        rst = 1'b0;

        // TIME_ERROR wins priority, but simultaneous EOB_ACK must remain
        // pending and be serialized immediately afterward.
        pulse_two(0, 3);
        wait (body_count == 2);
        if (bodies[0] !== 32'h00000008 || bodies[1] !== 32'h00000001)
            $fatal(1, "event priority/pending failure: %h %h", bodies[0], bodies[1]);
        if (event_times[0] !== 64'h1111_0000_0000_0008 ||
            event_times[1] !== 64'h4444_0000_0000_0001)
            $fatal(1, "event timestamp failure: %h %h", event_times[0], event_times[1]);

        // A message arriving while another packet is in flight must not be
        // dropped. Queue SEQ_ERROR, then UNDERFLOW one cycle later.
        pulse_two(1, -1);
        @(negedge clk);
        underrun_event = 1'b1;
        @(negedge clk);
        underrun_event = 1'b0;
        wait (body_count == 4);
        if (bodies[2] !== 32'h00000004 || bodies[3] !== 32'h00000002)
            $fatal(1, "busy pending failure: %h %h", bodies[2], bodies[3]);
        if (event_times[2] !== 64'h2222_0000_0000_0004 ||
            event_times[3] !== 64'h3333_0000_0000_0002)
            $fatal(1, "busy timestamp failure: %h %h", event_times[2], event_times[3]);

        $display("PASS tx_fc_gen_tb bodies=%0d", body_count);
        $finish;
    end
endmodule
