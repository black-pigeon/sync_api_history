`timescale 1ns / 1ps
`default_nettype none

module tb_sample_record;
    localparam integer BYTES_PER_BEAT = 16;
    localparam integer DMA_BLOCK_SIZE = 32'd4194304;
    localparam integer RECORD_BYTES   = 64'd4194304;
    localparam integer RECORD_BYTES_2X = 64'd8388608;

    reg                 radio_clk = 1'b0;
    reg                 bus_clk = 1'b0;
    reg                 rst = 1'b1;
    reg signed [15:0]   ch0_adc_i = 16'sd0;
    reg signed [15:0]   ch0_adc_q = 16'sd0;
    reg signed [15:0]   ch2_adc_i = 16'sd0;
    reg signed [15:0]   ch2_adc_q = 16'sd0;
    reg signed [15:0]   ch4_adc_i = 16'sd0;
    reg signed [15:0]   ch4_adc_q = 16'sd0;
    reg signed [15:0]   ch6_adc_i = 16'sd0;
    reg signed [15:0]   ch6_adc_q = 16'sd0;
    reg                 ssd_exist = 1'b0;
    reg         [3:0]   record_enable_chan = 4'hf;
    reg         [63:0]  record_byte_len = RECORD_BYTES;
    reg                 record_start = 1'b0;
    wire                record_done;
    reg         [31:0]  dma_block_size = DMA_BLOCK_SIZE;
    reg                 dma_tready = 1'b1;
    wire                dma_tvalid;
    wire        [127:0] dma_tdata;
    wire        [15:0]  dma_tkeep;
    wire                dma_tlast;

    integer beat_count = 0;
    integer tlast_count = 0;
    integer premature_tlast_count = 0;
    integer idle_valid_count = 0;
    integer timeout_cycles = 0;
    integer expected_beats = 0;
    integer expected_tlast_count = 0;

    always #5 radio_clk = ~radio_clk;
    always #5 bus_clk = ~bus_clk;

    sample_record dut (
        .radio_clk(radio_clk),
        .rst(rst),
        .ch0_adc_i(ch0_adc_i),
        .ch0_adc_q(ch0_adc_q),
        .ch2_adc_i(ch2_adc_i),
        .ch2_adc_q(ch2_adc_q),
        .ch4_adc_i(ch4_adc_i),
        .ch4_adc_q(ch4_adc_q),
        .ch6_adc_i(ch6_adc_i),
        .ch6_adc_q(ch6_adc_q),
        .ssd_exist(ssd_exist),
        .record_enable_chan(record_enable_chan),
        .record_byte_len(record_byte_len),
        .record_start(record_start),
        .record_done(record_done),
        .dma_block_size(dma_block_size),
        .bus_clk(bus_clk),
        .dma_tready(dma_tready),
        .dma_tvalid(dma_tvalid),
        .dma_tdata(dma_tdata),
        .dma_tkeep(dma_tkeep),
        .dma_tlast(dma_tlast)
    );

    always @(posedge radio_clk) begin
        if (rst) begin
            ch0_adc_i <= 16'sd0;
            ch0_adc_q <= 16'sd1000;
            ch2_adc_i <= 16'sd2000;
            ch2_adc_q <= 16'sd3000;
            ch4_adc_i <= 16'sd4000;
            ch4_adc_q <= 16'sd5000;
            ch6_adc_i <= 16'sd6000;
            ch6_adc_q <= 16'sd7000;
        end else begin
            ch0_adc_i <= ch0_adc_i + 16'sd1;
            ch0_adc_q <= ch0_adc_q + 16'sd1;
            ch2_adc_i <= ch2_adc_i + 16'sd1;
            ch2_adc_q <= ch2_adc_q + 16'sd1;
            ch4_adc_i <= ch4_adc_i + 16'sd1;
            ch4_adc_q <= ch4_adc_q + 16'sd1;
            ch6_adc_i <= ch6_adc_i + 16'sd1;
            ch6_adc_q <= ch6_adc_q + 16'sd1;
        end
    end

    always @(posedge bus_clk) begin
        if (dma_tvalid && dma_tready) begin
            beat_count <= beat_count + 1;

            if (dma_tkeep !== 16'hffff) begin
                $display("ERROR: dma_tkeep is not full at beat %0d: %h", beat_count, dma_tkeep);
                $finish;
            end

            if (dma_tlast) begin
                tlast_count <= tlast_count + 1;
                if ((((beat_count + 1) * BYTES_PER_BEAT) % DMA_BLOCK_SIZE) != 0) begin
                    premature_tlast_count <= premature_tlast_count + 1;
                    $display("ERROR: unexpected tlast at beat %0d", beat_count);
                    $finish;
                end
            end
        end
    end

    task automatic run_record_case;
        input [63:0] bytes;
        begin
        record_byte_len = bytes;
        expected_beats = bytes / BYTES_PER_BEAT;
        expected_tlast_count = bytes / DMA_BLOCK_SIZE;
        beat_count = 0;
        tlast_count = 0;
        premature_tlast_count = 0;
        timeout_cycles = 0;

        @(posedge radio_clk);
        record_start = 1'b1;
        @(posedge radio_clk);
        record_start = 1'b0;

        while ((beat_count < expected_beats) && (timeout_cycles < expected_beats + 50000)) begin
            @(posedge bus_clk);
            timeout_cycles = timeout_cycles + 1;
        end

        repeat (200) @(posedge bus_clk);

        if (beat_count != expected_beats) begin
            $display("ERROR: beat_count=%0d expected=%0d", beat_count, expected_beats);
            $finish;
        end

        if (tlast_count != expected_tlast_count) begin
            $display("ERROR: tlast_count=%0d expected=%0d", tlast_count, expected_tlast_count);
            $finish;
        end

        if (premature_tlast_count != 0) begin
            $display("ERROR: premature_tlast_count=%0d expected=0", premature_tlast_count);
            $finish;
        end

        $display("PASS: bytes=%0d beats=%0d tlast_count=%0d", bytes, beat_count, tlast_count);
        end
    endtask

    initial begin
        repeat (20) @(posedge radio_clk);
        rst = 1'b0;

        repeat (200) @(posedge bus_clk);
        idle_valid_count = beat_count;
        if (idle_valid_count != 0) begin
            $display("ERROR: DMA produced %0d beats before record_start", idle_valid_count);
            $finish;
        end

        run_record_case(RECORD_BYTES);
        repeat (1000) @(posedge bus_clk);
        run_record_case(RECORD_BYTES_2X);
        $finish;
    end
endmodule

`default_nettype wire
