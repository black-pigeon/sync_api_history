// --------------------------------------------------------------------
// Copyright (c) 2019 by MicroPhase Technologies Inc. 
// --------------------------------------------------------------------
//
// Permission:
//
//   MicroPhase grants permission to use and modify this code for use
//   in synthesis for all MicroPhase Development Boards.
//   Other use of this code, including the selling 
//   ,duplication, or modification of any portion is strictly prohibited.
//
// Disclaimer:
//
//   This VHDL/Verilog or C/C++ source code is intended as a design reference
//   which illustrates how these types of functions can be implemented.
//   It is the user's responsibility to verify their design for
//   consistency and functionality through the use of formal
//   verification methods.  MicroPhase provides no warranty regarding the use 
//   or functionality of this code.
//
// --------------------------------------------------------------------
//           
//                     MicroPhase Technologies Inc
//                     Shanghai, China
//
//                     web: http://www.microphase.cn/   
//                     email: support@microphase.cn
//
// --------------------------------------------------------------------
// --------------------------------------------------------------------
//
// Major Functions: 
//
// --------------------------------------------------------------------
// --------------------------------------------------------------------
//
//  Revision History:
//  Date          By            Revision    Change Description
//---------------------------------------------------------------------
//2020-03-25      Chaochen Wei  1.0          Original
//2020-                         1.1          
// --------------------------------------------------------------------
// --------------------------------------------------------------------

module  i2c_cfg(
    input   wire            clk         ,//输入时钟
    input   wire            rst_n       ,//系统复位
    output  wire            power_cfg_done,
    output  wire            scl         ,//i2c时钟
    inout   wire            sda          //i2c数据
);


//==================================================
//parameter define
//==================================================
parameter   IDLE    =   6'b00001;
parameter   WR_CHECK=   6'b00010;
parameter   WRITE   =   6'b00100;
parameter   WAIT    =   6'b01000;
parameter   READ    =   6'b10000;

parameter   SYS_CYCLE   = 25;//系统时钟40M
parameter   WAIT_TIME   =  20000000;//两次传输数据的等待时间
parameter   MAX_WAIT    =   WAIT_TIME/SYS_CYCLE - 1; 

//==================================================
//internal signals
//==================================================

reg             rd_req    	;//i2c读请求
wire            rd_done		;//i2c读响应
wire    [7:0]   rd_data   	;//i2c读出的数据
reg             wr_req   	;//i2c写请求
wire            wr_done		;//i2c写响应
wire    [7:0]   wr_data  	;//i2c写入的数据
wire    [7:0]   dev_addr	;//i2c从设备地址
wire    [7:0]   mem_addr	;//i2c从设备寄存器地址
wire            error       ;//错误信号

reg     [24:0]  cnt_wait    ;
reg             ready       ;//准备好信号


reg     [5:0]   state           ;//state register
reg     [8:0]   wr_index        ;//配置寄存器索引  
reg     [8:0]   rd_index        ;//读取寄存器索引
reg     [23:0]  lut_data        ;//配置寄存器值
reg             cfg_done        ;//配置完成  
reg             start           ;//读写起始信号   
wire            rst             ;

assign rst = ~rst_n;     

assign power_cfg_done = cfg_done;

//--------------------state machine describe--------------------
always @(posedge clk)begin
    if(rst == 1'b1)begin
        state <= IDLE;
    end
    else begin
        case(state)
            IDLE:begin
//                if(hdmi_tx_init)
                    state <= WR_CHECK;
 //               else
//                    state <= IDLE; 
            end

            WR_CHECK:begin  //判断当前是否已经配置完成寄存器，若是则进入WAIT状态等待读寄存器，若不是则进入WRITE状态，写寄存器
                if(cfg_done==1'b0 && ready)
                    state <= WRITE;
                else if(cfg_done==1'b1)
                    state <= WAIT;
            end

            WRITE:begin//一个寄存器写完，回到WR_CHECK状态
                if(wr_done)
                    state <= WR_CHECK;
                else if(cfg_done==1'b1)
                    state <= WR_CHECK;
                else
                    state <= WRITE;
            end
            
            WAIT:begin//等待按键按下，来跳转到读寄存器状态
                if(cfg_done && ready)
                    state <= READ;
                else
                    state <= WAIT;
            end
            
            READ:begin//读寄存器完成，回到IDLE状态
                if(rd_done)
                    state <= IDLE;
                else
                    state <= READ;
            end

            default:begin
                state <= IDLE;
            end
        endcase
    end
end

//--------------------cnt_wait--------------------
always @(posedge clk)begin
    if(rst == 1'b1)begin
        cnt_wait <= 'd0;//复位
    end
    else if(state==WR_CHECK || state==WAIT)begin//等待状态或者写判断是否配置完成状态
        if(cnt_wait==MAX_WAIT)
            cnt_wait <= 'd0;
        else
            cnt_wait <= cnt_wait + 1'b1;
    end  
    else begin
        cnt_wait <= 'd0;
    end
end

//--------------------ready--------------------
always @(posedge clk)begin
    if(rst == 1'b1)begin
        ready <= 1'b0;
    end
    else if(state==WR_CHECK || state==WAIT)begin//读到最后一个寄存器，索引值保持不变
        if(cnt_wait==MAX_WAIT)
            ready <= 1'b1;
        else
            ready <= ready;
    end
    else if(start)begin
        ready <= 1'b0; 
    end
end



localparam REG_NUM = 12;
always @(posedge clk)begin
    if(rst == 1'b1)begin
        lut_data <= 'hC00288;
    end
    else if(cfg_done==1'b0)begin
        case(wr_index)//配置寄存器列表
            'd0:lut_data    <= 24'hC00288;
            'd1:lut_data    <= 24'hC003D2;
            'd2:lut_data    <= 24'hC00488;
            'd3:lut_data    <= 24'hC005D2;
            'd4:lut_data    <= 24'hC00688;
            'd5:lut_data    <= 24'hC007D2;
            'd6:lut_data    <= 24'hC00888;
            'd7:lut_data    <= 24'hC009D2;
            'd8:lut_data    <= 24'hC00AA2;
            'd9:lut_data    <= 24'hC00CD4;
            'd10:lut_data   <= 24'hC00E75;
            'd11:lut_data   <= 24'hC010B1;
            default:begin 
                lut_data  <=  'hFFFFFF ; 
            end
        endcase
    end
    else if(cfg_done==1'b1)begin
        case(rd_index)
            8'd0    :   lut_data    <= 'hC0_00_00;  
            8'd1    :   lut_data    <= 'hC0_01_01;  
            8'd2    :   lut_data    <= 'hC0_02_02;  
            8'd3    :   lut_data    <= 'hC0_03_03;  
            8'd4    :   lut_data    <= 'hC0_04_04;  
            8'd5    :   lut_data    <= 'hC0_05_05;  
            8'd6    :   lut_data    <= 'hC0_06_06;  
            8'd7    :   lut_data    <= 'hC0_07_07;  
            8'd8    :   lut_data    <= 'hC0_08_08;  
            8'd9    :   lut_data    <= 'hC0_09_09;  
            8'd10   :   lut_data    <= 'hC0_0A_0A;  
            8'd11   :   lut_data    <= 'hC0_0B_0B;  
            default:begin
                lut_data  <=  'hFFFFFF ; 
            end
        endcase
    end
end

//按照设备地址，寄存器地址和写入的数据的顺序，赋值
assign {dev_addr,mem_addr,wr_data} = lut_data;

//--------------------wr_index--------------------
always @(posedge clk)begin
    if(rst == 1'b1)begin
        wr_index <= 'd0;//写寄存器索引
    end
    else if(cfg_done)begin//配置寄存器全部完成后保持位0
        wr_index <= 'd0;
    end
    else if(wr_done && cfg_done==1'b0) begin//配置寄存器未完成，并且接收到写响应
        wr_index <= wr_index + 1'b1;
    end
    else begin
        wr_index <= wr_index;
    end
end

//--------------------rd_index--------------------
always @(posedge clk)begin
    if(rst == 1'b1)begin
        rd_index <= 'd0;//读寄存器索引
    end
    else if(dev_addr==8'hff)begin//读到最后一个寄存器，索引值保持不变
        rd_index <= rd_index;
    end
    else if(rd_done && cfg_done==1'b1) begin//接收到读响应，索引值加一
        rd_index <= rd_index + 1'b1;
    end
    else begin
        rd_index <= rd_index;
    end
end

//--------------------wr_req--------------------
always @(posedge clk)begin
    if(rst == 1'b1)begin
        wr_req <= 1'b0;
    end
    else if(cfg_done==1'b1)begin//接收到写响应时，写请求变低
        wr_req <= 1'b0;
    end
    else if(wr_done)begin//接收到写响应时，写请求变低
        wr_req <= 1'b0;
    end
    else if(state==WR_CHECK && cfg_done==1'b0 && ready && dev_addr!=8'hff)begin//配置寄存器还没有全部完成，在WR_CHECK状态下产生写请求
        wr_req <= 1'b1;
    end
    else begin
        wr_req <= wr_req;
    end
end

//--------------------rd_req--------------------
always @(posedge clk)begin
    if(rst == 1'b1)begin
        rd_req <= 1'b0;
    end
    else if(dev_addr==8'hff && state==WAIT)begin//接收到读响应，读请求取消
        rd_req <= 1'b0;
    end
    else if(rd_done)begin//接收到读响应，读请求取消
        rd_req <= 1'b0;
    end
    else if(cfg_done && ready && state==WAIT && dev_addr!=8'hff)begin//在WAIT状态下，接收到有按键按下，产生读请求
        rd_req <= 1'b1;
    end
    else begin
        rd_req <= rd_req;
    end
end

//--------------------cfg_done--------------------
always @(posedge clk)begin
    if(rst == 1'b1)begin
        cfg_done <= 1'b0;//配置寄存器结束标志
    end
    else if(dev_addr ==8'hff)begin
        cfg_done <= 1'b1;
    end
end

//--------------------start--------------------
always @(posedge clk)begin
    if(rst == 1'b1)begin
        start <= 1'b0;//配置寄存器结束标志
    end
    else if(state==WR_CHECK && cfg_done==1'b0 && ready && dev_addr!=8'hff)begin
        start <= 1'b1;
    end
    else if(cfg_done && ready && state==WAIT && dev_addr!=8'hff)begin
        start <= 1'b1;
    end
    else begin
    	start <= 1'b0;
    end
end
    
	i2c_driver inst_i2c_driver (
			.clk      (clk),
			.rst      (rst),
			.wr_req   (wr_req),
			.rd_req   (rd_req),
			.start    (start),
			.dev_addr (dev_addr),
			.mem_addr (mem_addr),
			.wr_data  (wr_data),
			.rd_data  (rd_data),
			.rd_done  (rd_done),
			.wr_done  (wr_done),
			.scl      (scl),
			.sda      (sda)
		);
endmodule
