`default_nettype none
`timescale 1 ns / 1 ps

module rx_packet_counter #(
    parameter BYTES_PER_WORD = 8,
    parameter [31:0] MAX_SAMPLE_BYTES_PER_PACKET = 32'd1456
) (
    input  wire        clk,
    input  wire        rst,
    input  wire        request_start,
    input  wire        repeat_request,
    input  wire        mode_exit,
    input  wire        request_abort,
    input  wire        payload_accept,
    input  wire [31:0] rx_sample_bytes,
    input  wire [31:0] max_sample_bytes_per_packet,
    output wire        packet_last_word,
    output wire        request_last_word,
    output wire [31:0] current_packet_payload_bytes,
    output reg  [31:0] sample_left_in_bytes,
    output reg  [31:0] packet_count_in_bytes
);
    wire [31:0] safe_request_bytes = (rx_sample_bytes < BYTES_PER_WORD) ? BYTES_PER_WORD[31:0] : rx_sample_bytes;
    wire [31:0] configured_max_packet_bytes = (max_sample_bytes_per_packet < BYTES_PER_WORD) ?
                                              BYTES_PER_WORD[31:0] : max_sample_bytes_per_packet;
    wire [31:0] safe_max_packet_bytes = (configured_max_packet_bytes > MAX_SAMPLE_BYTES_PER_PACKET) ?
                                        MAX_SAMPLE_BYTES_PER_PACKET : configured_max_packet_bytes;
    wire [31:0] active_sample_left = request_start ? safe_request_bytes : sample_left_in_bytes;
    wire [31:0] next_packet_payload_bytes = (active_sample_left > safe_max_packet_bytes) ?
                                            safe_max_packet_bytes : active_sample_left;
    wire [31:0] sample_left_after_payload = request_last_word ?
                                            (repeat_request ? safe_request_bytes : 32'd0) :
                                            (active_sample_left - BYTES_PER_WORD[31:0]);
    wire [31:0] next_packet_payload_after_payload =
        (sample_left_after_payload > safe_max_packet_bytes) ?
        safe_max_packet_bytes : sample_left_after_payload;
    wire        preload_next_packet_payload = packet_last_word &&
                                             (!request_last_word || repeat_request);
    reg  [31:0] packet_payload_bytes = 32'd0;
    reg         packet_payload_valid = 1'b0;

    assign current_packet_payload_bytes = packet_payload_valid ? packet_payload_bytes :
                                                              next_packet_payload_bytes;
    assign packet_last_word = (packet_count_in_bytes + BYTES_PER_WORD[31:0] >=
                               current_packet_payload_bytes);
    assign request_last_word = (active_sample_left <= BYTES_PER_WORD[31:0]);

    always @(posedge clk) begin
        if (rst || mode_exit) begin
            sample_left_in_bytes <= 32'd0;
            packet_count_in_bytes <= 32'd0;
            packet_payload_bytes <= 32'd0;
            packet_payload_valid <= 1'b0;
        end else if (request_abort) begin
            if (repeat_request) begin
                sample_left_in_bytes <= safe_request_bytes;
            end else begin
                sample_left_in_bytes <= 32'd0;
            end
            packet_count_in_bytes <= 32'd0;
            packet_payload_bytes <= safe_request_bytes > safe_max_packet_bytes ?
                                    safe_max_packet_bytes : safe_request_bytes;
            packet_payload_valid <= 1'b0;
        end else if (request_start) begin
            if (payload_accept) begin
                if (preload_next_packet_payload) begin
                    packet_payload_bytes <= next_packet_payload_after_payload;
                end else if (!packet_payload_valid) begin
                    packet_payload_bytes <= current_packet_payload_bytes;
                end
                packet_payload_valid <= !packet_last_word || preload_next_packet_payload;

                if (request_last_word && repeat_request) begin
                    sample_left_in_bytes <= safe_request_bytes;
                end else if (request_last_word) begin
                    sample_left_in_bytes <= 32'd0;
                end else begin
                    sample_left_in_bytes <= safe_request_bytes - BYTES_PER_WORD[31:0];
                end

                if (packet_last_word) begin
                    packet_count_in_bytes <= 32'd0;
                end else begin
                    packet_count_in_bytes <= BYTES_PER_WORD[31:0];
                end
            end else begin
                sample_left_in_bytes <= safe_request_bytes;
                packet_count_in_bytes <= 32'd0;
                packet_payload_bytes <= next_packet_payload_bytes;
                packet_payload_valid <= 1'b1;
            end
        end else if (payload_accept) begin
            if (preload_next_packet_payload) begin
                packet_payload_bytes <= next_packet_payload_after_payload;
            end else if (!packet_payload_valid) begin
                packet_payload_bytes <= current_packet_payload_bytes;
            end
            packet_payload_valid <= !packet_last_word || preload_next_packet_payload;

            if (request_last_word && repeat_request) begin
                sample_left_in_bytes <= safe_request_bytes;
            end else if (request_last_word) begin
                sample_left_in_bytes <= 32'd0;
            end else begin
                sample_left_in_bytes <= sample_left_in_bytes - BYTES_PER_WORD[31:0];
            end

            if (packet_last_word) begin
                packet_count_in_bytes <= 32'd0;
            end else begin
                packet_count_in_bytes <= packet_count_in_bytes + BYTES_PER_WORD[31:0];
            end
        end
    end
endmodule

`default_nettype wire
