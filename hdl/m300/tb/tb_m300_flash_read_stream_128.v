`timescale 1ns / 1ps
`default_nettype none

module tb_m300_flash_read_stream_128;
    localparam integer READ_BYTES = 4123;
    localparam [31:0] BASE_ADDR = 32'h0012_3400;

    reg clk = 1'b0;
    reg rst = 1'b1;
    reg start = 1'b0;
    reg [7:0] flash_data = 8'd0;
    reg flash_data_valid = 1'b0;
    reg spi_read_done = 1'b0;
    reg m_axis_tready = 1'b0;

    wire busy;
    wire done;
    wire overflow;
    wire [127:0] m_axis_tdata;
    wire [15:0] m_axis_tkeep;
    wire m_axis_tlast;
    wire m_axis_tvalid;

    integer cycle_count = 0;
    integer feed_index = 0;
    integer received_bytes = 0;
    integer packet_index = 0;
    integer packet_remaining = 0;
    integer lane;
    integer valid_bytes;
    reg expect_header = 1'b1;
    reg failed = 1'b0;

    always #4 clk = ~clk;

    m300_flash_read_stream_128 dut (
        .clk(clk),
        .rst(rst),
        .start(start),
        .base_addr(BASE_ADDR),
        .read_bytes(READ_BYTES),
        .flash_data(flash_data),
        .flash_data_valid(flash_data_valid),
        .spi_read_done(spi_read_done),
        .busy(busy),
        .done(done),
        .overflow(overflow),
        .m_axis_tdata(m_axis_tdata),
        .m_axis_tkeep(m_axis_tkeep),
        .m_axis_tlast(m_axis_tlast),
        .m_axis_tready(m_axis_tready),
        .m_axis_tvalid(m_axis_tvalid)
    );

    task fail;
        input [8*160-1:0] message;
        begin
            $display("FAIL tb_m300_flash_read_stream_128: %0s", message);
            failed = 1'b1;
            $finish;
        end
    endtask

    always @(posedge clk) begin
        if (rst) begin
            cycle_count <= 0;
            m_axis_tready <= 1'b0;
        end else begin
            cycle_count <= cycle_count + 1;
            // Exercise output backpressure, including several consecutive
            // stalled cycles.
            m_axis_tready <= ((cycle_count % 9) >= 3);
        end
    end

    always @(posedge clk) begin
        if (rst || start) begin
            feed_index <= 0;
            flash_data <= 8'd0;
            flash_data_valid <= 1'b0;
            spi_read_done <= 1'b0;
        end else if (busy && feed_index < READ_BYTES) begin
            flash_data <= feed_index[7:0];
            flash_data_valid <= 1'b1;
            feed_index <= feed_index + 1;
        end else begin
            flash_data_valid <= 1'b0;
            if (feed_index == READ_BYTES && !spi_read_done)
                spi_read_done <= 1'b1;
            else
                spi_read_done <= 1'b0;
        end
    end

    always @(posedge clk) begin
        if (!rst && m_axis_tvalid && m_axis_tready) begin
            if (expect_header) begin
                if (m_axis_tdata[63:48] !== 16'h5503)
                    fail("bad header magic");
                if (m_axis_tdata[47:32] !== packet_index[15:0])
                    fail("bad packet sequence");
                if (m_axis_tdata[31:24] !== 8'hf1)
                    fail("bad readback SID");
                if (m_axis_tdata[127:64] !==
                    {32'd0, BASE_ADDR + received_bytes})
                    fail("bad header Flash address");
                packet_remaining = ((READ_BYTES - received_bytes) > 4096) ?
                                   4096 : (READ_BYTES - received_bytes);
                if (m_axis_tdata[23:0] !== packet_remaining + 16)
                    fail("bad packet length");
                if (m_axis_tkeep !== 16'hffff || m_axis_tlast)
                    fail("bad header AXI flags");
                expect_header = 1'b0;
            end else begin
                valid_bytes = (packet_remaining > 16) ? 16 : packet_remaining;
                for (lane = 0; lane < 16; lane = lane + 1) begin
                    if (lane < valid_bytes) begin
                        if (!m_axis_tkeep[lane])
                            fail("payload byte missing from tkeep");
                        if (m_axis_tdata[lane*8 +: 8] !==
                            ((received_bytes + lane) & 8'hff))
                            fail("payload byte mismatch");
                    end else if (m_axis_tkeep[lane]) begin
                        fail("unexpected payload byte in tkeep");
                    end
                end
                if (m_axis_tlast !== (packet_remaining <= 16))
                    fail("bad payload tlast");

                received_bytes = received_bytes + valid_bytes;
                packet_remaining = packet_remaining - valid_bytes;
                if (packet_remaining == 0) begin
                    expect_header = 1'b1;
                    packet_index = packet_index + 1;
                end
            end
        end
    end

    initial begin
        repeat (8) @(posedge clk);
        rst <= 1'b0;
        repeat (3) @(posedge clk);
        start <= 1'b1;
        @(posedge clk);
        start <= 1'b0;

        fork
            begin
                wait (done);
                repeat (3) @(posedge clk);
                if (failed)
                    $finish;
                if (busy)
                    fail("busy remained set after done");
                if (overflow)
                    fail("unexpected FIFO overflow");
                if (received_bytes != READ_BYTES)
                    fail("wrong total payload byte count");
                if (packet_index != 2 || !expect_header)
                    fail("wrong packet count");
                $display("PASS tb_m300_flash_read_stream_128");
                $finish;
            end
            begin
                repeat (30000) @(posedge clk);
                fail("timeout");
            end
        join
    end
endmodule

`default_nettype wire
