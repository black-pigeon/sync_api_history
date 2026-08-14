module dc_tracking(
	input      [ 0: 0] clk                        ,
	input      [ 0: 0] fsm_clk                    ,
	input      [ 0: 0] rst_n                      ,
	input      [11: 0] din_i                      ,
	input      [11: 0] din_q                      ,
        input      [ 0: 0] agc_ena_fsm                ,
	input      [ 0: 0] cfg_dc_tracking_ena        ,     // 
	input      [ 1: 0] cfg_acc_num                ,     //
	input      [ 7: 0] cfg_fast_settle_num        ,     // 
	input      [ 3: 0] cfg_fast_settle_coeff      ,     // 0 ~ 10
	input      [ 3: 0] cfg_slow_settle_coeff      ,     // 0 ~ 10
        input      [ 0: 0] cfg_read_dc_result         ,
	output reg [11: 0] dout_i                     ,     //
	output reg [11: 0] dout_q                     ,     //
        output reg [13: 0] rpt_dc_result_i            ,
        output reg [13: 0] rpt_dc_result_q            , 
	output     [ 0: 0] rpt_dc_tracking_state      ,   

        input      [7:0]   cfg_slow_settle_num,
        input             dc_fast_slow_restart_en,
        input     [15:0]  dc_i_th,
        input     [15:0]  dc_q_th,
        input     [7:0]   vio_cnt_th,
        output reg [7:0]  vio_cnt_rpt

);

// 
reg agc_ena_hb1_d1;
reg agc_ena_hb1_d2;
always@(posedge clk or negedge rst_n) begin
	if(rst_n == 1'b0) begin
		agc_ena_hb1_d1 <= 1'b0;
		agc_ena_hb1_d2 <= 1'b0;
	end 
	else begin
		agc_ena_hb1_d1 <= agc_ena_fsm   ;
		agc_ena_hb1_d2 <= agc_ena_hb1_d1;
	end
end

wire agc_ena;
assign agc_ena = agc_ena_hb1_d2;

reg cfg_dc_tracking_ena_d1;
reg cfg_dc_tracking_ena_d2;
reg cfg_dc_tracking_ena_d3;
reg cfg_read_dc_result_d1;
reg cfg_read_dc_result_d2;
reg cfg_read_dc_result_d3;
always@(posedge clk or negedge rst_n) begin
	if(rst_n==1'b0) begin
		cfg_dc_tracking_ena_d1 <= 1'b0;
		cfg_dc_tracking_ena_d2 <= 1'b0;
		cfg_dc_tracking_ena_d3 <= 1'b0;
	end
	else begin
		cfg_dc_tracking_ena_d1 <= cfg_dc_tracking_ena;
 		cfg_dc_tracking_ena_d2 <= cfg_dc_tracking_ena_d1;
 		cfg_dc_tracking_ena_d3 <= cfg_dc_tracking_ena_d2;
	end
end


always@(posedge fsm_clk or negedge rst_n) begin
	if(rst_n==1'b0) begin
		cfg_read_dc_result_d1 <= 1'b0;
		cfg_read_dc_result_d2 <= 1'b0;
		cfg_read_dc_result_d3 <= 1'b0;
	end
	else begin
		cfg_read_dc_result_d1 <= cfg_read_dc_result;
		cfg_read_dc_result_d2 <= cfg_read_dc_result_d1;
		cfg_read_dc_result_d3 <= cfg_read_dc_result_d2;
	end
end

wire dc_tracking_restart_pls;
wire pls_dc_tracking_start;
//assign pls_dc_tracking_start = ({cfg_dc_tracking_ena_d1,cfg_dc_tracking_ena_d2}==2'b10) || dc_tracking_restart_pls ;
assign pls_dc_tracking_start = ({cfg_dc_tracking_ena_d2,cfg_dc_tracking_ena_d3}==2'b10) || dc_tracking_restart_pls ;

wire pls_read_dc_result;
//assign pls_read_dc_result = {cfg_read_dc_result_d1,cfg_read_dc_result_d2} == 2'b10;
assign pls_read_dc_result = {cfg_read_dc_result_d2,cfg_read_dc_result_d3} == 2'b10;


// ============================ accumulator ============================== //
reg  [11:0] real_acc_num   ;
// A signed 12-bit input accumulated over 4096 samples needs 24 bits:
//   -2048 * 4096 = -8388608, 2047 * 4096 = 8384512.
// The old 22-bit accumulator clipped any DC offset larger than about
// +/-511 LSB, leaving a large residual at the centre of the RX spectrum.
reg  signed [23:0] acc_val_i      ;
reg  signed [23:0] acc_val_q      ;
wire signed [24:0] adder_val_i_tmp;
wire signed [24:0] adder_val_q_tmp;
wire signed [24:0] acc_val_i_ext = {{1{acc_val_i[23]}}, acc_val_i};
wire signed [24:0] acc_val_q_ext = {{1{acc_val_q[23]}}, acc_val_q};
wire signed [24:0] din_i_ext = {{13{din_i[11]}}, din_i};
wire signed [24:0] din_q_ext = {{13{din_q[11]}}, din_q};
reg  [11:0] acc_cnt        ;
reg   [7:0] seg_cnt        ;

always@ ( * ) begin
	case(cfg_acc_num)
		2'd0: real_acc_num  = 12'd255  ;
		2'd1: real_acc_num  = 12'd1023 ;
		2'd2: real_acc_num  = 12'd4095 ;
		//2'd3: real_acc_num  = 15'd16383;
		default: real_acc_num  = 12'd4095;
	endcase
end


always@(posedge clk or negedge rst_n) begin
	if(rst_n==1'b0) begin
		acc_cnt <= 12'b0;
	end
	else if(cfg_dc_tracking_ena_d1 ==1'b0 || pls_dc_tracking_start == 1'b1 || acc_cnt == real_acc_num ) begin
		acc_cnt <= 12'b0;
	end
	else if(agc_ena == 1'b1 ) begin
		acc_cnt <= acc_cnt + 1'd1;
        end
	else begin
		acc_cnt <= acc_cnt;
	end
end

reg dc_tracking_state;
always@(posedge clk or negedge rst_n) begin
	if(rst_n==1'b0) begin
		dc_tracking_state <= 1'b0;
	end
	else if(cfg_dc_tracking_ena_d1 == 1'b0 || pls_dc_tracking_start == 1'b1) begin
		dc_tracking_state <= 1'b0;
	end
	else if (seg_cnt == cfg_fast_settle_num  && acc_cnt == real_acc_num  ) begin
		dc_tracking_state <= 1'b1;
	end
	else begin
		dc_tracking_state <= dc_tracking_state;
	end
end

reg dc_tracking_state_1d;
always@(posedge clk or negedge rst_n) begin
	if(rst_n==1'b0) begin
		dc_tracking_state_1d <= 1'b0;
	end
	else begin
		dc_tracking_state_1d <= dc_tracking_state;
	end
end

assign rpt_dc_tracking_state = dc_tracking_state;

always@(posedge clk or negedge rst_n) begin
	if(rst_n==1'b0) begin
		seg_cnt <= 8'd0;
	end
	else if(cfg_dc_tracking_ena_d1 == 1'b0 || pls_dc_tracking_start == 1'b1) begin
		seg_cnt <= 8'b0;
	end
	else if(seg_cnt == cfg_fast_settle_num  && acc_cnt == real_acc_num  && dc_tracking_state == 1'b0)begin
		seg_cnt <= 8'b0;
	end
	else if(acc_cnt == real_acc_num ) begin
		seg_cnt <= seg_cnt + 8'd1;
	end
	else begin
		seg_cnt <= seg_cnt;
	end
end

// ------------------------ pipeline 1 ---------------------------------------- //

assign adder_val_i_tmp = acc_val_i_ext + din_i_ext;
assign adder_val_q_tmp = acc_val_q_ext + din_q_ext;

always@(posedge clk or negedge rst_n) begin
	if(rst_n==1'b0) begin
		acc_val_i <= 24'd0;
	end
	else if( cfg_dc_tracking_ena_d1==1'b0)begin
		acc_val_i <= 24'd0;
	end
	else begin
		if(pls_dc_tracking_start == 1'b1 || acc_cnt == real_acc_num) begin
			acc_val_i <= {{12{din_i[11]}}, din_i};
		end
		else if(agc_ena == 1'b1) begin
			if (adder_val_i_tmp[24:23]==2'b10) begin
				acc_val_i <= 24'sh800000;
			end
			else if(adder_val_i_tmp[24:23]==2'b01) begin
				acc_val_i <= 24'sh7fffff;
			end
			else begin
				acc_val_i <= adder_val_i_tmp[23:0];
			end
		end
		else begin
			acc_val_i <= acc_val_i;	
		end
	end
end


always@(posedge clk or negedge rst_n) begin
	if(rst_n==1'b0) begin
		acc_val_q <= 24'd0;
	end
	else if( cfg_dc_tracking_ena_d1==1'b0 )begin
		acc_val_q <= 24'd0;
	end
	else begin
		if( pls_dc_tracking_start == 1'b1 || acc_cnt == real_acc_num) begin
			acc_val_q <= {{12{din_q[11]}}, din_q};
		end
		else if(agc_ena == 1'b1) begin
			if(adder_val_q_tmp[24:23]==2'b10) begin
				acc_val_q <= 24'sh800000;
			end
			else if(adder_val_q_tmp[24:23]==2'b01) begin
				acc_val_q <= 24'sh7fffff;
			end
			else begin
				acc_val_q <= adder_val_q_tmp[23:0];
			end
		end
		else begin
			acc_val_q <= acc_val_q;
		end
	end
end

//modified by staffzh
reg signed [11:0] dc_est_q_abs; 
reg signed [11:0] dc_est_i_abs; 
wire dc_fast_slow_restart_en_2d;

sync_gen_level #( .dw(1), .rv(0) ) u2(
.clk(clk),
.rstn(rst_n),
.data_s(dc_fast_slow_restart_en),
.data_d(dc_fast_slow_restart_en_2d)
);


reg [7:0] seg_slow_cnt;
always@(posedge clk or negedge rst_n) begin
	if(rst_n==1'b0) begin
		seg_slow_cnt <= 8'd0;
	end
	else if(cfg_dc_tracking_ena_d1 == 1'b0 || pls_dc_tracking_start == 1'b1) begin
		seg_slow_cnt <= 8'b0;
	end
        else if(dc_tracking_state == 1'b1) begin
            if ( seg_slow_cnt != cfg_slow_settle_num  && acc_cnt == real_acc_num ) begin
		seg_slow_cnt <= seg_slow_cnt + 8'b1;
            end
        end
end

reg signed [11:0] dc_est_i_1d;
//reg signed [11:0] dc_est_i_2d;
reg signed [11:0] dc_est_q_1d;
//reg signed [11:0] dc_est_q_2d;

always@(posedge clk or negedge rst_n) begin
    if(rst_n==1'b0) begin
        dc_est_i_1d <= 12'd0;
        //dc_est_i_2d <= 12'd0;
        dc_est_q_1d <= 12'd0;
        //dc_est_q_2d <= 12'd0;
    end
    else if( cfg_dc_tracking_ena_d1==1'b0 || pls_dc_tracking_start == 1'b1 )begin
        dc_est_i_1d <= 12'd0;
        //dc_est_i_2d <= 12'd0;
        dc_est_q_1d <= 12'd0;
        //dc_est_q_2d <= 12'd0;
    end
    else if ( acc_cnt == real_acc_num ) begin
        case ( cfg_acc_num )
        2'd0: begin
                  dc_est_i_1d <= $signed(acc_val_i) >>> 8;
                  //dc_est_i_2d <= dc_est_i_1d;
                  dc_est_q_1d <= $signed(acc_val_q) >>> 8;
                  //dc_est_q_2d <= dc_est_q_1d;
              end
        2'd1: begin
                  dc_est_i_1d <= $signed(acc_val_i) >>> 10;
                  //dc_est_i_2d <= dc_est_i_1d;
                  dc_est_q_1d <= $signed(acc_val_q) >>> 10;
                  //dc_est_q_2d <= dc_est_q_1d;
              end
        2'd2: begin
                  dc_est_i_1d <= $signed(acc_val_i) >>> 12;
                  //dc_est_i_2d <= dc_est_i_1d;
                  dc_est_q_1d <= $signed(acc_val_q) >>> 12;
                  //dc_est_q_2d <= dc_est_q_1d;
              end
        default:
              begin
                  dc_est_i_1d <= $signed(acc_val_i) >>> 12;
                  //dc_est_i_2d <= dc_est_i_1d;
                  dc_est_q_1d <= $signed(acc_val_q) >>> 12;
                  //dc_est_q_2d <= dc_est_q_1d;
              end
        endcase
    end
end
////

reg [2:0] check_cnt;
always@(posedge clk or negedge rst_n) begin
    if(rst_n==1'b0) begin
        check_cnt <= 3'd0;
    end
    else if ( seg_slow_cnt == cfg_slow_settle_num && acc_cnt == real_acc_num ) begin
        check_cnt <= 3'd1; 
    end
    else if ( check_cnt != 3'd0 ) begin
        check_cnt <= check_cnt + 3'd1;
    end
end

reg [11:0] compare_in_a;
always @(*) begin
    case ( check_cnt )
    3'd3: compare_in_a = dc_est_i_1d;
    default: compare_in_a = dc_est_q_1d;
    endcase
end

reg [11:0] compare_in_b_abs;
always @(*) begin
    case ( check_cnt )
    3'd3:    compare_in_b_abs = dc_est_i_abs + 12'd3;
    default: compare_in_b_abs = dc_est_q_abs + 12'd3;
    endcase
end

reg signed [11:0] compare_in_a_abs; 
always@(*) begin
    if ( compare_in_a[11] == 1'b1 ) begin
        compare_in_a_abs = $signed(compare_in_a) * $signed(-1);
    end
    else begin
        compare_in_a_abs = compare_in_a;
    end
end

reg flag;
always @(*) begin
    if ( compare_in_a_abs >= compare_in_b_abs ) begin
        flag = 1'b1;
    end
    else begin
        flag = 1'b0;
    end
end

reg previous_i_flag;
always@(posedge clk or negedge rst_n) begin
    if(rst_n==1'b0) begin
        previous_i_flag <= 1'b0;
    end
    else if ( dc_fast_slow_restart_en_2d == 1'b0 || pls_dc_tracking_start == 1'b1 ) begin
        previous_i_flag <= 1'b0;
    end
    else if ( check_cnt == 3'd3 ) begin
        previous_i_flag <= flag;
    end
end

reg previous_q_flag;
always@(posedge clk or negedge rst_n) begin
    if(rst_n==1'b0) begin
        previous_q_flag <= 1'b0;
    end
    else if ( dc_fast_slow_restart_en_2d == 1'b0 || pls_dc_tracking_start == 1'b1 ) begin
        previous_q_flag <= 1'b0;
    end
    else if ( check_cnt == 3'd4 ) begin
        previous_q_flag <= flag;
    end
end

reg [7:0] vio_cnt;
always@(posedge clk or negedge rst_n) begin
    if(rst_n==1'b0) begin
        vio_cnt <= 8'd0;
    end
    else if( dc_fast_slow_restart_en_2d == 1'b0 || pls_dc_tracking_start == 1'b1 || ( check_cnt == 3'd5 && previous_i_flag == 1'b0 && previous_q_flag == 1'b0 ))begin
        vio_cnt <= 8'd0;
    end
    else if ( (check_cnt == 3'd3 && previous_i_flag == 1'b1 && flag == 1'b1) || (check_cnt == 3'd4 && previous_q_flag == 1'b1 && flag == 1'b1) ) begin
        vio_cnt <= vio_cnt + 8'd1;
    end
end

////
always@(posedge clk or negedge rst_n) begin
    if(rst_n==1'b0) begin
        vio_cnt_rpt <= 8'd0;
    end
    else if( cfg_dc_tracking_ena_d1==1'b0 )begin
        vio_cnt_rpt <= 8'd0;
    end
    else if ( pls_dc_tracking_start == 1'b1 ) begin
        vio_cnt_rpt <= vio_cnt;
    end
end

reg dc_tracking_restart;
always @(*) begin
    if (vio_cnt > vio_cnt_th) begin
        dc_tracking_restart = 1'b1;
    end
    else begin
        dc_tracking_restart = 1'b0;
    end
end

sync_gen_pulse  rx_flush_done_gen_pulse (
    .clk       (clk                   ),
    .rstn      (rst_n                 ),
    .data_s    (dc_tracking_restart   ),
    .data_d    (dc_tracking_restart_pls)
);


// ------------------------------ alpha filter ---------------------------- //
wire [3:0] settle_coeff_tmp;
//assign settle_coeff_tmp = (dc_tracking_state==1'b0) ? cfg_fast_settle_coeff : cfg_slow_settle_coeff;
assign settle_coeff_tmp = (dc_tracking_state_1d==1'b0) ? cfg_fast_settle_coeff : cfg_slow_settle_coeff;

wire [3:0] settle_coeff;
assign settle_coeff = (settle_coeff_tmp>4'd10) ? 4'd10 : settle_coeff_tmp;

reg [4:0] shift_val;
always@ ( * ) begin
	case(cfg_acc_num)
		2'd0:  shift_val = $signed({1'b0,settle_coeff}) - $signed(5'd2);
		2'd1:  shift_val = $signed({1'b0,settle_coeff}) ;
		2'd2:  shift_val = $signed({1'b0,settle_coeff}) + $signed(5'd2);
		2'd3:  shift_val = $signed({1'b0,settle_coeff}) + $signed(5'd4);
	endcase
end

// 17bit0
reg signed [23:0] acc_val_q_1d;
always@(posedge clk or negedge rst_n) begin
    if(rst_n==1'b0) begin
        acc_val_q_1d <= 24'd0;
    end
    else begin
        acc_val_q_1d <= acc_val_q;
    end
end

reg signed [23:0] acc_val_t;
reg [21:0] filter_acc_t;
reg [21:0] filter_acc_i;
reg [21:0] filter_acc_q;
reg cc;

always@(*) begin
    if ( acc_cnt == real_acc_num ) begin
        acc_val_t    = acc_val_i;
        filter_acc_t = filter_acc_i;
    end
    else begin
        acc_val_t = acc_val_q_1d;
        filter_acc_t = filter_acc_q;
    end
end

reg [21:0] filter_in_t;
always@(*) begin
	case(shift_val)
		-5'd2 : filter_in_t = $signed(acc_val_t) <<< 2;
		-5'd1 : filter_in_t = $signed(acc_val_t) <<< 1;
		 5'd0 : filter_in_t = $signed(acc_val_t);
		 5'd1 : filter_in_t = $signed(acc_val_t) >>> 1;
		 5'd2 : filter_in_t = $signed(acc_val_t) >>> 2;
		 5'd3 : filter_in_t = $signed(acc_val_t) >>> 3;
		 5'd4 : filter_in_t = $signed(acc_val_t) >>> 4;
		 5'd5 : filter_in_t = $signed(acc_val_t) >>> 5;
		 5'd6 : filter_in_t = $signed(acc_val_t) >>> 6;
		 5'd7 : filter_in_t = $signed(acc_val_t) >>> 7;
		 5'd8 : filter_in_t = $signed(acc_val_t) >>> 8;
		 5'd9 : filter_in_t = $signed(acc_val_t) >>> 9;
		 5'd10: filter_in_t = $signed(acc_val_t) >>> 10;
		 5'd11: filter_in_t = $signed(acc_val_t) >>> 11;
		 5'd12: filter_in_t = $signed(acc_val_t) >>> 12;
		 5'd13: filter_in_t = $signed(acc_val_t) >>> 13;
		 5'd14: filter_in_t = $signed(acc_val_t) >>> 14;
		 default: filter_in_t = 0;
	endcase		
end

reg [21:0] filter_acc_t_shift;
always@ ( * ) begin
	case(settle_coeff)
		4'd0 :  filter_acc_t_shift = filter_acc_t;
		4'd1 :  filter_acc_t_shift = {{ 2{filter_acc_t[21]}},filter_acc_t[20: 1]};
		4'd2 :  filter_acc_t_shift = {{ 3{filter_acc_t[21]}},filter_acc_t[20: 2]};
      		4'd3 :  filter_acc_t_shift = {{ 4{filter_acc_t[21]}},filter_acc_t[20: 3]};
      		4'd4 :  filter_acc_t_shift = {{ 5{filter_acc_t[21]}},filter_acc_t[20: 4]};
      		4'd5 :  filter_acc_t_shift = {{ 6{filter_acc_t[21]}},filter_acc_t[20: 5]};
      		4'd6 :  filter_acc_t_shift = {{ 7{filter_acc_t[21]}},filter_acc_t[20: 6]};
      		4'd7 :  filter_acc_t_shift = {{ 8{filter_acc_t[21]}},filter_acc_t[20: 7]};
      		4'd8 :  filter_acc_t_shift = {{ 9{filter_acc_t[21]}},filter_acc_t[20: 8]};
      		4'd9 :  filter_acc_t_shift = {{10{filter_acc_t[21]}},filter_acc_t[20: 9]};
      		4'd10:  filter_acc_t_shift = {{11{filter_acc_t[21]}},filter_acc_t[20:10]};
		default : filter_acc_t_shift = 24'd0;
	endcase
end

wire [21:0] filter_acc_t_t; 
assign filter_acc_t_t = $signed(filter_acc_t) - $signed(filter_acc_t_shift);

always@(posedge clk or negedge rst_n) begin
	if(rst_n==1'b0) begin
		filter_acc_i <= 0;
	end
	else if(cfg_dc_tracking_ena==1'b0 || pls_dc_tracking_start == 1'b1 ) begin
		filter_acc_i <= 0;
	end
	else if(acc_cnt == real_acc_num)  begin
		filter_acc_i <= $signed(filter_acc_t_t) +  $signed(filter_in_t);
	end
end

always@(posedge clk or negedge rst_n) begin
	if(rst_n==1'b0) begin
		filter_acc_q <= 0;
	end
	else if(cfg_dc_tracking_ena==1'b0 || pls_dc_tracking_start == 1'b1 ) begin
		filter_acc_q <= 0;
	end
	else if(cc == 1'b1 )  begin
		filter_acc_q <= $signed(filter_acc_t_t) +  $signed(filter_in_t);
	end
end

// 
always@(posedge clk or negedge rst_n) begin
    if(rst_n==1'b0) begin
        cc <= 1'b0;
    end
    else if (acc_cnt == real_acc_num ) begin
        cc <= 1'b1;
    end       
    else begin
        cc <= 1'b0;
    end
end  

reg signed [21:0] rs_in_t;
always@(*) begin
    if ( cc == 1'd1 ) begin
        rs_in_t = filter_acc_i;
    end
    else begin
        rs_in_t = filter_acc_q;
    end
end

wire [11:0] rs_t;
round_signed #(22,10) u_dc_est_round
(
    .d_in   ( rs_in_t ),
    .d_out  ( rs_t )
);

reg signed [11:0] dc_est_i;
always@(posedge clk or negedge rst_n) begin
    if(rst_n==1'b0) begin
        dc_est_i <= 12'd0;
    end
    else if ( cc == 1'd1 ) begin
        dc_est_i <= rs_t;
    end
end

reg signed [11:0] dc_est_q;
always@(posedge clk or negedge rst_n) begin
    if(rst_n==1'b0) begin
        dc_est_q <= 12'd0;
    end
    else if ( cc == 1'd0 ) begin
        dc_est_q <= rs_t;
    end
end

// 
                        	
always@(posedge fsm_clk or negedge rst_n) begin
	if(rst_n==1'b0)  begin
		rpt_dc_result_i <= 14'd0;		
		rpt_dc_result_q <= 14'd0;
	end
	else if(pls_read_dc_result ==1'b1 || agc_ena_fsm == 1'b0) begin
		rpt_dc_result_i <= $signed(dc_est_i);
		rpt_dc_result_q <= $signed(dc_est_q);
	end
end

wire [12:0] dout_i_t;
wire [12:0] dout_q_t;
assign dout_i_t = $signed(din_i) - $signed(dc_est_i);
assign dout_q_t = $signed(din_q) - $signed(dc_est_q);



always@(posedge clk or negedge rst_n) begin
	if(rst_n==1'b0) begin
		dout_i <= 12'b0;
	end
	else if(cfg_dc_tracking_ena_d1==1'b0 ) begin
		dout_i <= din_i;
	end
	else begin
		if(dout_i_t[12:11] == 2'b01)begin
			dout_i <= 12'h7ff;
		end
		else if(dout_i_t[12:11] == 2'b10)begin
			dout_i <= 12'h801;
		end
		else begin
			dout_i <= dout_i_t[11:0];	
		end
	end
end

always@(posedge clk or negedge rst_n) begin
	if(rst_n==1'b0) begin
		dout_q <= 12'b0;
	end
	else if(cfg_dc_tracking_ena_d1==1'b0 ) begin
		dout_q <= din_q;
	end
	else begin
		if(dout_q_t[12:11] == 2'b01)begin
			dout_q <= 12'h7ff;
		end
		else if(dout_q_t[12:11] == 2'b10)begin
			dout_q <= 12'h801;
		end
		else begin
			dout_q <= dout_q_t[11:0];	
		end
	end
end

always@(*) begin
    if ( dc_est_i[11] ==1'b1 ) begin
        dc_est_i_abs = $signed(dc_est_i) * $signed(-1);
    end
    else begin
        dc_est_i_abs = dc_est_i;
    end
end

always@(*) begin
    if ( dc_est_q[11] ==1'b1 ) begin
        dc_est_q_abs = $signed(dc_est_q) * $signed(-1);
    end
    else begin
        dc_est_q_abs = dc_est_q;
    end
end

endmodule
