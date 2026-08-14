`timescale 1ns/1ps

module tb_dc_tracking;
    reg clk = 1'b0;
    reg rst_n = 1'b0;
    reg signed [11:0] din_i = 12'sd0;
    reg signed [11:0] din_q = 12'sd0;
    wire signed [11:0] dout_i;
    wire signed [11:0] dout_q;

    integer errors = 0;
    integer cycle;

    always #5 clk = ~clk;

    dc_tracking dut (
        .clk                     (clk),
        .fsm_clk                 (clk),
        .rst_n                   (rst_n),
        .din_i                   (din_i),
        .din_q                   (din_q),
        .agc_ena_fsm             (1'b1),
        .cfg_dc_tracking_ena     (1'b1),
        .cfg_acc_num             (2'd2),
        .cfg_fast_settle_num     (8'd38),
        .cfg_fast_settle_coeff   (4'd2),
        .cfg_slow_settle_coeff   (4'd7),
        .cfg_read_dc_result      (1'b0),
        .dout_i                  (dout_i),
        .dout_q                  (dout_q),
        .rpt_dc_result_i         (),
        .rpt_dc_result_q         (),
        .rpt_dc_tracking_state   (),
        .cfg_slow_settle_num     (8'd10),
        .dc_fast_slow_restart_en (1'b1),
        .dc_i_th                 (16'd3),
        .dc_q_th                 (16'd3),
        .vio_cnt_th              (8'd10),
        .vio_cnt_rpt             ()
    );

    task reset_dut;
        begin
            rst_n = 1'b0;
            repeat (8) @(posedge clk);
            rst_n = 1'b1;
            repeat (8) @(posedge clk);
        end
    endtask

    task check_dc;
        input signed [11:0] dc_i;
        input signed [11:0] dc_q;
        integer abs_i;
        integer abs_q;
        begin
            din_i = dc_i;
            din_q = dc_q;
            reset_dut();

            // 55 complete 4096-sample blocks cover the configured fast-settle
            // phase and give the estimator time to reach the input mean.
            for (cycle = 0; cycle < 55 * 4096; cycle = cycle + 1)
                @(posedge clk);

            abs_i = (dout_i < 0) ? -dout_i : dout_i;
            abs_q = (dout_q < 0) ? -dout_q : dout_q;
            $display("DC I=%0d Q=%0d -> estimate I=%0d Q=%0d, output I=%0d Q=%0d vio=%0d state=%0d",
                     dc_i, dc_q, dut.dc_est_i, dut.dc_est_q, dout_i, dout_q,
                     dut.vio_cnt, dut.dc_tracking_state);
            if ((abs_i > 2) || (abs_q > 2)) begin
                $display("ERROR: residual DC exceeds 2 LSB");
                errors = errors + 1;
            end
        end
    endtask

    initial begin
        check_dc( 12'sd1,     -12'sd1);
        check_dc( 12'sd10,    -12'sd10);
        check_dc( 12'sd100,   -12'sd100);
        check_dc( 12'sd500,   -12'sd500);
        check_dc( 12'sd1000,  -12'sd1000);
        check_dc( 12'sd1800,  -12'sd1800);
        check_dc( 12'sd2047,  -12'sd2048);

        if (errors == 0)
            $display("PASS");
        else
            $display("FAIL: %0d case(s)", errors);
        $finish;
    end
endmodule
