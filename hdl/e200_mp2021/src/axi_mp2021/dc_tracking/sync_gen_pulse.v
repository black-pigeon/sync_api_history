// -----------------------------------------------------------------------------
// Copyrigth 2019 Geo-Chip, Inc. All Rights Reserved.
// Geo-Chip Confidential Proprietary
// -----------------------------------------------------------------------------
// File Name : sync_gen_pulse.v
// Author    : Lvfeilong
// E-mail    : feilongl@geochipinc.com
// Created   : Tue 18 Jun 2019 10:42:35 AM CST
// -----------------------------------------------------------------------------
// Function  : Synchronous async signal data_s and generate pulse signal data_d 
//             at receive clock domain.  
//
// -----------------------------------------------------------------------------

module sync_gen_pulse (
    input   clk,        //destination clock
    input   rstn,       //async low active reset 
    input   data_s,     //source clock domain signal
    output  data_d      //destination clock domain signal
    );

// ------------------------------------------------------
// Parameter Define
// ------------------------------------------------------
parameter XEDGE_TYPE = 1;   //1:rise edge; 0:fall edge

// ------------------------------------------------------
// Reg & Wire Declaration
// ------------------------------------------------------
reg sync1;
reg sync2;
reg sync3;

// ------------------------------------------------------
// Main Code
// ------------------------------------------------------
always @(posedge clk or negedge rstn)
begin
    if (!rstn) begin
        sync1 <= 0;
        sync2 <= 0;
        sync3 <= 0;
    end
    else begin
        sync1 <= data_s;
        sync2 <= sync1;
        sync3 <= sync2;
    end
end

assign data_d = XEDGE_TYPE ? (!sync3 && sync2) : (sync3 && !sync2);

//-================================End=================================-
endmodule
