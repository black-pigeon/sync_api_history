//
// Copyright 2015 Ettus Research, a National Instruments Company
//
// SPDX-License-Identifier: LGPL-3.0-or-later
//

module gc080x_ref_pll#(
    parameter DEVICE = "TPC116S1", // valid: TPC116S1, LTC2630, AD5640, AD5660/2
    parameter integer REF_CLK_FREQ_HZ = 30_720_000,
    parameter integer LOOP_CLK_FREQ_HZ = 153_600_000
  )(
    input reset,
    input refclk,   // GC080x 30.72 MHz VCTCXO reference clock
    input ref_x,      // PPS or 10 MHz external reference
    input [1:0] ref_select, // 0=PPS, 1=10 MHz, 2=manual DAC
    input [15:0] dac_manual,
    output wire locked,
    output ref_valid,
    output ref_is_10mhz,
    output ref_is_pps,
    output [15:0]   dac_stable,
    input   [15:0]  dac_dflt  ,

    output sclk,
    output mosi,
    output sync_n
    );

    // Base parameters
    // The loop clock must be derived from the VCTCXO being disciplined. Using
    // an unrelated PS FCLK here adds its frequency error to the measurement
    // and prevents the DAC loop from reaching a meaningful lock condition.
    localparam SAMPLE_CLOCK_FREQ=LOOP_CLK_FREQ_HZ;
    localparam REF_FREQ_PPS=1;
    localparam REF_FREQ_10MHZ=10_000_000;
    localparam PFD_FREQ_PPS=1;
    localparam PFD_FREQ_10MHZ=10;
    localparam REF_SEL_PPS=2'd0;
    localparam REF_SEL_10MHZ=2'd1;
    localparam REF_SEL_MANUAL=2'd2;
    wire loop_clk_raw;
    wire loop_clk;
    wire loop_clkfb_raw;
    wire loop_clk_locked;

    // 30.72 MHz * 30 / 6 = 153.6 MHz. The PLL VCO runs at 921.6 MHz.
    PLLE2_ADV #(
        .BANDWIDTH("OPTIMIZED"),
        .COMPENSATION("INTERNAL"),
        .STARTUP_WAIT("FALSE"),
        .DIVCLK_DIVIDE(1),
        .CLKFBOUT_MULT(30),
        .CLKFBOUT_PHASE(0.0),
        .CLKOUT0_DIVIDE(6),
        .CLKOUT0_DUTY_CYCLE(0.5),
        .CLKOUT0_PHASE(0.0),
        .CLKIN1_PERIOD(1_000_000_000.0 / REF_CLK_FREQ_HZ)
    ) u_gc080x_loop_clk_pll (
        .CLKIN1(refclk),
        .CLKIN2(1'b0),
        .CLKINSEL(1'b1),
        // INTERNAL compensation requires the feedback output to return
        // directly to CLKFBIN on the same PLL primitive.
        .CLKFBIN(loop_clkfb_raw),
        .CLKFBOUT(loop_clkfb_raw),
        .CLKOUT0(loop_clk_raw),
        .CLKOUT1(),
        .CLKOUT2(),
        .CLKOUT3(),
        .CLKOUT4(),
        .CLKOUT5(),
        .LOCKED(loop_clk_locked),
        .PWRDWN(1'b0),
        .RST(reset),
        .DADDR(7'd0),
        .DCLK(1'b0),
        .DEN(1'b0),
        .DI(16'd0),
        .DO(),
        .DRDY(),
        .DWE(1'b0)
    );

    BUFG u_gc080x_loop_clk_buf (
        .I(loop_clk_raw),
        .O(loop_clk)
    );

    // Assert reset immediately if PS reset is active or the internal PLL
    // loses refclk. Deassert it synchronously in the 153.6 MHz loop domain.
    // This prevents state-machine reset recovery from violating removal time.
    wire loop_reset_async = reset | ~loop_clk_locked;
    (* ASYNC_REG = "TRUE" *) reg [2:0] loop_reset_pipe;
    always @(posedge loop_clk or posedge loop_reset_async) begin
        if (loop_reset_async)
            loop_reset_pipe <= 3'b111;
        else
            loop_reset_pipe <= {loop_reset_pipe[1:0], 1'b0};
    end
    wire loop_reset = loop_reset_pipe[2];

    // PS control values change infrequently and remain stable. Synchronize
    // them again because the loop now runs in its VCTCXO-derived clock domain.
    (* ASYNC_REG = "TRUE" *) reg [1:0] ref_select_meta;
    (* ASYNC_REG = "TRUE" *) reg [1:0] ref_select_loop;
    (* ASYNC_REG = "TRUE" *) reg [15:0] dac_manual_meta;
    (* ASYNC_REG = "TRUE" *) reg [15:0] dac_manual_loop;
    reg [1:0] ref_select_loop_d;
    wire ref_source_changed = (ref_select_loop != ref_select_loop_d);
    always @(posedge loop_clk) begin
        if (loop_reset) begin
            ref_select_meta <= REF_SEL_PPS;
            ref_select_loop <= REF_SEL_PPS;
            ref_select_loop_d <= REF_SEL_PPS;
            dac_manual_meta <= 16'h8000;
            dac_manual_loop <= 16'h8000;
        end else begin
            ref_select_meta <= ref_select;
            ref_select_loop <= ref_select_meta;
            ref_select_loop_d <= ref_select_loop;
            dac_manual_meta <= dac_manual;
            dac_manual_loop <= dac_manual_meta;
        end
    end

    wire manual_mode = (ref_select_loop == REF_SEL_MANUAL);
    wire external_mode = (ref_select_loop == REF_SEL_PPS) ||
                         (ref_select_loop == REF_SEL_10MHZ);
    wire selected_10mhz = (ref_select_loop == REF_SEL_10MHZ);

    // Lock detection parameters
    localparam LOCK_TOLERANCE_PPM=1;
    localparam LOCK_MARGIN_PPS=(SAMPLE_CLOCK_FREQ/PFD_FREQ_PPS)*LOCK_TOLERANCE_PPM/1_000_000;
    localparam LOCK_MARGIN_10MHZ=(SAMPLE_CLOCK_FREQ/PFD_FREQ_10MHZ)*LOCK_TOLERANCE_PPM/1_000_000;

    // Reference frequency detection parameters
    // PPS is checked against the VCTCXO-derived clock. For 10 MHz the ideal
    // sampled period is only 15.36 loop clocks, so the acceptance window must
    // also allow the integer-cycle CDC quantization and synchronizer jitter.
    localparam REF_PERIOD_PPS=SAMPLE_CLOCK_FREQ/REF_FREQ_PPS;
    localparam REF_PERIOD_10MHZ=SAMPLE_CLOCK_FREQ/REF_FREQ_10MHZ;
    localparam REF_PERIOD_PPS_MIN=REF_PERIOD_PPS-(REF_PERIOD_PPS*10/1_000_000)-1;
    localparam REF_PERIOD_PPS_MAX=REF_PERIOD_PPS+(REF_PERIOD_PPS*10/1_000_000)+1;
    localparam REF_PERIOD_10MHZ_MIN=REF_PERIOD_10MHZ-3;
    localparam REF_PERIOD_10MHZ_MAX=REF_PERIOD_10MHZ+4;

    // R divider parameters
    localparam RDIV_PPS=REF_FREQ_PPS/PFD_FREQ_PPS;
    localparam RDIV_10MHZ=REF_FREQ_10MHZ/PFD_FREQ_10MHZ;

    // Local divider parameters. loop_clk is generated from the VCTCXO, so
    // comparing this divider with the external R divider closes the physical
    // loop through TPC116S1 and the 30.72 MHz oscillator.
    localparam NDIV_PPS=LOOP_CLK_FREQ_HZ/PFD_FREQ_PPS;
    localparam NDIV_10MHZ=LOOP_CLK_FREQ_HZ/PFD_FREQ_10MHZ;

    // PFD parameters
    localparam PFD_PERIOD_PPS=SAMPLE_CLOCK_FREQ/PFD_FREQ_PPS;
    localparam PFD_PERIOD_10MHZ=SAMPLE_CLOCK_FREQ/PFD_FREQ_10MHZ;


    // Synchronize the selected external input into the VCTCXO-derived loop
    // clock domain.
    (* ASYNC_REG = "TRUE" *) reg [3:0] refsmp;
    always @(posedge loop_clk) begin
        if (loop_reset) begin
            refsmp <= 4'd0;
        end else begin
            refsmp <= {refsmp[2:0],ref_x};
        end
    end

    // rising edge detection
    wire ref_rising = (refsmp[3:2] == 2'b01);

    // reference frequency detection
    reg [27:0] refcnt;
    reg ref_detected;
    reg ref_is_10M_int;
    reg ref_is_pps_int;
    wire valid_ref = ref_is_10M_int | ref_is_pps_int;
    always @(posedge loop_clk) begin
        if (loop_reset || ref_source_changed || !external_mode) begin
            refcnt <= 28'd0;
            ref_detected <= 1'b0;
            ref_is_10M_int <= 1'b0;
            ref_is_pps_int <= 1'b0;
        end
        else if (ref_rising) begin
            refcnt <= 28'd1;
            ref_detected <= 1'b1;
            ref_is_10M_int <= selected_10mhz &&
                          ((refcnt >= REF_PERIOD_10MHZ_MIN) && (refcnt <= REF_PERIOD_10MHZ_MAX));
            ref_is_pps_int <= !selected_10mhz &&
                          ((refcnt >= REF_PERIOD_PPS_MIN) && (refcnt <= REF_PERIOD_PPS_MAX));
        end
        else if ((selected_10mhz && (refcnt > REF_PERIOD_10MHZ_MAX)) ||
                 (!selected_10mhz && (refcnt > REF_PERIOD_PPS_MAX))) begin
            // consider the reference lost
            refcnt <= 28'd0;
            ref_detected <= 1'b0;
            ref_is_10M_int <= 1'b0;
            ref_is_pps_int <= 1'b0;
        end
        else if (ref_detected)
            refcnt <= refcnt + 28'd1;
    end

    // R divider
    reg [23:0] rcnt;
    reg r_rising;
    always @(posedge loop_clk) begin
        if (loop_reset || ref_source_changed || ~valid_ref) begin
            rcnt <= 24'd0;
            r_rising <= 1'b0;
        end else if (ref_rising) begin
            if (ref_is_10M_int) begin
                // Terminal-count convention gives exactly 1,000,000 input
                // edges per 10 Hz R-divider pulse (not 1,000,001).
                if (rcnt == RDIV_10MHZ - 1) begin
                    rcnt <= 24'd0;
                    r_rising <= 1'b1;
                end else begin
                    rcnt <= rcnt + 1'b1;
                    r_rising <= 1'b0;
                end
            end else begin
                rcnt <= 24'd0;
                r_rising <= ref_is_pps_int;
            end
        end else begin
            r_rising <= 1'b0;
        end
    end

    // Divide the VCTCXO-derived loop clock down to the common PFD rate.
    // Align N to the first valid external R edge, then let it free-run.
    wire [31:0] ndiv = ref_is_10M_int ? NDIV_10MHZ : NDIV_PPS;
    reg [31:0] ncnt;
    reg n_rising;
    reg n_started;
    always @(posedge loop_clk) begin
        if (loop_reset || ref_source_changed || ~valid_ref) begin
            ncnt <= 32'd0;
            n_rising <= 1'b0;
            n_started <= 1'b0;
        end else if (!n_started) begin
            n_rising <= 1'b0;
            if (r_rising) begin
                ncnt <= 32'd1;
                n_started <= 1'b1;
            end
        end else if (ncnt == ndiv) begin
            ncnt <= 32'd1;
            n_rising <= 1'b1;
        end else begin
            ncnt <= ncnt + 1'b1;
            n_rising <= 1'b0;
        end
    end

    // Frequency Counter
    wire signed [28:0] period = ref_is_10M_int ? PFD_PERIOD_10MHZ : PFD_PERIOD_PPS;
    reg signed [28:0] r_period_cnt;
    reg signed [28:0] freq_err;
    always @(posedge loop_clk) begin
        if (loop_reset | ref_source_changed | ~valid_ref) begin
            r_period_cnt <= 29'sd0;
            freq_err <= 29'sd0;
        end
        else if (r_rising) begin
            r_period_cnt <= 29'sd1;
            freq_err <= period - r_period_cnt;
        end
        else
            r_period_cnt <= r_period_cnt + 28'd1;
    end

    // Phase Counter
    reg signed [28:0] lead_cnt;
    reg lead_cnt_ena;
    reg signed [28:0] lead;
    always @(posedge loop_clk) begin
        // Count how much N leads R
        // The count is negative because it measures
        // how much the VCTCXO must be slowed down.
        if (ref_source_changed | ~valid_ref | ~n_started | n_rising) begin
            lead_cnt <= 29'sd0;
            lead_cnt_ena <= 1'b1;
            // The first R pulse starts N. Treat that deliberate alignment as
            // zero phase error instead of counting the reference-acquisition
            // interval as an apparent lead.
            if (r_rising)
                lead <= 29'sd0;
        end
        else if (r_rising) begin
            if (lead_cnt_ena)
                lead <= lead_cnt - 29'sd1;
            else begin
                // R rising with no preceding N rising.
                // N has changed from leading to lagging R,
                // but we don't yet know by how much so
                // assume 1.
                lead <= 29'sd1;
            end
            lead_cnt_ena <= 1'b0;
        end
        else if (lead_cnt_ena)
            lead_cnt <= lead_cnt - 29'sd1;
    end

    // PFD State Machine
    localparam MEASURE=4'd0;
    localparam CAPTURE=4'd1;
    localparam CAPTURE_LAG=4'd2;
    localparam CAPTURE_LEAD=4'd3;
    localparam CALCULATE_ERROR=4'd4;
    localparam CALCULATE_10M_GAIN=4'd5;
    localparam CALCULATE_ADJUSTMENT=4'd6;
    localparam CALCULATE_OUTPUT_VALUE=4'd7;
    localparam APPLY_OUTPUT_VALUE=4'd8;
    reg [3:0] state;
    reg [15:0] daco;
    wire signed [28:0] lock_margin = ref_is_10M_int ? LOCK_MARGIN_10MHZ : LOCK_MARGIN_PPS;
    wire signed [28:0] lag = lead + period;
    reg signed [28:0] phase_err;
    reg signed [28:0] err;
    reg signed [28:0] shift;
    reg signed [28:0] adj;
    wire signed [28:0] dacv = {13'd0, daco};
    reg signed [28:0] sum;
    reg [2:0] ld;
    always @(posedge loop_clk) begin
        if (loop_reset || ref_source_changed) begin
            state <= MEASURE;
            daco <= dac_dflt;
            err <= 29'sd0;
            shift <= 29'sd0;
            adj <= 29'sd0;
            ld <= 3'd0;
        end
        else if (manual_mode) begin
            // Manual mode bypasses reference validation and the feedback loop.
            daco <= dac_manual_loop;
            state <= MEASURE;
            ld <= 3'd0;
        end
        else if (~valid_ref) begin
            state <= MEASURE;
            daco <= dac_dflt;
            err <= 29'sd0;
            shift <= 29'sd0;
            adj <= 29'sd0;
            ld <= 3'd0;
        end
        else begin
            case(state)
                MEASURE: begin
                    if (r_rising)
                        state <= CAPTURE;
                end
                CAPTURE: begin
                    if (lag < -lead)
                        state <= CAPTURE_LAG;
                    else
                        state <= CAPTURE_LEAD;
                end
                CAPTURE_LAG: begin
                    phase_err <= lag;
                    ld <= {ld[1:0], (lag <= lock_margin)};
                    state <= CALCULATE_ERROR;
                end
                CAPTURE_LEAD: begin
                    phase_err <= lead;
                    ld <= {ld[1:0], (-lead <= lock_margin)};
                    state <= CALCULATE_ERROR;
                end
                CALCULATE_ERROR: begin
                    err <= phase_err + freq_err;
                    state <= ref_is_10M_int ? CALCULATE_10M_GAIN : CALCULATE_ADJUSTMENT;
                end
                CALCULATE_10M_GAIN: begin
                    shift <= (err < -7 || err > 7) ? 7 : (err < 0 ? -err : err);
                    state <= CALCULATE_ADJUSTMENT;
                end
                CALCULATE_ADJUSTMENT: begin
                    // The VCTCXO is +/-5 ppm from 0.3V to 1.5V and the DAC is 16 bits,
                    // which works out to 0.000228885 ppm per DAC unit.
                    // Error is measured with the 153.6 MHz VCTCXO-derived
                    // clock. At the 10 Hz PFD rate, one tick is about
                    // 0.065 ppm. Closed-loop gains still require board-level
                    // tuning because the oscillator/DAC transfer varies.
                    // Theory is nice, but the proportional and integral gains used here
                    // were determined through manual tuning.
                    if (ref_is_10M_int)
                        adj <= (err <<< shift);
                    else
                        adj <= (err <<< 4) - err;
                    state <= CALCULATE_OUTPUT_VALUE;
                end
                CALCULATE_OUTPUT_VALUE: begin
                    sum <= dacv + adj;
                    state <= APPLY_OUTPUT_VALUE;
                end
                APPLY_OUTPUT_VALUE: begin
                    // Clip and apply
                    if (sum < 29'sd0)
                        daco <= 16'd0;
                    else if (sum > 29'sd65535)
                        daco <= 16'd65535;
                    else
                        daco <= sum[15:0];
                    state <= MEASURE;
                end
                default: begin
                    state <= MEASURE;
                end
            endcase
        end
    end

    reg discipline_locked;
    always @(posedge loop_clk) begin
        if (loop_reset || ref_source_changed)
            discipline_locked <= 1'b0;
        else
            discipline_locked <= external_mode && valid_ref && (ld == 3'b111);
    end

    // Combinationally gate status with the internal clock PLL. If refclk is
    // lost, loop_clk may stop before its sequential state can clear itself.
    assign locked = loop_clk_locked && discipline_locked;
    assign ref_valid = loop_clk_locked && external_mode && valid_ref;
    assign ref_is_10mhz = loop_clk_locked && external_mode && ref_is_10M_int;
    assign ref_is_pps = loop_clk_locked && external_mode && ref_is_pps_int;

    generate
        if (DEVICE=="TPC116S1") begin
          TPC116S1_spi u_tpc116s1_spi (
            .clk(loop_clk),
            .rst(loop_reset),
            .data(daco),
            .sclk(sclk),
            .mosi(mosi),
            .sync_n(sync_n)
          );
        end else if (DEVICE=="AD5660") begin
          ad5662_auto_spi dac
          (
            .clk(loop_clk),
            .dat(daco),
            .sclk(sclk),
            .mosi(mosi),
            .sync_n(sync_n)
          );
        end  else if (DEVICE=="AD5640") begin
          ad5640_spi u_ad5640_spi(
              .clk  ( loop_clk  ),
              .rst  ( loop_reset  ),
              .data ( daco[15:2] ),
              .sclk ( sclk ),
              .mosi ( mosi ),
              .sync_n  ( sync_n  )
          ); 
        end else begin
          ltc2630_spi u_ltc2630_spi(
              .clk  ( loop_clk  ),
              .rst  ( loop_reset),
              .data ( daco ),
              .sclk ( sclk ),
              .mosi ( mosi ),
              .sync_n  ( sync_n  )
          );
        end
    endgenerate

    assign  dac_stable = daco;



`ifndef SIMULATION
    // GC080x reference PLL debug ILA. The ILA is sampled in the 153.6 MHz
    // VCTCXO-derived domain used by the feedback loop.
    wire [255:0] probe0;
    assign probe0 = {
        daco,               // [255:240] active TPC116S1 DAC code
        dac_manual_loop,    // [239:224] synchronized manual DAC code
        refcnt,             // [223:196] selected external-reference period
        rcnt,               // [195:172] external-reference R divider
        ncnt,               // [171:140] 153.6 MHz local N divider
        freq_err,           // [139:111] signed frequency error
        phase_err,          // [110:82]  signed captured phase error
        err,                // [81:53]   signed combined loop error
        adj,                // [52:24]   signed DAC correction
        state,              // [23:20]   PLL state machine
        ld,                 // [19:17]   consecutive lock samples
        ref_select_loop,    // [16:15]   0=PPS, 1=10 MHz, 2=manual
        locked,             // [14]
        valid_ref,          // [13]
        ref_is_10M_int,     // [12]
        ref_is_pps_int,     // [11]
        ref_detected,       // [10]
        external_mode,      // [9]
        manual_mode,        // [8]
        ref_rising,         // [7]
        loop_clk_locked,    // [6]       internal FPGA PLL lock
        r_rising,           // [5]
        n_rising,           // [4]
        ref_x,              // [3]
        sclk,               // [2]
        mosi,               // [1]
        sync_n              // [0]
    };

    ila_0 u_ila_gc080x_ref_pll (
        .clk(loop_clk),
        .probe0(probe0)
    );
`endif

endmodule
