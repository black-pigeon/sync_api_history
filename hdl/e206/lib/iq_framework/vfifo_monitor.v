`timescale 1ns / 1ps
module vfifo_monitor(
    input   wire            clk                     ,
    input   wire            rst                     ,
    input   wire    [31:0]  buffer_used             ,
    output  wire    [63:0]  fc_tdata                ,
    output  wire            fc_tvalid               ,
    output  wire            fc_tlast                ,
    input   wire            fc_tready               
    );

    //====================================================
    //parameter define  
    //====================================================
    parameter log2_ram_size_addr = 22;
    localparam addr_width = log2_ram_size_addr;		// maximum fifo addr width
	localparam ptr_width = log2_ram_size_addr + 1;	// maximum fifo ptr width
    localparam  BUFF_SIZE_BYTES = 1 << log2_ram_size_addr;
    localparam  TWO_BUFF_SIZE_BYTES = 1 << ptr_width;
    localparam  BUFF_THRESHOLD_UPPER = 4*1024*1024 - 512*1024;
    localparam  BUFF_THRESHOLD_LOWER = 2*1024*1024;



    //====================================================
    //internal signals and registers
    //====================================================

    reg     [31:0]  buffer_used_dd0;
    reg     [31:0]  buffer_used_dd1;

    reg             above_fifo_threshold    ;
    reg             below_fifo_threshold   ;


    

    always @(posedge clk ) begin
        buffer_used_dd0 <= buffer_used;
        buffer_used_dd1 <= buffer_used_dd0;
    end

    // above_fifo_threshold
    // below_fifo_threshold

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            above_fifo_threshold <= 1'b0;
            below_fifo_threshold <= 1'b0;
        end else if ((buffer_used >= BUFF_THRESHOLD_UPPER) && (buffer_used_dd1 < BUFF_THRESHOLD_UPPER)) begin
            above_fifo_threshold <= 1'b1;
            below_fifo_threshold <= 1'b0;
        end else if ((buffer_used <= BUFF_THRESHOLD_LOWER) && (buffer_used_dd1 > BUFF_THRESHOLD_LOWER))begin
            above_fifo_threshold <= 1'b0;
            below_fifo_threshold <= 1'b1;
        end
    end



    tx_fc_gen u_tx_fc_gen(
        .clk                  ( clk                  ),
        .rst                  ( rst                  ),
        .above_fifo_threshold ( above_fifo_threshold ),
        .below_fifo_threshold ( below_fifo_threshold ),
        .fc_tdata             ( fc_tdata             ),
        .fc_tvalid            ( fc_tvalid            ),
        .fc_tlast             ( fc_tlast             ),
        .fc_tready            ( fc_tready            )
    );



    // wire [255:0] probe0;
    // assign probe0 = {
    //     fc_tdata ,
    //     fc_tvalid ,
    //     fc_tlast ,
    //     fc_tready ,
    //     buffer_used_dd0,
    //     buffer_used_dd1,
    //     above_fifo_threshold ,
    //     below_fifo_threshold ,
    //     buffer_used
    // };
    // ila_1 u_ila_1 (
    //     .clk(clk), // input wire clk


    //     .probe0(probe0) // input wire [127:0] probe0
    // );


endmodule
