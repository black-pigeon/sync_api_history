`timescale 1ns / 1ps

module lfsr_noise#(
    parameter  N = 1024
)(
    input   wire        clk,
    input   wire        rst,
    input   wire [15:0] idx_start           ,
    input   wire [15:0] idx_end             ,
    input   wire        noise_cfg_update    ,

    output  wire        noise_valid         ,
    output  wire        noise_last          ,
    output  reg  [15:0] noise_real          , 
    output  reg  [15:0] noise_imag          
);


    //====================================================
    // parameter define
    //====================================================
    localparam  IDLE            = 3'b001;
    localparam  NORMAL_WORK     = 3'b010;
    localparam  WAIT_FOR_DONE   = 3'b100;

    reg [31:0] lfsr0;
    reg [31:0] lfsr1;
    wire [31:0] lfsr;
    wire [15:0] uniform1;
    wire [15:0] uniform2;
    reg  [3:0]  state ;

    reg  [16*3-1:0] idx_start_dly         ;
    reg  [16*3-1:0] idx_end_dly           ;
    reg  [2:0]      noise_cfg_update_dly  ;

    reg  [15:0] idx_start_c           ;
    reg  [15:0] idx_end_c             ;
    wire        noise_cfg_update_c    ;

    reg         update_req            ;

    reg [15:0] current_idx;

    always @(posedge clk or posedge rst) begin
        if (rst) lfsr0 <= 32'hACE1;
        else lfsr0 <= {lfsr0[30:0], lfsr0[31] ^ lfsr0[21]};
    end

    always @(posedge clk or posedge rst) begin
        if (rst) lfsr1 <= 32'hACB1;
        else lfsr1 <= {lfsr1[30:0], lfsr1[31] ^ lfsr1[15]};
    end

    assign  lfsr = lfsr0 ^ lfsr1;

    // Box-Muller变换（近似高斯分布）
    assign uniform1 = lfsr[15:0];
    assign uniform2 = lfsr[31:16];

    always @(posedge clk ) begin
        if(rst) begin
            idx_start_dly  <= 'd0;
            idx_end_dly  <= 'd0;
            noise_cfg_update_dly  <= 'd0;
        end else begin
            idx_start_dly <= {idx_start_dly[31:0],idx_start};
            idx_end_dly <= {idx_end_dly[31:0],idx_end};
            noise_cfg_update_dly <= {noise_cfg_update_dly[1:0],noise_cfg_update};
        end
    end


    always @(posedge clk ) begin
        if (rst==1'b1) begin
            idx_start_c <= 'd0;
            idx_end_c <= 'd0;
        end else if (noise_cfg_update_c) begin
            idx_start_c <= idx_start_dly[47:32]; 
            idx_end_c <= idx_end_dly[47:32]; 
        end
    end
    assign noise_cfg_update_c = noise_cfg_update_dly[2] &(~noise_cfg_update_dly[1]); 

    
    always @(posedge clk ) begin
        if (rst==1'b1) begin
            update_req <= 1'b0;
        end else if (noise_cfg_update_c == 1'b1) begin
            update_req <= 1'b1;
        end else if (state == NORMAL_WORK && update_req==1'b1)begin
            update_req <=  1'b0;
        end
    end

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            state <= IDLE;
        end else begin
            case (state)
                IDLE : begin
                    if (update_req) begin
                        state <= NORMAL_WORK;
                    end
                end

                NORMAL_WORK : begin
                    if (noise_cfg_update_c && current_idx == N-1) begin
                        state <= IDLE;
                    end else if(noise_cfg_update_c) begin
                        state <= WAIT_FOR_DONE;
                    end else begin
                        state <= NORMAL_WORK;
                    end
                end

                WAIT_FOR_DONE : begin
                    if (current_idx == N-1) begin
                        state <= IDLE;
                    end
                end
            endcase
        end
    end


    
    always @(posedge clk) begin
        if (rst) begin
            noise_real <= 16'h0000;
            noise_imag <= 16'h0000;
        end else if (current_idx >= idx_start_c && current_idx <= idx_end_c) begin
            noise_real <= uniform1;
            noise_imag <= uniform2;
        end else begin
            noise_real <= 16'h0000;
            noise_imag <= 16'h0000;
        end
    end

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            current_idx <= 'd0;
        end else if (state == NORMAL_WORK || state == WAIT_FOR_DONE) begin
            current_idx <= (current_idx == N-1) ? 0 : current_idx + 1;
        end else begin
            current_idx <=  'd0;
        end
    end

    assign noise_valid = (state == NORMAL_WORK || state == WAIT_FOR_DONE);
    assign noise_last = (state == NORMAL_WORK || state == WAIT_FOR_DONE) && (current_idx == N-1);
endmodule