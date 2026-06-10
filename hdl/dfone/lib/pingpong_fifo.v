// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
// Author 	 : WCC 1530604142@qq.com
// File   	 : pingpong_fifo
// Create 	 : 2026-02-02
// Revise 	 : 2026-
// Editor 	 : Vscode, tab size (4)
// Version	 : v1.0  
// Functions : 
// License	  : License: LGPL-3.0-or-later
// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
`default_nettype none
`timescale 1ns / 1ps
module pingpong_fifo(
    input   wire                    clk,
    input   wire                    rst,
    input   wire                    sample_capture_en   ,
    input   wire          [31:0]    capture_sample_len  ,
    input   wire                    adc_valid       ,
    input   wire signed   [15:0]    ch0_adc_i      ,
    input   wire signed   [15:0]    ch0_adc_q      ,
    input   wire signed   [15:0]    ch1_adc_i      ,
    input   wire signed   [15:0]    ch1_adc_q      ,
    input   wire signed   [15:0]    ch2_adc_i      ,
    input   wire signed   [15:0]    ch2_adc_q      ,
    input   wire signed   [15:0]    ch3_adc_i      ,
    input   wire signed   [15:0]    ch3_adc_q      ,
    input   wire signed   [15:0]    ch4_adc_i      ,
    input   wire signed   [15:0]    ch4_adc_q      ,
    input   wire signed   [15:0]    ch5_adc_i      ,
    input   wire signed   [15:0]    ch5_adc_q      ,
    input   wire signed   [15:0]    ch6_adc_i      ,
    input   wire signed   [15:0]    ch6_adc_q      ,
    input   wire signed   [15:0]    ch7_adc_i      ,
    input   wire signed   [15:0]    ch7_adc_q      ,
    
    output  wire            [255:0] adc_tdata       ,
    output  wire            [31:0]  adc_tkeep       ,
    output  wire                    adc_tvalid      ,
    output  wire                    adc_tlast       ,
    input   wire                    adc_tready      
    );

    localparam  IDLE                = 5'b00001;
    localparam  FILL_BUFFER0        = 5'b00010;
    localparam  WAIT_FILL_BUFFER1   = 5'b00100;
    localparam  FILL_BUFFER1        = 5'b01000;
    localparam  WAIT_FILL_BUFFER0   = 5'b10000;

    localparam  OUT_IDLE            = 5'b00001;
    localparam  OUT_WAIT_POP_BUFFER0= 5'b00010;
    localparam  OUT_POP_BUFFER0     = 5'b00100;
    localparam  OUT_WAIT_POP_BUFFER1= 5'b01000;
    localparam  OUT_POP_BUFFER1     = 5'b10000;
    


    localparam  BUF_LEN     = 1024;



    wire            wr_fifo0_en     ;
    wire    [255:0] wr_fifo0_data   ;
    wire            rd_fifo0_en     ;
    wire    [255:0] rd_fifo0_data   ;
    wire            fifo0_empty     ;
    wire            fifo0_full      ;
    wire    [10:0]  fifo0_data_cnt  ;

    wire            wr_fifo1_en     ;
    wire    [255:0] wr_fifo1_data   ;
    wire            rd_fifo1_en     ;
    wire    [255:0] rd_fifo1_data   ;
    wire            fifo1_empty     ;
    wire            fifo1_full      ;
    wire    [10:0]  fifo1_data_cnt  ;
    wire    [255:0] bus_data        ;
    reg     [1:0]   sample_capture_en_dd;
    reg     [15:0]  cnt_fifo_bufferd_data;
    reg     [15:0]  cnt_fifo_popped_data;

    reg         fifo0_stored_r  ;
    wire        fifo0_stored    ;
    reg         fifo1_stored_r  ;
    wire        fifo1_stored    ;
    reg         fifo0_popped_r  ;
    wire        fifo0_popped    ;
    reg         fifo1_popped_r  ;
    wire        fifo1_popped    ;
    wire        stored_data_valid   ;
    wire        popped_data_valid   ;
    wire        sample_capture_start;
    reg  [31:0] capture_sample_len_ff0;
    reg  [31:0] capture_sample_len_ff1;
    reg  [31:0] capture_sample_len_active;
    reg [31:0]  cnt_stored_data ;
    reg [31:0]  cnt_popped_data ;

    reg [4:0]   state           ;
    reg [4:0]   out_state       ;


    assign sample_capture_start = (sample_capture_en_dd == 2'b01);

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            sample_capture_en_dd <= 2'b00;
            capture_sample_len_ff0 <= 'd0;
            capture_sample_len_ff1 <= 'd0;
            capture_sample_len_active <= 'd0;
        end else begin
            sample_capture_en_dd <= {sample_capture_en_dd[0], sample_capture_en};
            capture_sample_len_ff0 <= capture_sample_len;
            capture_sample_len_ff1 <= capture_sample_len_ff0;
            if ((state == IDLE) & sample_capture_start & (capture_sample_len_ff1 != 32'd0)) begin
                capture_sample_len_active <= capture_sample_len_ff1;
            end
        end
    end


    always @(posedge clk ) begin
        if (rst==1'b1) begin
            state <= IDLE;
        end else begin
            case (state)
                IDLE : begin
                    if(sample_capture_start & (capture_sample_len_ff1 != 32'd0))begin
                        state <= FILL_BUFFER0;
                    end
                end

                FILL_BUFFER0 : begin
                    if(stored_data_valid & (cnt_stored_data == capture_sample_len_active -1'b1)) begin
                        state <= IDLE;
                    end else if (wr_fifo0_en & (cnt_fifo_bufferd_data == BUF_LEN -1'b1)) begin
                        if (fifo1_popped) begin
                            state <= FILL_BUFFER1;
                        end else begin
                            state <= WAIT_FILL_BUFFER1;
                        end
                    end
                end

                WAIT_FILL_BUFFER1 : begin
                    if (fifo1_popped) begin
                        state <= FILL_BUFFER1;
                    end 
                end

                FILL_BUFFER1 : begin
                    if(stored_data_valid & (cnt_stored_data == capture_sample_len_active -1'b1)) begin
                        state <= IDLE;
                    end else if (wr_fifo1_en & (cnt_fifo_bufferd_data == BUF_LEN -1'b1)) begin
                        if (fifo0_popped) begin
                            state <= FILL_BUFFER0;
                        end else begin
                            state <= WAIT_FILL_BUFFER0;
                        end
                    end
                end

                WAIT_FILL_BUFFER0 : begin
                    if (fifo0_popped) begin
                        state <= FILL_BUFFER0;
                    end 
                end

                default :state <= IDLE;
            endcase
        end
    end

    assign bus_data = {
        ch7_adc_q, ch7_adc_i,
        ch6_adc_q, ch6_adc_i,
        ch5_adc_q, ch5_adc_i,
        ch4_adc_q, ch4_adc_i,
        ch3_adc_q, ch3_adc_i,
        ch2_adc_q, ch2_adc_i,
        ch1_adc_q, ch1_adc_i,
        ch0_adc_q, ch0_adc_i
    };

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            cnt_fifo_bufferd_data <= 'd0;
        end else if (stored_data_valid & cnt_stored_data == (capture_sample_len_active - 1'b1)) begin
            cnt_fifo_bufferd_data <= 'd0;
        end else if (state == FILL_BUFFER0 & (adc_valid) & (cnt_fifo_bufferd_data == BUF_LEN -1'b1)) begin
            cnt_fifo_bufferd_data <= 'd0;
        end else if (state == FILL_BUFFER0 & (adc_valid))begin
            cnt_fifo_bufferd_data <= cnt_fifo_bufferd_data + 1'b1;
        end else if (state == FILL_BUFFER1 & (adc_valid) & (cnt_fifo_bufferd_data == BUF_LEN -1'b1)) begin
            cnt_fifo_bufferd_data <= 'd0;
        end else if (state == FILL_BUFFER1 & (adc_valid))begin
            cnt_fifo_bufferd_data <= cnt_fifo_bufferd_data + 1'b1;
        end
    end

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            fifo0_stored_r <= 1'b0;
        end else if ((state == FILL_BUFFER0) & stored_data_valid & cnt_stored_data == (capture_sample_len_active - 1'b1)) begin
            fifo0_stored_r <= 1'b1;
        end else if ((state == FILL_BUFFER0)& (adc_valid) & (cnt_fifo_bufferd_data == BUF_LEN -'d1)) begin
            fifo0_stored_r <= 1'b1;
        end else if (out_state == OUT_POP_BUFFER0)begin
            fifo0_stored_r <= 1'b0;
        end
    end
    assign fifo0_stored = fifo0_stored_r | 
                            ((state == FILL_BUFFER0) & stored_data_valid & cnt_stored_data == (capture_sample_len_active - 1'b1)) | 
                            ((state == FILL_BUFFER0)& (adc_valid) & (cnt_fifo_bufferd_data == BUF_LEN -'d1));


    always @(posedge clk ) begin
        if (rst==1'b1) begin
            fifo1_stored_r <= 1'b0;
        end else if ((state == FILL_BUFFER1) & stored_data_valid & cnt_stored_data == (capture_sample_len_active - 1'b1)) begin
            fifo1_stored_r <= 1'b1;
        end else if ((state == FILL_BUFFER1) & (adc_valid) & (cnt_fifo_bufferd_data == BUF_LEN - 'd1)) begin
            fifo1_stored_r <= 1'b1;
        end else if (out_state == OUT_POP_BUFFER1)begin
            fifo1_stored_r <= 1'b0;
        end
    end
    assign fifo1_stored = fifo1_stored_r | 
                            ((state == FILL_BUFFER1) & stored_data_valid & cnt_stored_data == (capture_sample_len_active - 1'b1)) | 
                            ((state == FILL_BUFFER1)& (adc_valid) & (cnt_fifo_bufferd_data == BUF_LEN -'d1));

    assign wr_fifo0_en = (state == FILL_BUFFER0) & (adc_valid);
    assign wr_fifo0_data = bus_data;
    assign wr_fifo1_en = (state == FILL_BUFFER1) & (adc_valid);
    assign wr_fifo1_data = bus_data;

    assign stored_data_valid = wr_fifo0_en | wr_fifo1_en;

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            cnt_stored_data <= 'd0;
        end else if (stored_data_valid & cnt_stored_data == capture_sample_len_active - 1'b1) begin
            cnt_stored_data <= 'd0;
        end else if (stored_data_valid)begin
            cnt_stored_data <=  cnt_stored_data + 1'b1;
        end
    end

    fifo_pingpong u_fifo_pingpong0 (
        .clk(clk),                // input wire clk
        .srst(rst),              // input wire srst
        .din(wr_fifo0_data),                // input wire [255 : 0] din
        .wr_en(wr_fifo0_en),            // input wire wr_en
        .rd_en(rd_fifo0_en),            // input wire rd_en
        .dout(rd_fifo0_data),              // output wire [255 : 0] dout
        .full(fifo0_full),              // output wire full
        .empty(fifo0_empty),            // output wire empty
        .data_count(fifo0_data_cnt)  // output wire [10 : 0] data_count
    );

    fifo_pingpong u_fifo_pingpong1 (
        .clk(clk),                // input wire clk
        .srst(rst),              // input wire srst
        .din(wr_fifo1_data),                // input wire [255 : 0] din
        .wr_en(wr_fifo1_en),            // input wire wr_en
        .rd_en(rd_fifo1_en),            // input wire rd_en
        .dout(rd_fifo1_data),              // output wire [255 : 0] dout
        .full(fifo1_full),              // output wire full
        .empty(fifo1_empty),            // output wire empty
        .data_count(fifo1_data_cnt)  // output wire [10 : 0] data_count
    );


    always @(posedge clk ) begin
        if (rst==1'b1) begin
            out_state <= OUT_IDLE;
        end else begin
            case (out_state)
                OUT_IDLE : begin
                    if(sample_capture_start & (capture_sample_len_ff1 != 32'd0))begin
                        if (fifo0_stored) begin
                            out_state <= OUT_POP_BUFFER0;
                        end else begin
                            out_state <= OUT_WAIT_POP_BUFFER0;
                        end
                    end
                end

                OUT_WAIT_POP_BUFFER0: begin
                    if(fifo0_stored)begin
                        out_state <= OUT_POP_BUFFER0;
                    end
                end

                OUT_POP_BUFFER0 : begin
                    if(popped_data_valid & (cnt_popped_data == capture_sample_len_active -1'b1)) begin
                        out_state <= OUT_IDLE;
                    end else if (rd_fifo0_en & (cnt_fifo_popped_data == BUF_LEN -1'b1)) begin
                        if (fifo1_stored) begin
                            out_state <= OUT_POP_BUFFER1;
                        end else begin
                            out_state <= OUT_WAIT_POP_BUFFER1;
                        end
                        
                    end
                end

                OUT_WAIT_POP_BUFFER1: begin
                    if(fifo1_stored)begin
                        out_state <= OUT_POP_BUFFER1;
                    end
                end

                OUT_POP_BUFFER1 : begin
                    if(popped_data_valid & (cnt_popped_data == capture_sample_len_active -1'b1)) begin
                        out_state <= OUT_IDLE;
                    end else if (rd_fifo1_en & (cnt_fifo_popped_data == BUF_LEN -1'b1)) begin
                        if (fifo0_stored) begin
                            out_state <= OUT_POP_BUFFER0;
                        end else begin
                            out_state <= OUT_WAIT_POP_BUFFER0;
                        end
                    end
                end

                default: out_state <= OUT_IDLE;
            endcase
        end
    end

    assign popped_data_valid = rd_fifo0_en | rd_fifo1_en;

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            cnt_fifo_popped_data <= 'd0;
        end else if(popped_data_valid & (cnt_popped_data == capture_sample_len_active -1'b1)) begin
            cnt_fifo_popped_data <= 'd0;
        end else if (rd_fifo1_en & (cnt_fifo_popped_data == BUF_LEN -1'b1)) begin
            cnt_fifo_popped_data <= 'd0;
        end else if (rd_fifo1_en)begin
            cnt_fifo_popped_data <=  cnt_fifo_popped_data + 1'b1;
        end else if (rd_fifo0_en & (cnt_fifo_popped_data == BUF_LEN -1'b1)) begin
            cnt_fifo_popped_data <= 'd0;
        end else if (rd_fifo0_en)begin
            cnt_fifo_popped_data <=  cnt_fifo_popped_data + 1'b1;
        end
    end

    // always @(posedge clk ) begin
    //     if (rst==1'b1) begin
    //         fifo0_popped <= 1'b0;
    //     end else if (rd_fifo0_en & (cnt_fifo_popped_data == BUF_LEN -1'b1)) begin
    //         fifo0_popped <= 1'b1;
    //     end else if (out_state)begin
    //         fifo0_popped <=  data3;
    //     end
    // end

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            fifo0_popped_r <= 1'b1;
        end else if ((out_state == OUT_POP_BUFFER0) & popped_data_valid & cnt_popped_data == (capture_sample_len_active - 1'b1)) begin
            fifo0_popped_r <= 1'b1;
        end else if ((out_state == OUT_POP_BUFFER0)& (rd_fifo0_en) & (cnt_fifo_popped_data == BUF_LEN -'d1)) begin
            fifo0_popped_r <= 1'b1;
        end else if (state == FILL_BUFFER0)begin
            fifo0_popped_r <= 1'b0;
        end
    end
    assign fifo0_popped =   fifo0_popped_r | 
                            ((out_state == OUT_POP_BUFFER0) & popped_data_valid & cnt_popped_data == (capture_sample_len_active - 1'b1)) |
                            ((out_state == OUT_POP_BUFFER0)& (rd_fifo0_en) & (cnt_fifo_popped_data == BUF_LEN -'d1));


    always @(posedge clk ) begin
        if (rst==1'b1) begin
            fifo1_popped_r <= 1'b1;
        end else if ((out_state == OUT_POP_BUFFER1) & popped_data_valid & cnt_popped_data == (capture_sample_len_active - 1'b1)) begin
            fifo1_popped_r <= 1'b1;
        end else if ((out_state == OUT_POP_BUFFER1)& (rd_fifo1_en) & (cnt_fifo_popped_data == BUF_LEN -'d1)) begin
            fifo1_popped_r <= 1'b1;
        end else if (state == FILL_BUFFER1)begin
            fifo1_popped_r <= 1'b0;
        end
    end

    assign fifo1_popped =   fifo1_popped_r | 
                            ((out_state == OUT_POP_BUFFER1) & popped_data_valid & cnt_popped_data == (capture_sample_len_active - 1'b1)) |
                            ((out_state == OUT_POP_BUFFER1)& (rd_fifo1_en) & (cnt_fifo_popped_data == BUF_LEN -'d1));

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            cnt_popped_data <= 'd0;
        end else if (popped_data_valid & (cnt_popped_data == capture_sample_len_active -1'b1)) begin
            cnt_popped_data <= 'd0;
        end else if (popped_data_valid)begin
            cnt_popped_data <= cnt_popped_data + 1'b1;
        end
    end

    assign rd_fifo0_en = (out_state == OUT_POP_BUFFER0) & (~fifo0_empty) & adc_tready;
    assign rd_fifo1_en = (out_state == OUT_POP_BUFFER1) & (~fifo1_empty) & adc_tready;
    assign adc_tvalid = ((out_state == OUT_POP_BUFFER0) & (~fifo0_empty)) | ((out_state == OUT_POP_BUFFER1) & (~fifo1_empty));
    assign adc_tdata =  (out_state == OUT_POP_BUFFER0) ? rd_fifo0_data :
                        (out_state == OUT_POP_BUFFER1) ? rd_fifo1_data : 'd0;
    assign adc_tkeep = adc_tvalid ? 32'hFFFF_FFFF : 32'h0000_0000;
    assign adc_tlast = popped_data_valid & (cnt_popped_data == capture_sample_len_active -1'b1);


    // ila_0 ila_pingpong_fifo (
    //     .clk(clk), // input wire clk


    //     .probe0({
    //         sample_capture_en   ,
    //         capture_sample_len[20:0]  ,
    //         cnt_fifo_bufferd_data,
    //         cnt_fifo_popped_data,
    //         adc_valid       ,
    //         ch0_adc_i      ,
    //         ch1_adc_i      ,
    //         ch2_adc_i      ,
    //         ch3_adc_i      ,
    //         // ch4_adc_i      ,
    //         // ch5_adc_i      ,
    //         // ch6_adc_i      ,
    //         // ch7_adc_i      ,
    //         stored_data_valid,
    //         popped_data_valid,
    //         adc_tvalid      ,
    //         adc_tlast       ,
    //         adc_tready      ,
    //         cnt_stored_data ,
    //         cnt_popped_data ,
    //         state   ,
    //         out_state
    //     }) // input wire [255:0] probe0
    // );
endmodule
`default_nettype wire
