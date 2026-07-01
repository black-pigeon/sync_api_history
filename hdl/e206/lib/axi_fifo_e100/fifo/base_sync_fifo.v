/************************************************************\
**	Copyright (c) 2012-2025 Anlogic Inc.
**	All Right Reserved.
\************************************************************/
/************************************************************\
**	Build time: May 14 2025 14:00:54
**	TD version	:	5.9.151508
************************************************************/
`timescale 1 ns / 1 ps
module base_sync_fifo#(
  parameter DATA_WIDTH = 32,
  parameter ADDR_WIDTH = 4
)
(
  input                         rst,
  input                         clk,
  input                         we,
  input   [DATA_WIDTH-1:0]      di,
  input                         re,
  output  [DATA_WIDTH-1:0]      dout,
  output                        valid,
  output                        full_flag,
  output                        empty_flag,
  output                        afull,
  output                        aempty,
  output  [ADDR_WIDTH-1:0]      wrusedw,
  output  [ADDR_WIDTH-1:0]      rdusedw,
  output                        wr_rst_done
);

  soft_fifo_al
  #(
      .DATA_WIDTH_W(DATA_WIDTH),
      .DATA_WIDTH_R(DATA_WIDTH),
      .ADDR_WIDTH_W(ADDR_WIDTH),
      .ADDR_WIDTH_R(ADDR_WIDTH),
      .AL_FULL_NUM(1<<ADDR_WIDTH - 2),
      .AL_EMPTY_NUM(0),
      .SHOW_AHEAD_EN(1),
      .OUTREG_EN("NOREG")
  )soft_fifo_al
  (
      .rst(rst),
      .clk(clk),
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
