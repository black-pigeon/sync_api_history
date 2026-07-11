`timescale 1ns / 1ps
`default_nettype none

module fnic_axis_64_to_128 (
    input  wire         clk,
    input  wire         rst,

    input  wire [63:0]  s_axis_tdata,
    input  wire [7:0]   s_axis_tkeep,
    input  wire         s_axis_tlast,
    input  wire         s_axis_tvalid,
    output wire         s_axis_tready,

    output wire [127:0] m_axis_tdata,
    output wire [15:0]  m_axis_tkeep,
    output wire         m_axis_tlast,
    output wire         m_axis_tvalid,
    input  wire         m_axis_tready
);

    reg [63:0]  hold_tdata = 64'd0;
    reg [7:0]   hold_tkeep = 8'd0;
    reg         hold_valid = 1'b0;
    reg [127:0] out_tdata = 128'd0;
    reg [15:0]  out_tkeep = 16'd0;
    reg         out_tlast = 1'b0;
    reg         out_tvalid = 1'b0;

    wire out_ready = !out_tvalid || m_axis_tready;
    wire input_fire = s_axis_tvalid && s_axis_tready;

    assign s_axis_tready = out_ready;
    assign m_axis_tdata = out_tdata;
    assign m_axis_tkeep = out_tkeep;
    assign m_axis_tlast = out_tlast;
    assign m_axis_tvalid = out_tvalid;

    always @(posedge clk) begin
        if (rst) begin
            hold_tdata <= 64'd0;
            hold_tkeep <= 8'd0;
            hold_valid <= 1'b0;
            out_tdata <= 128'd0;
            out_tkeep <= 16'd0;
            out_tlast <= 1'b0;
            out_tvalid <= 1'b0;
        end else begin
            if (out_tvalid && m_axis_tready)
                out_tvalid <= 1'b0;

            if (input_fire) begin
                if (!hold_valid) begin
                    if (s_axis_tlast) begin
                        out_tdata <= {64'd0, s_axis_tdata};
                        out_tkeep <= {8'd0, s_axis_tkeep};
                        out_tlast <= 1'b1;
                        out_tvalid <= 1'b1;
                    end else begin
                        hold_tdata <= s_axis_tdata;
                        hold_tkeep <= s_axis_tkeep;
                        hold_valid <= 1'b1;
                    end
                end else begin
                    out_tdata <= {s_axis_tdata, hold_tdata};
                    out_tkeep <= {s_axis_tkeep, hold_tkeep};
                    out_tlast <= s_axis_tlast;
                    out_tvalid <= 1'b1;
                    hold_valid <= 1'b0;
                end
            end
        end
    end

endmodule

module fnic_axis_128_to_256 (
    input  wire         clk,
    input  wire         rst,

    input  wire [127:0] s_axis_tdata,
    input  wire [15:0]  s_axis_tkeep,
    input  wire         s_axis_tlast,
    input  wire         s_axis_tvalid,
    output wire         s_axis_tready,

    output wire [255:0] m_axis_tdata,
    output wire [31:0]  m_axis_tkeep,
    output wire         m_axis_tlast,
    output wire         m_axis_tvalid,
    input  wire         m_axis_tready
);

    reg [127:0] hold_tdata = 128'd0;
    reg [15:0]  hold_tkeep = 16'd0;
    reg         hold_valid = 1'b0;
    reg [255:0] out_tdata = 256'd0;
    reg [31:0]  out_tkeep = 32'd0;
    reg         out_tlast = 1'b0;
    reg         out_tvalid = 1'b0;

    wire out_ready = !out_tvalid || m_axis_tready;
    wire input_fire = s_axis_tvalid && s_axis_tready;

    assign s_axis_tready = out_ready;
    assign m_axis_tdata = out_tdata;
    assign m_axis_tkeep = out_tkeep;
    assign m_axis_tlast = out_tlast;
    assign m_axis_tvalid = out_tvalid;

    always @(posedge clk) begin
        if (rst) begin
            hold_tdata <= 128'd0;
            hold_tkeep <= 16'd0;
            hold_valid <= 1'b0;
            out_tdata <= 256'd0;
            out_tkeep <= 32'd0;
            out_tlast <= 1'b0;
            out_tvalid <= 1'b0;
        end else begin
            if (out_tvalid && m_axis_tready)
                out_tvalid <= 1'b0;

            if (input_fire) begin
                if (!hold_valid) begin
                    if (s_axis_tlast) begin
                        out_tdata <= {128'd0, s_axis_tdata};
                        out_tkeep <= {16'd0, s_axis_tkeep};
                        out_tlast <= 1'b1;
                        out_tvalid <= 1'b1;
                    end else begin
                        hold_tdata <= s_axis_tdata;
                        hold_tkeep <= s_axis_tkeep;
                        hold_valid <= 1'b1;
                    end
                end else begin
                    out_tdata <= {s_axis_tdata, hold_tdata};
                    out_tkeep <= {s_axis_tkeep, hold_tkeep};
                    out_tlast <= s_axis_tlast;
                    out_tvalid <= 1'b1;
                    hold_valid <= 1'b0;
                end
            end
        end
    end

endmodule

module fnic_axis_128_to_64 (
    input  wire         clk,
    input  wire         rst,

    input  wire [127:0] s_axis_tdata,
    input  wire [15:0]  s_axis_tkeep,
    input  wire         s_axis_tlast,
    input  wire         s_axis_tvalid,
    output wire         s_axis_tready,

    output wire [63:0]  m_axis_tdata,
    output wire [7:0]   m_axis_tkeep,
    output wire         m_axis_tlast,
    output wire         m_axis_tvalid,
    input  wire         m_axis_tready
);

    reg [63:0] out_tdata = 64'd0;
    reg [7:0]  out_tkeep = 8'd0;
    reg        out_tlast = 1'b0;
    reg        out_tvalid = 1'b0;
    reg [63:0] pending_tdata = 64'd0;
    reg [7:0]  pending_tkeep = 8'd0;
    reg        pending_tlast = 1'b0;
    reg        pending_valid = 1'b0;

    wire out_ready = !out_tvalid || m_axis_tready;
    wire upper_valid = (s_axis_tkeep[15:8] != 8'd0);
    wire input_fire = s_axis_tvalid && s_axis_tready;

    assign s_axis_tready = !pending_valid && out_ready;
    assign m_axis_tdata = out_tdata;
    assign m_axis_tkeep = out_tkeep;
    assign m_axis_tlast = out_tlast;
    assign m_axis_tvalid = out_tvalid;

    always @(posedge clk) begin
        if (rst) begin
            out_tdata <= 64'd0;
            out_tkeep <= 8'd0;
            out_tlast <= 1'b0;
            out_tvalid <= 1'b0;
            pending_tdata <= 64'd0;
            pending_tkeep <= 8'd0;
            pending_tlast <= 1'b0;
            pending_valid <= 1'b0;
        end else begin
            if (out_tvalid && m_axis_tready)
                out_tvalid <= 1'b0;

            if (pending_valid && out_ready) begin
                out_tdata <= pending_tdata;
                out_tkeep <= pending_tkeep;
                out_tlast <= pending_tlast;
                out_tvalid <= 1'b1;
                pending_valid <= 1'b0;
            end else if (input_fire) begin
                out_tdata <= s_axis_tdata[63:0];
                out_tkeep <= s_axis_tkeep[7:0];
                out_tlast <= s_axis_tlast && !upper_valid;
                out_tvalid <= 1'b1;
                if (upper_valid) begin
                    pending_tdata <= s_axis_tdata[127:64];
                    pending_tkeep <= s_axis_tkeep[15:8];
                    pending_tlast <= s_axis_tlast;
                    pending_valid <= 1'b1;
                end
            end
        end
    end

endmodule

module fnic_axis_256_to_128 (
    input  wire         clk,
    input  wire         rst,

    input  wire [255:0] s_axis_tdata,
    input  wire [31:0]  s_axis_tkeep,
    input  wire         s_axis_tlast,
    input  wire         s_axis_tvalid,
    output wire         s_axis_tready,

    output wire [127:0] m_axis_tdata,
    output wire [15:0]  m_axis_tkeep,
    output wire         m_axis_tlast,
    output wire         m_axis_tvalid,
    input  wire         m_axis_tready
);

    reg [127:0] out_tdata = 128'd0;
    reg [15:0]  out_tkeep = 16'd0;
    reg         out_tlast = 1'b0;
    reg         out_tvalid = 1'b0;
    reg [127:0] pending_tdata = 128'd0;
    reg [15:0]  pending_tkeep = 16'd0;
    reg         pending_tlast = 1'b0;
    reg         pending_valid = 1'b0;

    wire out_ready = !out_tvalid || m_axis_tready;
    wire upper_valid = (s_axis_tkeep[31:16] != 16'd0);
    wire input_fire = s_axis_tvalid && s_axis_tready;

    assign s_axis_tready = !pending_valid && out_ready;
    assign m_axis_tdata = out_tdata;
    assign m_axis_tkeep = out_tkeep;
    assign m_axis_tlast = out_tlast;
    assign m_axis_tvalid = out_tvalid;

    always @(posedge clk) begin
        if (rst) begin
            out_tdata <= 128'd0;
            out_tkeep <= 16'd0;
            out_tlast <= 1'b0;
            out_tvalid <= 1'b0;
            pending_tdata <= 128'd0;
            pending_tkeep <= 16'd0;
            pending_tlast <= 1'b0;
            pending_valid <= 1'b0;
        end else begin
            if (out_tvalid && m_axis_tready)
                out_tvalid <= 1'b0;

            if (pending_valid && out_ready) begin
                out_tdata <= pending_tdata;
                out_tkeep <= pending_tkeep;
                out_tlast <= pending_tlast;
                out_tvalid <= 1'b1;
                pending_valid <= 1'b0;
            end else if (input_fire) begin
                out_tdata <= s_axis_tdata[127:0];
                out_tkeep <= s_axis_tkeep[15:0];
                out_tlast <= s_axis_tlast && !upper_valid;
                out_tvalid <= 1'b1;
                if (upper_valid) begin
                    pending_tdata <= s_axis_tdata[255:128];
                    pending_tkeep <= s_axis_tkeep[31:16];
                    pending_tlast <= s_axis_tlast;
                    pending_valid <= 1'b1;
                end
            end
        end
    end

endmodule

`default_nettype wire
