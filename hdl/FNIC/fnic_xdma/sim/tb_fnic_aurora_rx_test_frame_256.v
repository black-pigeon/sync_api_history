`timescale 1ns / 1ps

module tb_fnic_aurora_rx_test_frame_256;

    localparam [15:0] MAGIC_TYPE_RX_DATA = 16'h5603;
    localparam [23:0] PACKET_BYTES = 24'd1040;
    localparam [7:0]  SID = 8'h5a;
    localparam integer PACKET_BEATS = (PACKET_BYTES + 31) / 32;

    reg clk = 1'b0;
    reg rst = 1'b1;
    reg enable = 1'b0;
    reg tready = 1'b1;

    wire [255:0] tdata;
    wire         tvalid;
    wire [15:0]  src_packet_seq;
    wire [31:0]  src_packet_count;
    wire [31:0]  src_beat_count;

    wire [31:0] frame_count;
    wire [31:0] beat_count;
    wire [31:0] bad_magic_count;
    wire [31:0] bad_length_count;
    wire [31:0] seq_jump_count;
    wire [31:0] short_frame_count;
    wire [63:0] last_header;
    wire [63:0] last_timestamp;
    wire [15:0] last_seq;
    wire [7:0]  last_sid;
    wire [23:0] last_length;
    wire        frame_active;
    wire        frame_good;

    integer errors = 0;
    integer accepted_beats = 0;

    t510_fnic_aurora_rx_test_source_256 #(
        .PACKET_BYTES(PACKET_BYTES),
        .SID(SID)
    ) u_source (
        .clk(clk),
        .rst(rst),
        .enable(enable),
        .pause(1'b0),
        .m_axis_tdata(tdata),
        .m_axis_tvalid(tvalid),
        .m_axis_tready(tready),
        .packet_seq(src_packet_seq),
        .packet_count(src_packet_count),
        .beat_count(src_beat_count)
    );

    fnic_aurora_rx_frame_check_256 #(
        .MAGIC_TYPE_RX_DATA(MAGIC_TYPE_RX_DATA)
    ) u_check (
        .clk(clk),
        .rst(rst),
        .enable(enable),
        .s_axis_tdata(tdata),
        .s_axis_tvalid(tvalid && tready),
        .frame_count(frame_count),
        .beat_count(beat_count),
        .bad_magic_count(bad_magic_count),
        .bad_length_count(bad_length_count),
        .seq_jump_count(seq_jump_count),
        .short_frame_count(short_frame_count),
        .last_header(last_header),
        .last_timestamp(last_timestamp),
        .last_seq(last_seq),
        .last_sid(last_sid),
        .last_length(last_length),
        .frame_active(frame_active),
        .frame_good(frame_good)
    );

    always #4 clk = ~clk;

    task fail;
        input [511:0] msg;
        begin
            errors = errors + 1;
            $display("FAIL: %0s", msg);
        end
    endtask

    always @(posedge clk) begin
        if (rst || !enable) begin
            accepted_beats <= 0;
        end else if (tvalid && tready) begin
            accepted_beats <= accepted_beats + 1;

            if ((accepted_beats % PACKET_BEATS) == 0) begin
                if (tdata[63:48] !== MAGIC_TYPE_RX_DATA)
                    fail("magic mismatch on first beat");
                if (tdata[31:24] !== SID)
                    fail("sid mismatch on first beat");
                if (tdata[23:0] !== PACKET_BYTES)
                    fail("length mismatch on first beat");
                if (tdata[159:128] !== 32'd0)
                    fail("first payload word mismatch");
                if (tdata[191:160] !== 32'd1)
                    fail("second payload word mismatch");
            end
        end
    end

    initial begin
        repeat (8) @(posedge clk);
        rst <= 1'b0;
        enable <= 1'b1;

        repeat (3 * PACKET_BEATS) @(posedge clk);

        tready <= 1'b0;
        repeat (5) @(posedge clk);
        tready <= 1'b1;

        repeat (5 * PACKET_BEATS) @(posedge clk);

        if (frame_count < 32'd8)
            fail("too few frames checked");
        if (bad_magic_count !== 32'd0)
            fail("bad magic counter nonzero");
        if (bad_length_count !== 32'd0)
            fail("bad length counter nonzero");
        if (seq_jump_count !== 32'd0)
            fail("seq jump counter nonzero");
        if (short_frame_count !== 32'd0)
            fail("short frame counter nonzero");
        if (last_header[63:48] !== MAGIC_TYPE_RX_DATA)
            fail("last header magic mismatch");
        if (last_sid !== SID)
            fail("last sid mismatch");
        if (last_length !== PACKET_BYTES)
            fail("last length mismatch");

        if (errors == 0) begin
            $display("PASS: checked %0d frames, %0d beats", frame_count, beat_count);
        end else begin
            $display("FAIL: %0d errors", errors);
        end

        $finish;
    end

endmodule
