`default_nettype none
`timescale 1ns / 1ps

module tb_axis_fifo_async_small;

    localparam integer DATA_WIDTH = 128;
    localparam integer KEEP_WIDTH = 16;
    localparam integer ADDR_WIDTH = 4;
    localparam integer TEST_BEATS = 97;
    localparam integer TIMEOUT_CYCLES = 2000;

    reg                     s_axis_aclk;
    reg                     s_axis_aresetn;
    reg                     s_axis_tvalid;
    wire                    s_axis_tready;
    reg  [DATA_WIDTH-1:0]   s_axis_tdata;
    reg  [KEEP_WIDTH-1:0]   s_axis_tkeep;
    reg                     s_axis_tlast;

    reg                     m_axis_aclk;
    reg                     m_axis_aresetn;
    wire                    m_axis_tvalid;
    reg                     m_axis_tready;
    wire [DATA_WIDTH-1:0]   m_axis_tdata;
    wire [KEEP_WIDTH-1:0]   m_axis_tkeep;
    wire                    m_axis_tlast;

    wire                    s_fifo_full;
    wire                    m_fifo_empty;

    integer                 send_count;
    integer                 recv_count;
    integer                 error_count;
    integer                 timeout_count;
    integer                 m_ready_count;
    integer                 s_gap_count;

    axis_fifo_async_small #(
        .DATA_WIDTH(DATA_WIDTH),
        .KEEP_WIDTH(KEEP_WIDTH),
        .ADDR_WIDTH(ADDR_WIDTH)
    ) dut (
        .s_axis_aclk    (s_axis_aclk),
        .s_axis_aresetn (s_axis_aresetn),
        .s_axis_tvalid  (s_axis_tvalid),
        .s_axis_tready  (s_axis_tready),
        .s_axis_tdata   (s_axis_tdata),
        .s_axis_tkeep   (s_axis_tkeep),
        .s_axis_tlast   (s_axis_tlast),

        .m_axis_aclk    (m_axis_aclk),
        .m_axis_aresetn (m_axis_aresetn),
        .m_axis_tvalid  (m_axis_tvalid),
        .m_axis_tready  (m_axis_tready),
        .m_axis_tdata   (m_axis_tdata),
        .m_axis_tkeep   (m_axis_tkeep),
        .m_axis_tlast   (m_axis_tlast),

        .s_fifo_full    (s_fifo_full),
        .m_fifo_empty   (m_fifo_empty)
    );

    initial begin
        s_axis_aclk = 1'b0;
        forever #5 s_axis_aclk = ~s_axis_aclk;
    end

    initial begin
        m_axis_aclk = 1'b0;
        #2.5;
        forever #5 m_axis_aclk = ~m_axis_aclk;
    end

    function [DATA_WIDTH-1:0] beat_data;
        input integer beat_index;
        begin
            beat_data = {
                32'h5A5A0000 ^ beat_index[31:0],
                32'hA5A50000 + beat_index[31:0],
                32'h12340000 | beat_index[31:0],
                beat_index[31:0]
            };
        end
    endfunction

    function [KEEP_WIDTH-1:0] beat_keep;
        input integer beat_index;
        begin
            if (beat_index == TEST_BEATS - 1)
                beat_keep = 16'h00ff;
            else
                beat_keep = 16'hffff;
        end
    endfunction

    function beat_last;
        input integer beat_index;
        begin
            beat_last = ((beat_index % 7) == 6) || (beat_index == TEST_BEATS - 1);
        end
    endfunction

    task drive_current_beat;
        input integer beat_index;
        begin
            s_axis_tdata <= beat_data(beat_index);
            s_axis_tkeep <= beat_keep(beat_index);
            s_axis_tlast <= beat_last(beat_index);
        end
    endtask

    initial begin
        s_axis_aresetn = 1'b0;
        m_axis_aresetn = 1'b0;
        s_axis_tvalid  = 1'b0;
        s_axis_tdata   = {DATA_WIDTH{1'b0}};
        s_axis_tkeep   = {KEEP_WIDTH{1'b0}};
        s_axis_tlast   = 1'b0;
        m_axis_tready  = 1'b0;
        send_count     = 0;
        recv_count     = 0;
        error_count    = 0;
        timeout_count  = 0;
        m_ready_count  = 0;
        s_gap_count    = 0;

        repeat (8) @(posedge s_axis_aclk);
        s_axis_aresetn = 1'b1;
        repeat (2) @(posedge m_axis_aclk);
        m_axis_aresetn = 1'b1;
    end

    always @(posedge s_axis_aclk) begin
        if (s_axis_aresetn == 1'b0) begin
            s_axis_tvalid <= 1'b0;
            s_axis_tdata  <= {DATA_WIDTH{1'b0}};
            s_axis_tkeep  <= {KEEP_WIDTH{1'b0}};
            s_axis_tlast  <= 1'b0;
            send_count    <= 0;
            s_gap_count   <= 0;
        end else begin
            if (s_axis_tvalid && s_axis_tready) begin
                send_count <= send_count + 1;

                if ((send_count + 1) >= TEST_BEATS) begin
                    s_axis_tvalid <= 1'b0;
                    s_axis_tdata  <= {DATA_WIDTH{1'b0}};
                    s_axis_tkeep  <= {KEEP_WIDTH{1'b0}};
                    s_axis_tlast  <= 1'b0;
                end else if ((send_count % 11) == 10) begin
                    s_axis_tvalid <= 1'b0;
                    s_gap_count   <= 2;
                end else begin
                    drive_current_beat(send_count + 1);
                end
            end else if (!s_axis_tvalid && (send_count < TEST_BEATS)) begin
                if (s_gap_count != 0) begin
                    s_gap_count <= s_gap_count - 1;
                end else begin
                    s_axis_tvalid <= 1'b1;
                    drive_current_beat(send_count);
                end
            end
        end
    end

    always @(posedge m_axis_aclk) begin
        if (m_axis_aresetn == 1'b0) begin
            m_axis_tready <= 1'b0;
            m_ready_count <= 0;
        end else begin
            m_ready_count <= m_ready_count + 1;

            if ((m_ready_count % 17) < 5)
                m_axis_tready <= 1'b0;
            else
                m_axis_tready <= 1'b1;
        end
    end

    always @(posedge m_axis_aclk) begin
        if (m_axis_aresetn == 1'b0) begin
            recv_count <= 0;
        end else if (m_axis_tvalid && m_axis_tready) begin
            if (m_axis_tdata !== beat_data(recv_count)) begin
                $display("[%0t] DATA ERROR beat=%0d got=%032h exp=%032h",
                         $time, recv_count, m_axis_tdata, beat_data(recv_count));
                error_count <= error_count + 1;
            end

            if (m_axis_tkeep !== beat_keep(recv_count)) begin
                $display("[%0t] KEEP ERROR beat=%0d got=%04h exp=%04h",
                         $time, recv_count, m_axis_tkeep, beat_keep(recv_count));
                error_count <= error_count + 1;
            end

            if (m_axis_tlast !== beat_last(recv_count)) begin
                $display("[%0t] LAST ERROR beat=%0d got=%0b exp=%0b",
                         $time, recv_count, m_axis_tlast, beat_last(recv_count));
                error_count <= error_count + 1;
            end

            recv_count <= recv_count + 1;
        end
    end

    always @(posedge m_axis_aclk) begin
        if (m_axis_aresetn == 1'b0) begin
            timeout_count <= 0;
        end else begin
            timeout_count <= timeout_count + 1;

            if (recv_count == TEST_BEATS) begin
                repeat (5) @(posedge m_axis_aclk);

                if (error_count == 0) begin
                    $display("PASS: received %0d AXIS beats without mismatch.", TEST_BEATS);
                end else begin
                    $display("FAIL: received %0d AXIS beats with %0d mismatch(es).",
                             recv_count, error_count);
                end

                $finish;
            end

            if (timeout_count > TIMEOUT_CYCLES) begin
                $display("FAIL: timeout. sent=%0d received=%0d errors=%0d",
                         send_count, recv_count, error_count);
                $finish;
            end
        end
    end

endmodule

`default_nettype wire
