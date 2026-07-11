`timescale 1ns / 1ps
module noise_fft_shift#(
    parameter FFT_LEN = 8
    )(
    input   wire            clk         ,
    input   wire            rst         ,
    input   wire            in_tvalid   ,
    input   wire    [31:0]  in_tdata  ,
    input   wire            in_tlast    ,

    output   wire            out_tvalid   ,
    output   wire    [31:0]  out_tdata  ,
    output   wire            out_tlast    

    );

    // localparam  HALF_FFT_LEN=(FFT_LEN >> 1) +1'b1;
    localparam  WR_FIFO_LEN = (FFT_LEN >> 1) +1'b1;
    localparam  LEFT_LEN = FFT_LEN - WR_FIFO_LEN;

    wire                wr_fifo_en      ;
    reg                 rd_fifo_en      ;
    reg     [15:0]      cnt_in_idx      ;
    reg     [15:0]      cnt_out_idx     ;
    wire    [31:0]      fifo_dout       ;
    wire                full, empty     ;
    reg                 o_flag          ;

    fft_shift_fifo u_fft_shift_fifo (
        .clk(clk),      // input wire clk
        .srst(rst),    // input wire srst
        .din(in_tdata),      // input wire [63 : 0] din
        .wr_en(wr_fifo_en),  // input wire wr_en
        .rd_en(rd_fifo_en),  // input wire rd_en
        .dout(fifo_dout),    // output wire [63 : 0] dout
        .full(full),    // output wire full
        .empty(empty)  // output wire empty
    );

    assign in_tready = ~full;

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            cnt_in_idx <= 'd0;
        end else if (in_tvalid && cnt_in_idx == FFT_LEN-1'b1) begin
            cnt_in_idx <= 'd0;
        end else if(in_tvalid)begin
            cnt_in_idx <=  cnt_in_idx + 1'b1;
        end
    end

    assign wr_fifo_en = in_tready & in_tvalid & (cnt_in_idx <= WR_FIFO_LEN-1'b1);


    always @(posedge clk ) begin
        if (rst==1'b1) begin
            o_flag <= 'd0;
        end else if (in_tvalid & (cnt_in_idx == WR_FIFO_LEN-1'b1)) begin
            o_flag <= 1'b1;
        end else if(o_flag && (cnt_out_idx == FFT_LEN-1'b1)) begin
            o_flag <= 1'b0;
        end 
    end

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            cnt_out_idx <= 'd0;
        end else if (o_flag && (cnt_out_idx == FFT_LEN-1'b1)) begin
            cnt_out_idx <= 'd0;
        end else if(o_flag) begin
            cnt_out_idx <=  cnt_out_idx + 1'b1;
        end
    end

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            rd_fifo_en <= 1'b0;
        end  else if (o_flag && (cnt_out_idx == FFT_LEN-1'b1)) begin
            rd_fifo_en <= 1'b0;
        end  else if (o_flag && (cnt_out_idx == LEFT_LEN-1'b1)) begin
            rd_fifo_en <= 1'b1;
        end 
    end

    assign out_tdata =(o_flag & rd_fifo_en) ? fifo_dout : (o_flag ?  in_tdata : 'd0);
    assign out_tlast = o_flag && (cnt_out_idx == FFT_LEN-1'b1);
    assign out_tvalid = o_flag;

endmodule
