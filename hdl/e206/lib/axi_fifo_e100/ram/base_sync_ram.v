/************************************************************\
**	Copyright (c) 2012-2025 Anlogic Inc.
**	All Right Reserved.
\************************************************************/
/************************************************************\
**	Build time: May 20 2025 10:39:53
**	TD version	:	5.9.151508
************************************************************/
`timescale 1ns/1ps
module base_sync_ram#(
  	parameter DATA_WIDTH = 20,
    parameter ADDR_WIDTH = 10,
    parameter DATA_DEPTH = 1<<ADDR_WIDTH
)
(
  input  wire                       rst,
  input  wire [DATA_WIDTH-1:0]      dia,
  input  wire [ADDR_WIDTH-1:0]      addra,
  input  wire                       wea,
  input  wire                       clka,
  input  wire                       rea,
  input  wire [ADDR_WIDTH-1:0]      addrb,
  output wire [DATA_WIDTH-1:0]      dob
);
  ram_al
  #(
      .DATA_WIDTH_A(DATA_WIDTH),
      .ADDR_WIDTH_A(ADDR_WIDTH),
      .DATA_DEPTH_A(DATA_DEPTH),
      .DATA_WIDTH_B(DATA_WIDTH),
      .ADDR_WIDTH_B(ADDR_WIDTH),
      .DATA_DEPTH_B(DATA_DEPTH),
      .REGMODE_A("NOREG"),
      .WRITEMODE_A("NORMAL"),
      .RESETMODE_A("ASYNC"),
      .INIT_FILE("NONE"),
      .REGMODE_B("NOREG"),
      .FILL_ALL("NONE"),
      .WRITEMODE_B("NORMAL"),
      .RESETMODE_B("ASYNC")
  )ram_al_Inst
  (
      .dia(dia),
      .addra(addra),
      .wea(wea),
      .clka(clka),
      .dob(dob),
      .addrb(addrb)
  );

  
endmodule
