`timescale 1ns / 1ps
`default_nettype none

module fnic_evt_axis_fifo_256 #(
    parameter ADDR_WIDTH = 9,
    parameter DATA_WIDTH = 256
) (
    input  wire                  clk,
    input  wire                  rst,

    input  wire [DATA_WIDTH-1:0] s_axis_tdata,
    input  wire                  s_axis_tvalid,
    output wire                  s_axis_tready,

    output wire [DATA_WIDTH-1:0] m_axis_tdata,
    output wire                  m_axis_tvalid,
    input  wire                  m_axis_tready,

    output wire [31:0]           occupancy,
    output wire [31:0]           space
);

    localparam integer FIFO_DEPTH = (1 << ADDR_WIDTH);
    localparam integer COUNT_WIDTH = ADDR_WIDTH + 1;

    (* ram_style = "block" *) reg [DATA_WIDTH-1:0] mem [0:FIFO_DEPTH-1];
    reg [ADDR_WIDTH-1:0] wr_ptr = {ADDR_WIDTH{1'b0}};
    reg [ADDR_WIDTH-1:0] rd_ptr = {ADDR_WIDTH{1'b0}};
    reg [COUNT_WIDTH-1:0] ram_count = {COUNT_WIDTH{1'b0}};
    reg [DATA_WIDTH-1:0] out_data = {DATA_WIDTH{1'b0}};
    reg                  out_valid = 1'b0;

    wire [COUNT_WIDTH-1:0] total_count =
        ram_count + {{(COUNT_WIDTH-1){1'b0}}, out_valid};
    wire output_fire = out_valid && m_axis_tready;
    wire output_load = (!out_valid || m_axis_tready) &&
                       (ram_count != {COUNT_WIDTH{1'b0}});
    wire write_fire = s_axis_tvalid && s_axis_tready;

    assign s_axis_tready = (total_count < FIFO_DEPTH[COUNT_WIDTH-1:0]);
    assign m_axis_tvalid = out_valid;
    assign m_axis_tdata = out_data;
    assign occupancy = {{(32-COUNT_WIDTH){1'b0}}, total_count};
    assign space = FIFO_DEPTH[31:0] - {{(32-COUNT_WIDTH){1'b0}}, total_count};

    always @(posedge clk) begin
        if (rst) begin
            wr_ptr <= {ADDR_WIDTH{1'b0}};
            rd_ptr <= {ADDR_WIDTH{1'b0}};
            ram_count <= {COUNT_WIDTH{1'b0}};
            out_valid <= 1'b0;
        end else begin
            if (write_fire) begin
                mem[wr_ptr] <= s_axis_tdata;
                wr_ptr <= wr_ptr + 1'b1;
            end

            if (output_load) begin
                out_data <= mem[rd_ptr];
                rd_ptr <= rd_ptr + 1'b1;
            end

            case ({write_fire, output_load})
            2'b10: ram_count <= ram_count + 1'b1;
            2'b01: ram_count <= ram_count - 1'b1;
            default: ram_count <= ram_count;
            endcase

            case ({output_load, output_fire})
            2'b10: out_valid <= 1'b1;
            2'b01: out_valid <= 1'b0;
            default: out_valid <= out_valid;
            endcase
        end
    end

endmodule

`default_nettype wire
