`timescale 1ns / 1ps

module tb_fnic_aurora_tx_arbiter_256;

    reg clk = 1'b0;
    reg rst = 1'b1;
    reg enable = 1'b0;

    reg [255:0] ctrl_tdata = 256'd0;
    reg         ctrl_tvalid = 1'b0;
    wire        ctrl_tready;
    reg [255:0] flow_tdata = 256'd0;
    reg         flow_tvalid = 1'b0;
    wire        flow_tready;
    reg [255:0] data_tdata = 256'd0;
    reg         data_tvalid = 1'b0;
    wire        data_tready;
    wire [255:0] m_axis_tdata;
    wire         m_axis_tvalid;
    reg          m_axis_tready = 1'b1;
    wire [31:0] ctrl_grant_count;
    wire [31:0] flow_grant_count;
    wire [31:0] data_grant_count;

    integer errors = 0;

    always #5 clk = ~clk;

    fnic_aurora_tx_arbiter_256 u_arbiter (
        .clk              (clk),
        .rst              (rst),
        .enable           (enable),
        .ctrl_tdata       (ctrl_tdata),
        .ctrl_tvalid      (ctrl_tvalid),
        .ctrl_tready      (ctrl_tready),
        .flow_tdata       (flow_tdata),
        .flow_tvalid      (flow_tvalid),
        .flow_tready      (flow_tready),
        .data_tdata       (data_tdata),
        .data_tvalid      (data_tvalid),
        .data_tready      (data_tready),
        .m_axis_tdata     (m_axis_tdata),
        .m_axis_tvalid    (m_axis_tvalid),
        .m_axis_tready    (m_axis_tready),
        .ctrl_grant_count (ctrl_grant_count),
        .flow_grant_count (flow_grant_count),
        .data_grant_count (data_grant_count)
    );

    task fail;
        input [511:0] msg;
        begin
            errors = errors + 1;
            $display("FAIL: %0s", msg);
        end
    endtask

    task set_flow;
        begin
            flow_tdata = 256'd0;
            flow_tdata[63:0] = {16'h5605, 16'd0, 8'd0, 24'd32};
            flow_tvalid = 1'b1;
        end
    endtask

    task set_ctrl;
        begin
            ctrl_tdata = 256'd0;
            ctrl_tdata[63:0] = {16'h5601, 16'd0, 8'd0, 24'd32};
            ctrl_tvalid = 1'b1;
        end
    endtask

    task set_data;
        input [15:0] seq;
        input integer beat_index;
        begin
            data_tdata = 256'd0;
            if (beat_index == 0)
                data_tdata[63:0] = {16'h5604, seq, 8'd1, 24'd96};
            else
                data_tdata[63:0] = {16'hd000, seq, 16'(beat_index), 16'hcafe};
            data_tvalid = 1'b1;
        end
    endtask

    task check_magic;
        input [15:0] expected;
        input [511:0] msg;
        begin
            #1;
            if (!m_axis_tvalid)
                fail({msg, " no valid"});
            if (m_axis_tdata[63:48] !== expected) begin
                errors = errors + 1;
                $display("FAIL: %0s got_magic=0x%04x expected=0x%04x",
                         msg, m_axis_tdata[63:48], expected);
            end
        end
    endtask

    initial begin
        repeat (6) @(posedge clk);
        rst <= 1'b0;
        enable <= 1'b1;
        @(posedge clk);

        @(negedge clk);
        set_ctrl();
        set_flow();
        set_data(16'd6, 0);
        check_magic(16'h5601, "ctrl should win while idle");
        if (!ctrl_tready || flow_tready || data_tready)
            fail("ready signals wrong for idle ctrl priority");
        @(posedge clk);

        @(negedge clk);
        ctrl_tvalid = 1'b0;
        flow_tvalid = 1'b0;
        data_tvalid = 1'b0;

        @(negedge clk);
        set_flow();
        set_data(16'd7, 0);
        check_magic(16'h5605, "flow should win while idle");
        if (!flow_tready || data_tready)
            fail("ready signals wrong for idle flow priority");
        @(posedge clk);

        @(negedge clk);
        flow_tvalid = 1'b0;
        set_data(16'd7, 0);
        check_magic(16'h5604, "data first beat should follow");
        if (!data_tready)
            fail("data first beat was not ready");
        @(posedge clk);

        @(negedge clk);
        set_flow();
        set_data(16'd7, 1);
        check_magic(16'hd000, "flow must not preempt active data beat 1");
        if (flow_tready || !data_tready)
            fail("ready signals wrong during active data beat 1");
        @(posedge clk);

        @(negedge clk);
        set_flow();
        set_data(16'd7, 2);
        check_magic(16'hd000, "flow must not preempt active data beat 2");
        if (flow_tready || !data_tready)
            fail("ready signals wrong during active data beat 2");
        @(posedge clk);

        @(negedge clk);
        data_tvalid = 1'b0;
        set_flow();
        check_magic(16'h5605, "flow should send after data frame completes");
        if (!flow_tready)
            fail("flow was not ready after data frame");
        @(posedge clk);

        @(negedge clk);
        flow_tvalid = 1'b0;
        data_tvalid = 1'b0;
        repeat (4) @(posedge clk);

        if (flow_grant_count != 32'd2)
            fail("flow grant count mismatch");
        if (data_grant_count != 32'd3)
            fail("data grant count mismatch");
        if (ctrl_grant_count != 32'd1)
            fail("ctrl grant count mismatch");

        if (errors == 0)
            $display("PASS: arbiter ctrl_grants=%0d flow_grants=%0d data_grants=%0d",
                     ctrl_grant_count, flow_grant_count, data_grant_count);
        else begin
            $display("FAIL: errors=%0d", errors);
            $finish;
        end
        $finish;
    end

endmodule
