`timescale 1ns / 1ps
`default_nettype none

module resetn_sync_extend #(
    parameter integer MIN_LOW_CYCLES = 16
)(
    input  wire clk,
    input  wire arstn_in,
    output wire srstn_out
);

    function integer clogb2;
        input integer value;
        integer i;
        begin
            clogb2 = 1;
            for (i = value - 1; i > 1; i = i >> 1) begin
                clogb2 = clogb2 + 1;
            end
        end
    endfunction

    localparam integer COUNT_WIDTH = clogb2(MIN_LOW_CYCLES);

    (* ASYNC_REG = "TRUE" *) reg [2:0] rstn_sync = 3'b000;
    reg [COUNT_WIDTH-1:0] hold_count = {COUNT_WIDTH{1'b0}};
    reg srstn_out_r = 1'b0;

    always @(posedge clk or negedge arstn_in) begin
        if (arstn_in == 1'b0) begin
            rstn_sync <= 3'b000;
            hold_count <= {COUNT_WIDTH{1'b0}};
            srstn_out_r <= 1'b0;
        end else begin
            rstn_sync <= {rstn_sync[1:0], 1'b1};

            if (rstn_sync[2] == 1'b0) begin
                hold_count <= {COUNT_WIDTH{1'b0}};
                srstn_out_r <= 1'b0;
            end else if (hold_count != MIN_LOW_CYCLES - 1) begin
                hold_count <= hold_count + 1'b1;
                srstn_out_r <= 1'b0;
            end else begin
                srstn_out_r <= 1'b1;
            end
        end
    end

    assign srstn_out = srstn_out_r;

endmodule

`default_nettype wire
