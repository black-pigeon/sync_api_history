
`default_nettype none
`timescale 1ns / 1ps
module update_stream_deframer(
    input   wire            clk   ,
    input   wire            rst       ,

    input   wire            flash_clk ,
    input   wire    [63:0]  tx_tdata  ,
    input   wire            tx_tvalid ,
    input   wire            tx_tlast  ,
    output  wire            tx_tready ,
    
    output  wire    [12:0]  rd_flash_buffer_count,
    input   wire            flash_pp_ready  ,
    output  wire    [7:0]   flash_pp_data   ,
    output  wire            fifo_status     

    );

    reg [1:0] 	  td_state;
    localparam TD_HEAD = 0;
    localparam TD_TIME = 1;
    localparam TD_BODY = 2;
    localparam TD_DUMP = 3;
    

    wire    fifo_tready ;
    wire    fifo_tvalid ;
    wire    wr_fifo_en  ;
    wire    fifo_full   ;
    wire    fifo_empty  ;

    always @(posedge clk)begin
        if(rst)begin
            td_state <= TD_HEAD;
        end // if (reset | clear)
        else begin
            case(td_state)
                TD_HEAD : begin
                    if(tx_tvalid)begin
                        if(~tx_tlast) begin
                            if(tx_tdata[63])
                                td_state <= TD_DUMP;
                            else if(tx_tdata[61])
                                td_state <= TD_TIME;
                            else begin
                                td_state <= TD_BODY;
                            end
                        end
                    end
                end
                
                TD_TIME : begin
                    if(tx_tvalid)begin
                        if(~tx_tlast)
                            td_state <= TD_BODY;
                        else
                            td_state <= TD_HEAD;
                    end                   
                end

                TD_BODY : begin
                    if(tx_tvalid & fifo_tready & tx_tlast)
                        td_state <= TD_HEAD;
                end

                TD_DUMP : begin
                    if (tx_tvalid & tx_tlast) begin
                        td_state <= TD_HEAD;
                    end
                end

                default : td_state <= TD_HEAD;
            endcase // case (td_state)
        end
        
   end
     

   assign fifo_tvalid = tx_tvalid & (td_state == TD_BODY);
   assign tx_tready = (td_state == TD_BODY) ? fifo_tready : 1'b1;
   assign fifo_tready = ~fifo_full;
   assign wr_fifo_en = fifo_tvalid & fifo_tready;

    flash_update_fifo u_flash_update_fifo (
        .clk(clk),      // input wire clk
        .srst(rst),    // input wire srst
        .din(tx_tdata),      // input wire [63 : 0] din
        .wr_en(wr_fifo_en),  // input wire wr_en
        .rd_en(flash_pp_ready),  // input wire rd_en
        .dout(flash_pp_data),    // output wire [7 : 0] dout
        .full(fifo_full),    // output wire full
        .empty(fifo_empty),  // output wire empty
        .rd_data_count(rd_flash_buffer_count)  // output wire [12 : 0] rd_data_count
    );

    // flash_update_fifo u_flash_update_fifo (
    //     .rst(rst),                      // input wire rst
    //     .wr_clk(clk),                // input wire wr_clk
    //     .rd_clk(flash_clk),                // input wire rd_clk
    //     .din(tx_tdata),                      // input wire [63 : 0] din
    //     .wr_en(wr_fifo_en),                  // input wire wr_en
    //     .rd_en(flash_pp_ready),                  // input wire rd_en
    //     .dout(flash_pp_data),                    // output wire [7 : 0] dout
    //     .full(fifo_full),                    // output wire full
    //     .empty(fifo_empty),                  // output wire empty
    //     .rd_data_count(rd_flash_buffer_count),  // output wire [11 : 0] rd_data_count
    //     .wr_rst_busy(),      // output wire wr_rst_busy
    //     .rd_rst_busy()      // output wire rd_rst_busy
    // );

endmodule
`default_nettype wire