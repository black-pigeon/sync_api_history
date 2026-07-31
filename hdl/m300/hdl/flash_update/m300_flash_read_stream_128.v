`timescale 1ns / 1ps
`default_nettype none

// Buffers bytes returned by the serial Flash controller and emits M300 C2H
// packets. Each packet has the normal 16-byte M300 header followed by at most
// 4 KiB of raw Flash data, so the host can use the existing XDMA receive path.
module m300_flash_read_stream_128 #(
    // Host software limits each serial-Flash read command to 4 KiB.  One
    // complete command therefore fits even if C2H is temporarily stalled.
    parameter integer FIFO_DEPTH = 4096,
    parameter integer PACKET_PAYLOAD_BYTES = 4096
) (
    input  wire         clk,
    input  wire         rst,
    input  wire         start,
    input  wire [31:0]  base_addr,
    input  wire [31:0]  read_bytes,

    input  wire [7:0]   flash_data,
    input  wire         flash_data_valid,
    input  wire         spi_read_done,

    output reg          busy,
    output reg          done,
    output reg          overflow,

    output wire [127:0] m_axis_tdata,
    output wire [15:0]  m_axis_tkeep,
    output wire         m_axis_tlast,
    input  wire         m_axis_tready,
    output wire         m_axis_tvalid
);

    localparam integer PTR_WIDTH = $clog2(FIFO_DEPTH);
    localparam [1:0] ST_IDLE = 2'd0;
    localparam [1:0] ST_HEADER = 2'd1;
    localparam [1:0] ST_PAYLOAD = 2'd2;

    // Without an explicit style Vivado 2019.1 implemented this 32 Kibit
    // buffer as thousands of LUTs, perturbing placement of unrelated AD9361
    // logic.  This is a synchronous simple-dual-port memory and belongs in a
    // RAMB36E1.
    (* ram_style = "block" *) reg [7:0] fifo_mem [0:FIFO_DEPTH-1];
    reg [PTR_WIDTH-1:0] fifo_wr_ptr;
    reg [PTR_WIDTH-1:0] fifo_rd_ptr;
    reg [PTR_WIDTH:0] fifo_count;
    reg [7:0] fifo_rd_data;
    reg fifo_read_pending;

    reg [1:0] state;
    reg [31:0] read_base;
    reg [31:0] total_remaining;
    reg [31:0] packet_remaining;
    reg [23:0] packet_payload;
    reg [31:0] bytes_sent;
    reg [15:0] packet_seq;
    reg [127:0] payload_word;
    reg [4:0] payload_count;
    reg spi_done_seen;

    reg [127:0] axis_data;
    reg [15:0] axis_keep;
    reg axis_last;
    reg axis_valid;

    wire axis_fire = axis_valid && m_axis_tready;
    wire fifo_read = (state == ST_PAYLOAD) && !axis_valid &&
                     !fifo_read_pending && (fifo_count != 0) &&
                     (packet_remaining != 0);
    wire fifo_consume = (state == ST_PAYLOAD) && !axis_valid &&
                        fifo_read_pending;
    wire fifo_can_push = (fifo_count < FIFO_DEPTH) || fifo_read;
    wire fifo_push = flash_data_valid && busy && fifo_can_push;
    wire [4:0] word_bytes = (packet_remaining >= 32'd16) ?
                            5'd16 : packet_remaining[4:0];

    assign m_axis_tdata = axis_data;
    assign m_axis_tkeep = axis_keep;
    assign m_axis_tlast = axis_last;
    assign m_axis_tvalid = axis_valid;

    function [23:0] next_packet_payload;
        input [31:0] remaining;
        begin
            if (remaining > PACKET_PAYLOAD_BYTES)
                next_packet_payload = PACKET_PAYLOAD_BYTES;
            else
                next_packet_payload = remaining[23:0];
        end
    endfunction

    function [15:0] keep_mask;
        input [4:0] bytes;
        begin
            case (bytes)
            5'd1: keep_mask = 16'h0001;
            5'd2: keep_mask = 16'h0003;
            5'd3: keep_mask = 16'h0007;
            5'd4: keep_mask = 16'h000f;
            5'd5: keep_mask = 16'h001f;
            5'd6: keep_mask = 16'h003f;
            5'd7: keep_mask = 16'h007f;
            5'd8: keep_mask = 16'h00ff;
            5'd9: keep_mask = 16'h01ff;
            5'd10: keep_mask = 16'h03ff;
            5'd11: keep_mask = 16'h07ff;
            5'd12: keep_mask = 16'h0fff;
            5'd13: keep_mask = 16'h1fff;
            5'd14: keep_mask = 16'h3fff;
            5'd15: keep_mask = 16'h7fff;
            default: keep_mask = 16'hffff;
            endcase
        end
    endfunction

    // Separate synchronous read and write processes match the Vivado block-RAM
    // inference template. fifo_read_pending accounts for the one-cycle BRAM
    // read latency.
    always @(posedge clk) begin
        if (fifo_push)
            fifo_mem[fifo_wr_ptr] <= flash_data;
    end

    always @(posedge clk) begin
        if (fifo_read)
            fifo_rd_data <= fifo_mem[fifo_rd_ptr];
    end

    always @(posedge clk) begin
        if (rst || start) begin
            fifo_wr_ptr <= {PTR_WIDTH{1'b0}};
            fifo_rd_ptr <= {PTR_WIDTH{1'b0}};
            fifo_count <= {(PTR_WIDTH+1){1'b0}};
            fifo_read_pending <= 1'b0;
        end else begin
            case ({fifo_push, fifo_read})
            2'b10: fifo_count <= fifo_count + 1'b1;
            2'b01: fifo_count <= fifo_count - 1'b1;
            default: fifo_count <= fifo_count;
            endcase
            if (fifo_push) begin
                fifo_wr_ptr <= fifo_wr_ptr + 1'b1;
            end
            if (fifo_read)
                fifo_rd_ptr <= fifo_rd_ptr + 1'b1;
            if (fifo_read)
                fifo_read_pending <= 1'b1;
            else if (fifo_consume)
                fifo_read_pending <= 1'b0;
        end
    end

    always @(posedge clk) begin
        if (rst) begin
            state <= ST_IDLE;
            busy <= 1'b0;
            done <= 1'b0;
            overflow <= 1'b0;
            read_base <= 32'd0;
            total_remaining <= 32'd0;
            packet_remaining <= 32'd0;
            packet_payload <= 24'd0;
            bytes_sent <= 32'd0;
            packet_seq <= 16'd0;
            payload_word <= 128'd0;
            payload_count <= 5'd0;
            spi_done_seen <= 1'b0;
            axis_data <= 128'd0;
            axis_keep <= 16'd0;
            axis_last <= 1'b0;
            axis_valid <= 1'b0;
        end else if (start) begin
            state <= ST_HEADER;
            busy <= 1'b1;
            done <= 1'b0;
            overflow <= 1'b0;
            read_base <= base_addr;
            total_remaining <= read_bytes;
            packet_remaining <= {8'd0, next_packet_payload(read_bytes)};
            packet_payload <= next_packet_payload(read_bytes);
            bytes_sent <= 32'd0;
            packet_seq <= 16'd0;
            payload_word <= 128'd0;
            payload_count <= 5'd0;
            spi_done_seen <= 1'b0;
            axis_valid <= 1'b0;
            axis_last <= 1'b0;
        end else begin
            if (flash_data_valid && busy && !fifo_can_push)
                overflow <= 1'b1;
            if (spi_read_done)
                spi_done_seen <= 1'b1;

            if (overflow && (spi_done_seen || spi_read_done)) begin
                state <= ST_IDLE;
                busy <= 1'b0;
                done <= 1'b1;
                axis_valid <= 1'b0;
            end else begin
                case (state)
                ST_IDLE: begin
                    axis_valid <= 1'b0;
                end

                ST_HEADER: begin
                    if (!axis_valid) begin
                        axis_data <= {
                            {32'd0, read_base + bytes_sent},
                            {16'h5503, packet_seq, 8'hf1,
                             packet_payload + 24'd16}
                        };
                        axis_keep <= 16'hffff;
                        axis_last <= 1'b0;
                        axis_valid <= 1'b1;
                    end else if (axis_fire) begin
                        axis_valid <= 1'b0;
                        payload_word <= 128'd0;
                        payload_count <= 5'd0;
                        state <= ST_PAYLOAD;
                    end
                end

                ST_PAYLOAD: begin
                    if (fifo_consume) begin
                        payload_word[payload_count*8 +: 8] <= fifo_rd_data;
                        if (payload_count + 1'b1 == word_bytes) begin
                            axis_data <= payload_word;
                            axis_data[payload_count*8 +: 8] <= fifo_rd_data;
                            axis_keep <= keep_mask(word_bytes);
                            axis_last <= (packet_remaining <= 32'd16);
                            axis_valid <= 1'b1;
                            payload_word <= 128'd0;
                            payload_count <= 5'd0;
                        end else begin
                            payload_count <= payload_count + 1'b1;
                        end
                    end else if (axis_fire) begin
                        axis_valid <= 1'b0;
                        bytes_sent <= bytes_sent + {27'd0, word_bytes};
                        total_remaining <= total_remaining - {27'd0, word_bytes};
                        if (axis_last) begin
                            packet_seq <= packet_seq + 1'b1;
                            if (total_remaining == {27'd0, word_bytes}) begin
                                state <= ST_IDLE;
                                busy <= 1'b0;
                                done <= 1'b1;
                            end else begin
                                packet_payload <= next_packet_payload(
                                    total_remaining - {27'd0, word_bytes});
                                packet_remaining <= {8'd0, next_packet_payload(
                                    total_remaining - {27'd0, word_bytes})};
                                state <= ST_HEADER;
                            end
                        end else begin
                            packet_remaining <=
                                packet_remaining - {27'd0, word_bytes};
                        end
                    end
                end

                default: state <= ST_IDLE;
                endcase
            end
        end
    end

endmodule

`default_nettype wire
