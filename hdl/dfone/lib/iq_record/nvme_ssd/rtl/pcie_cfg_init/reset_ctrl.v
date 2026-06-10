module reset_ctrl #(
    parameter SIM = 0,
    parameter RESET_HOLD_CYCLES = SIM ? 32'd100 : 32'd12500000,
    parameter LINK_WAIT_CYCLES  = SIM ? 32'd10000 : 32'd62500000
)(
    input  wire clk,
    input  wire ext_rst_n,
    input  wire link_status,
    output reg  reset,
    output reg  perst_n
);

localparam [1:0] ST_RESET     = 2'd0;
localparam [1:0] ST_WAIT_LINK = 2'd1;
localparam [1:0] ST_LINKED    = 2'd2;

reg [1:0]  state = ST_RESET;
reg [31:0] cnt = 32'd0;
reg        link_status_r1 = 1'b0;
reg        link_status_r2 = 1'b0;

always @(posedge clk) begin
    link_status_r1 <= link_status;
    link_status_r2 <= link_status_r1;
end

always @(posedge clk) begin
    if (!ext_rst_n) begin
        state   <= ST_RESET;
        cnt     <= 32'd0;
        reset   <= 1'b0;
        perst_n <= 1'b0;
    end
    else begin
        case (state)
            ST_RESET: begin
                reset   <= 1'b0;
                perst_n <= 1'b0;
                if (cnt >= RESET_HOLD_CYCLES - 1) begin
                    cnt   <= 32'd0;
                    state <= ST_WAIT_LINK;
                end
                else begin
                    cnt <= cnt + 1'b1;
                end
            end

            ST_WAIT_LINK: begin
                reset   <= 1'b1;
                perst_n <= 1'b1;
                if (link_status_r2) begin
                    cnt   <= 32'd0;
                    state <= ST_LINKED;
                end
                else if (cnt >= LINK_WAIT_CYCLES - 1) begin
                    cnt   <= 32'd0;
                    state <= ST_RESET;
                end
                else begin
                    cnt <= cnt + 1'b1;
                end
            end

            ST_LINKED: begin
                reset   <= 1'b1;
                perst_n <= 1'b1;
                cnt     <= 32'd0;
                if (!link_status_r2) begin
                    state <= ST_WAIT_LINK;
                end
            end

            default: begin
                state   <= ST_RESET;
                cnt     <= 32'd0;
                reset   <= 1'b0;
                perst_n <= 1'b0;
            end
        endcase
    end
end

endmodule