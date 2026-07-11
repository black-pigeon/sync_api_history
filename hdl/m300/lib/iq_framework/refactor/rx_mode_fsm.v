`default_nettype none
`timescale 1 ns / 1 ps

module rx_mode_fsm (
    input  wire        clk,
    input  wire        rst,
    input  wire [1:0]  rx_mode,
    input  wire        rx_mode_strobe,
    input  wire        mode_exit,
    input  wire        stream_start,
    input  wire        capture_one_block,
    input  wire [63:0] vita_time_cpack,
    input  wire [63:0] rx_sync_timestamp,
    input  wire        rx_sync_timestamp_strobe,
    input  wire        request_done,
    input  wire        request_abort,
    output reg         request_active,
    output reg         request_start,
    output reg  [1:0]  current_mode,
    output wire        mode_idle,
    output wire [2:0]  debug_state
);
    localparam [1:0] STREAM_MODE = 2'd1;
    localparam [1:0] PACKET_MODE = 2'd2;
    localparam [1:0] SYNC_MODE   = 2'd3;

    localparam [2:0] S_IDLE        = 3'd0;
    localparam [2:0] S_WAIT_STREAM = 3'd1;
    localparam [2:0] S_STREAM      = 3'd2;
    localparam [2:0] S_WAIT_PACKET = 3'd3;
    localparam [2:0] S_PACKET      = 3'd4;
    localparam [2:0] S_WAIT_SYNC   = 3'd5;
    localparam [2:0] S_SYNC        = 3'd6;

    reg [2:0] state = S_IDLE;
    reg [63:0] sync_target = 64'd0;
    reg sync_valid = 1'b0;
    reg sync_fire_q = 1'b0;
    reg stream_start_pending = 1'b0;
    reg capture_one_block_pending = 1'b0;
    wire sync_reached = (sync_target == 64'd0) ? 1'b1 :
                        (vita_time_cpack >= (sync_target - 64'd1));
    wire sync_fire = sync_fire_q;
    wire stream_start_ready = stream_start || stream_start_pending;
    wire capture_one_block_ready = capture_one_block || capture_one_block_pending;

    assign mode_idle = (state == S_IDLE);
    assign debug_state = state;

    always @(posedge clk) begin
        if (rst) begin
            state <= S_IDLE;
            sync_target <= 64'd0;
            sync_valid <= 1'b0;
            sync_fire_q <= 1'b0;
            stream_start_pending <= 1'b0;
            capture_one_block_pending <= 1'b0;
            request_active <= 1'b0;
            request_start <= 1'b0;
            current_mode <= 2'd0;
        end else begin
            sync_fire_q <= (state == S_WAIT_SYNC) && sync_valid && sync_reached;

            if (rx_sync_timestamp_strobe) begin
                sync_target <= rx_sync_timestamp;
                sync_valid <= 1'b1;
            end

            if (stream_start && (state != S_STREAM ||
                                 (rx_mode_strobe && rx_mode == STREAM_MODE))) begin
                stream_start_pending <= 1'b1;
            end

            if (capture_one_block && (state != S_PACKET ||
                                      (rx_mode_strobe && rx_mode == PACKET_MODE))) begin
                capture_one_block_pending <= 1'b1;
            end

            if (rx_mode_strobe && rx_mode == STREAM_MODE) begin
                state <= S_WAIT_STREAM;
                sync_valid <= 1'b0;
                sync_fire_q <= 1'b0;
                capture_one_block_pending <= 1'b0;
            end else if (rx_mode_strobe && rx_mode == PACKET_MODE) begin
                state <= S_WAIT_PACKET;
                sync_valid <= 1'b0;
                sync_fire_q <= 1'b0;
                stream_start_pending <= 1'b0;
            end else if (rx_mode_strobe && rx_mode == SYNC_MODE) begin
                state <= S_WAIT_SYNC;
                sync_fire_q <= 1'b0;
                stream_start_pending <= 1'b0;
                capture_one_block_pending <= 1'b0;
            end else if (mode_exit) begin
                state <= S_IDLE;
                sync_valid <= 1'b0;
                sync_fire_q <= 1'b0;
                stream_start_pending <= 1'b0;
                capture_one_block_pending <= 1'b0;
            end else begin
                case (state)
                    S_IDLE: begin
                    end

                    S_WAIT_STREAM: begin
                        if (stream_start_ready) begin
                            state <= S_STREAM;
                            stream_start_pending <= 1'b0;
                        end
                    end

                    S_STREAM: begin
                    end

                    S_WAIT_PACKET: begin
                        if (capture_one_block_ready) begin
                            state <= S_PACKET;
                            capture_one_block_pending <= 1'b0;
                        end
                    end

                    S_PACKET: begin
                        if (request_done || request_abort) begin
                            state <= S_WAIT_PACKET;
                        end
                    end

                    S_WAIT_SYNC: begin
                        if (sync_fire) begin
                            state <= S_SYNC;
                            sync_valid <= 1'b0;
                        end
                    end

                    S_SYNC: begin
                        if (request_done || request_abort) begin
                            state <= S_WAIT_SYNC;
                        end
                    end

                    default: begin
                        state <= S_IDLE;
                    end
                endcase
            end

            request_active <= 1'b0;
            request_start <= 1'b0;
            current_mode <= 2'd0;

            case (state)
                S_WAIT_STREAM: begin
                    current_mode <= STREAM_MODE;
                    request_active <= stream_start_ready;
                    request_start <= stream_start_ready;
                end
                S_STREAM: begin
                    current_mode <= STREAM_MODE;
                    request_active <= 1'b1;
                    request_start <= request_abort;
                end
                S_WAIT_PACKET: begin
                    current_mode <= PACKET_MODE;
                    request_active <= capture_one_block_ready;
                    request_start <= capture_one_block_ready;
                end
                S_PACKET: begin
                    current_mode <= PACKET_MODE;
                    request_active <= 1'b1;
                end
                S_WAIT_SYNC: begin
                    current_mode <= SYNC_MODE;
                    request_active <= sync_fire;
                    request_start <= sync_fire;
                end
                S_SYNC: begin
                    current_mode <= SYNC_MODE;
                    request_active <= 1'b1;
                end
                default: begin
                    current_mode <= 2'd0;
                    request_active <= 1'b0;
                    request_start <= 1'b0;
                end
            endcase
        end
    end
endmodule

`default_nettype wire
