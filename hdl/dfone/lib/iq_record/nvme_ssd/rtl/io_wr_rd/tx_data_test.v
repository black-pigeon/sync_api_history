`timescale 1ns / 1ps

module tx_data_test #
(
    parameter [31:0] DATA_SEED = 32'h1
)
(
    input  wire         clk,
    input  wire         rst_n,

    input  wire         test_enable,
    input  wire         stat_clear,

    input  wire         wr_start,
    input  wire         wr_done,
    input  wire         wr_error,

    input  wire         wr_prp_tx_req_valid,
    input  wire [63:0]  wr_prp_tx_req_addr,
    input  wire [9:0]   wr_prp_tx_req_len_dw,
    output reg          s_axis_tvalid,
    input  wire         s_axis_tready,
    output reg  [255:0] s_axis_tdata,
    output reg  [31:0]  s_axis_tkeep,
    output reg          s_axis_tlast,

    output reg          tx_busy,
    output reg          tx_done_pulse,
    output reg          measure_active,
    output reg  [63:0]  measure_cycle_count,
    output reg  [63:0]  tx_active_cycle_count,
    output reg  [31:0]  tx_req_count,
    output reg  [31:0]  tx_done_count,
    output reg  [63:0]  tx_beat_count,
    output reg  [63:0]  tx_byte_count,
    output reg  [31:0]  tx_error_count,
    output reg  [63:0]  last_req_addr,
    output reg  [9:0]   last_req_len_dw
);

localparam [1:0] S_IDLE          = 2'd0;
localparam [1:0] S_SEND          = 2'd1;
localparam [1:0] S_WAIT_REQ_DROP = 2'd2;

reg [1:0]  state;
reg [63:0] req_addr_q;
reg [9:0]  req_len_dw_q;
reg [9:0]  dw_remaining;
reg [255:0] tx_data_counter;

wire        axis_fire;
wire [3:0]  beat_dw;
wire [9:0]  next_dw_remaining_w;
wire [3:0]  next_beat_dw_w;
wire [31:0] beat_bytes;
wire [31:0] beat_keep;
wire        beat_last;

assign axis_fire  = s_axis_tvalid && s_axis_tready;
assign beat_dw    = (dw_remaining >= 10'd8) ? 4'd8 : dw_remaining[3:0];
assign next_dw_remaining_w = dw_remaining - 10'd8;
assign next_beat_dw_w = (next_dw_remaining_w >= 10'd8) ?
                        4'd8 : next_dw_remaining_w[3:0];
assign beat_bytes = {28'd0, beat_dw} << 2;
assign beat_keep  = keep_from_dw(beat_dw);
assign beat_last  = (dw_remaining <= 10'd8);

function [31:0] keep_from_dw;
    input [3:0] dw_count;
    integer i;
    begin
        keep_from_dw = 32'd0;
        for (i = 0; i < 32; i = i + 1) begin
            if (i < ({2'd0, dw_count} << 2)) begin
                keep_from_dw[i] = 1'b1;
            end
        end
    end
endfunction

always @(posedge clk or negedge rst_n) begin
    if (!rst_n) begin
        state                  <= S_IDLE;
        req_addr_q             <= 64'd0;
        req_len_dw_q           <= 10'd0;
        dw_remaining           <= 10'd0;
        tx_data_counter        <= 256'd0;
        s_axis_tvalid          <= 1'b0;
        s_axis_tdata           <= 256'd0;
        s_axis_tkeep           <= 32'd0;
        s_axis_tlast           <= 1'b0;
        tx_busy                <= 1'b0;
        tx_done_pulse          <= 1'b0;
        measure_active         <= 1'b0;
        measure_cycle_count    <= 64'd0;
        tx_active_cycle_count  <= 64'd0;
        tx_req_count           <= 32'd0;
        tx_done_count          <= 32'd0;
        tx_beat_count          <= 64'd0;
        tx_byte_count          <= 64'd0;
        tx_error_count         <= 32'd0;
        last_req_addr          <= 64'd0;
        last_req_len_dw        <= 10'd0;
    end else begin
        tx_done_pulse <= 1'b0;

        if (stat_clear) begin
            measure_cycle_count   <= 64'd0;
            tx_active_cycle_count <= 64'd0;
            tx_req_count          <= 32'd0;
            tx_done_count         <= 32'd0;
            tx_beat_count         <= 64'd0;
            tx_byte_count         <= 64'd0;
            tx_error_count        <= 32'd0;
            tx_data_counter       <= 256'd0;
        end

        if (wr_start) begin
            measure_active      <= 1'b1;
            measure_cycle_count <= 64'd0;
            tx_data_counter     <= 256'd0;
        end else if (measure_active && (wr_done || wr_error)) begin
            measure_active <= 1'b0;
        end else if (measure_active) begin
            measure_cycle_count <= measure_cycle_count + 64'd1;
        end

        if (wr_error) begin
            tx_error_count <= tx_error_count + 32'd1;
        end

        case (state)
            S_IDLE: begin
                s_axis_tvalid <= 1'b0;
                s_axis_tlast  <= 1'b0;
                tx_busy         <= 1'b0;

                if (test_enable && wr_prp_tx_req_valid && (wr_prp_tx_req_len_dw != 10'd0)) begin
                    state           <= S_SEND;
                    req_addr_q      <= wr_prp_tx_req_addr;
                    req_len_dw_q    <= wr_prp_tx_req_len_dw;
                    dw_remaining    <= wr_prp_tx_req_len_dw;
                    last_req_addr   <= wr_prp_tx_req_addr;
                    last_req_len_dw <= wr_prp_tx_req_len_dw;
                    s_axis_tvalid   <= 1'b1;
                    s_axis_tdata    <= tx_data_counter;
                    s_axis_tkeep    <= keep_from_dw((wr_prp_tx_req_len_dw >= 10'd8) ?
                                                    4'd8 : wr_prp_tx_req_len_dw[3:0]);
                    s_axis_tlast    <= (wr_prp_tx_req_len_dw <= 10'd8);
                    tx_busy         <= 1'b1;
                    tx_req_count    <= tx_req_count + 32'd1;
                end
            end

            S_SEND: begin
                tx_busy <= 1'b1;

                if (axis_fire) begin
                    tx_beat_count         <= tx_beat_count + 64'd1;
                    tx_byte_count         <= tx_byte_count + {32'd0, beat_bytes};
                    tx_active_cycle_count <= tx_active_cycle_count + 64'd1;

                    if (dw_remaining <= 10'd8) begin
                        state           <= S_WAIT_REQ_DROP;
                        dw_remaining    <= 10'd0;
                        s_axis_tvalid   <= 1'b0;
                        s_axis_tlast    <= 1'b0;
                        tx_done_pulse   <= 1'b1;
                        tx_done_count   <= tx_done_count + 32'd1;
                    end else begin
                        dw_remaining  <= dw_remaining - 10'd8;
                        s_axis_tdata  <= tx_data_counter + 256'd1;
                        s_axis_tkeep  <= keep_from_dw(next_beat_dw_w);
                        s_axis_tlast  <= (next_dw_remaining_w <= 10'd8);
                    end

                    tx_data_counter <= tx_data_counter + 256'd1;
                end
            end

            S_WAIT_REQ_DROP: begin
                s_axis_tvalid <= 1'b0;
                s_axis_tlast  <= 1'b0;
                tx_busy         <= 1'b0;

                if (!wr_prp_tx_req_valid) begin
                    state <= S_IDLE;
                end
            end

            default: begin
                state           <= S_IDLE;
                s_axis_tvalid <= 1'b0;
                s_axis_tlast  <= 1'b0;
                tx_busy         <= 1'b0;
            end
        endcase
    end
end

// `ifdef SYNTHESIS
// wire [69:0] probe0;
// ila_1 ila_tx (
//     .clk   (clk),
//     .probe0(probe0)
// );

// assign probe0 = {
//     test_enable,
//     wr_start,
//     wr_done,
//     wr_error,
//     measure_active,
//     measure_cycle_count
  


// };
// // `endif

endmodule
