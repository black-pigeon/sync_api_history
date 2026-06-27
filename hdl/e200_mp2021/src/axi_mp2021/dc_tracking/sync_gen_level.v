module sync_gen_level #(
    parameter dw=1,
    parameter rv=1'b0
)(
	input   clk,
	input   rstn,
	input [dw-1:0] data_s,
	output[dw-1:0] data_d
	);

// -----------------------------------------------
// Reg & Wire Declaration
// -----------------------------------------------
reg [dw-1:0] sync1;
reg [dw-1:0] sync2;

// -----------------------------------------------
// Main Code
// -----------------------------------------------
always @(posedge clk or negedge rstn)
begin
	if (!rstn) begin
		sync1 <= {(dw){rv}};
		sync2 <= {(dw){rv}};
	end
	else begin
		sync1 <= data_s;
		sync2 <= sync1;
	end
end

assign	data_d = sync2;

//-============================End==========================-

endmodule



