`timescale 1ns / 1ps

module fnic_ctrl_parser_256(
    input  wire         clk,
    input  wire         rst,

    input  wire [255:0] s_axis_tdata,
    input  wire [31:0]  s_axis_tkeep,
    input  wire         s_axis_tlast,
    input  wire         s_axis_tvalid,
    output wire         s_axis_tready,

    output wire         cmd_valid,
    input  wire         cmd_ready,
    output reg  [15:0]  cmd_status,
    output reg  [15:0]  cmd_seq,
    output reg  [7:0]   cmd_sid,
    output reg  [63:0]  cmd_timestamp,
    output reg  [15:0]  cmd_id,
    output reg  [7:0]   cmd_flags,
    output reg  [7:0]   cmd_target,
    output reg  [31:0]  cmd_arg0,
    output reg  [31:0]  cmd_arg1,
    output reg  [31:0]  cmd_arg2
    );

    localparam S_RECV = 1'd0;
    localparam S_REQ  = 1'd1;

    localparam MAGIC_TYPE_CTRL = 16'h5501;
    localparam CTRL_BYTES      = 24'd32;

    localparam STATUS_OK         = 16'h0000;
    localparam STATUS_BAD_MAGIC  = 16'h0001;
    localparam STATUS_BAD_LENGTH = 16'h0002;

    reg state;

    wire axis_fire;
    wire [15:0] magic_type;
    wire [23:0] length;
    wire keep_ok;

    assign axis_fire = s_axis_tvalid & s_axis_tready;
    assign s_axis_tready = (state == S_RECV);
    assign cmd_valid = (state == S_REQ);

    assign magic_type = s_axis_tdata[63:48];
    assign length = s_axis_tdata[23:0];
    assign keep_ok = (s_axis_tkeep == 32'hffff_ffff);

    always @(posedge clk) begin
        if (rst) begin
            state <= S_RECV;
            cmd_status <= STATUS_OK;
            cmd_seq <= 16'd0;
            cmd_sid <= 8'd0;
            cmd_timestamp <= 64'd0;
            cmd_id <= 16'd0;
            cmd_flags <= 8'd0;
            cmd_target <= 8'd0;
            cmd_arg0 <= 32'd0;
            cmd_arg1 <= 32'd0;
            cmd_arg2 <= 32'd0;
        end else begin
            case (state)
            S_RECV: begin
                if (axis_fire) begin
                    cmd_seq <= s_axis_tdata[47:32];
                    cmd_sid <= s_axis_tdata[31:24];
                    cmd_timestamp <= s_axis_tdata[127:64];
                    cmd_id <= s_axis_tdata[143:128];
                    cmd_flags <= s_axis_tdata[151:144];
                    cmd_target <= s_axis_tdata[159:152];
                    cmd_arg0 <= s_axis_tdata[191:160];
                    cmd_arg1 <= s_axis_tdata[223:192];
                    cmd_arg2 <= s_axis_tdata[255:224];

                    if (magic_type != MAGIC_TYPE_CTRL)
                        cmd_status <= STATUS_BAD_MAGIC;
                    else if (length != CTRL_BYTES || !keep_ok || !s_axis_tlast)
                        cmd_status <= STATUS_BAD_LENGTH;
                    else
                        cmd_status <= STATUS_OK;

                    state <= S_REQ;
                end
            end

            S_REQ: begin
                if (cmd_ready)
                    state <= S_RECV;
            end

            default: begin
                state <= S_RECV;
            end
            endcase
        end
    end

endmodule
