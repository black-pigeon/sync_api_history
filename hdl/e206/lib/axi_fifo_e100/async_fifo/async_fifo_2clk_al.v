/************************************************************\
**	Copyright (c) 2012-2025 Anlogic Inc.
**	All Right Reserved.
\************************************************************/
/************************************************************\
**	Build time: May 03 2025 15:22:13
**	TD version	:	5.9.151508
************************************************************/
`timescale 1 ns / 1 ps
module async_fifo_2clk_al#(
    parameter       DATA_WIDTH_W  = 64 , 
    parameter       DATA_WIDTH_R  = 64 ,  
    parameter       ADDR_WIDTH_W  = 10 ,  
    parameter       ADDR_WIDTH_R  = 10 
)
(
  input                         rst,
  input                         clkw,
  input                         clkr,
  input                         we,
  input   [DATA_WIDTH_W-1:0]    di,
  input                         re,
  output  [DATA_WIDTH_R-1:0]    dout,
  output                        valid,
  output                        full_flag,
  output                        empty_flag,
  output                        afull,
  output                        aempty,
  output  [ADDR_WIDTH_W-1:0]    wrusedw,
  output  [ADDR_WIDTH_R-1:0]    rdusedw,
  output                        wr_rst_done
);

  async_fifo_base
  #(
      .DATA_WIDTH_W(DATA_WIDTH_W),
      .DATA_WIDTH_R(DATA_WIDTH_R),
      .ADDR_WIDTH_W(ADDR_WIDTH_W),
      .ADDR_WIDTH_R(ADDR_WIDTH_R),
      .AL_FULL_NUM((1<<ADDR_WIDTH_W) - 2),
      .AL_EMPTY_NUM(1),
      .SHOW_AHEAD_EN(1),
      .OUTREG_EN("NOREG")
  )u_async_fifo_base
  (
      .rst(rst),
      .clkw(clkw),
      .clkr(clkr),
      .we(we),
      .di(di),
      .re(re),
      .dout(dout),
      .valid(valid),
      .full_flag(full_flag),
      .empty_flag(empty_flag),
      .afull(afull),
      .aempty(aempty),
      .wrusedw(wrusedw),
      .rdusedw(rdusedw),
      .wr_rst_done(wr_rst_done)
  );
endmodule
