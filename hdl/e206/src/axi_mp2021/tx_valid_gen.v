`timescale 1ns / 1ps


module tx_valid_gen (
	input 	wire 		clk			,// Clock
	input 	wire 		rst			,// Asynchronous reset active high
	input 	wire 		dds_en 		,
    input   wire        mode_1r1t   ,
	output 	reg 		dac_valid	
);

//====================================================
//internal signals and registers
//====================================================
reg   	[2:0] 	cnt_data 	;

always @(posedge clk ) begin
	if (rst==1'b1) begin
		dac_valid <= 1'b0;
	end
	else if (mode_1r1t == 1'b1 && cnt_data == 'd1) begin
		dac_valid <= 1'b1;
	end
	else if (mode_1r1t == 1'b0 && cnt_data == 'd3) begin
		dac_valid <= 1'b1;
	end
	else begin
	   dac_valid <= 'd0;
	end
end

//----------------cnt_data------------------
always @(posedge clk ) begin
	if (rst==1'b1) begin
		cnt_data <= 'd0;
	end
	// 2r2t mode
	else if (dds_en == 1'b1) begin
		if (mode_1r1t == 1'b0) begin
			if (cnt_data == 'd3 ) begin
				cnt_data <= 'd0;
			end
			else begin
				cnt_data <= cnt_data + 1'b1;
			end
        end else begin
            if (cnt_data == 'd1 ) begin
				cnt_data <= 'd0;
			end
			else begin
				cnt_data <= cnt_data + 1'b1;
			end
        end		
	end
	else begin
		cnt_data <= 'd0;
	end
end



endmodule
