module delay
(
    input  wire clk,       // 125MHz
    input  wire rst_n,
    input  wire a,

    output reg  delay_a
);

    //====================================================
    // 5ms @125MHz
    //
    // T = 1 / 125M = 8ns
    //
    // 5ms / 8ns
    // = 625000
    //====================================================

    localparam integer DELAY_CNT_MAX = 625000 - 1;

    reg        a_d0;
    reg [19:0] delay_cnt;

    //====================================================
    // a rising edge detect
    //====================================================

    always @(posedge clk or negedge rst_n)
    begin
        if(!rst_n)
            a_d0 <= 1'b0;
        else
            a_d0 <= a;
    end

    wire a_pos = a & ~a_d0;

    //====================================================
    // delay logic
    //====================================================

    always @(posedge clk or negedge rst_n)
    begin
        if(!rst_n)
        begin
            delay_cnt <= 20'd0;
            delay_a   <= 1'b0;
        end
        else
        begin

            // detect rising edge
            if(a_pos)
            begin
                delay_cnt <= 20'd1;
                delay_a   <= 1'b0;
            end

            // counting
            else if(delay_cnt != 20'd0)
            begin
                if(delay_cnt >= DELAY_CNT_MAX)
                begin
                    delay_cnt <= 20'd0;
                    delay_a   <= 1'b1;
                end
                else
                begin
                    delay_cnt <= delay_cnt + 1'b1;
                    delay_a   <= 1'b0;
                end
            end

            // idle
            else
            begin
                delay_a <= 1'b0;
            end
        end
    end

endmodule