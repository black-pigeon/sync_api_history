`timescale 1ns / 1ps

module tb_axi32_to_axis64;

    // 时钟和复位信号
    reg clk;
    reg rst;

    // 32-bit AXI-Stream 输入信号
    reg [31:0] s_axis_tdata;
    reg s_axis_tvalid;
    wire s_axis_tready;
    reg s_axis_tlast;
    reg [3:0] s_axis_tkeep;

    // 64-bit AXI-Stream 输出信号
    wire [63:0] m_axis_tdata;
    wire m_axis_tvalid;
    wire m_axis_tlast;
    wire [7:0] m_axis_tkeep;
    wire m_axis_tready;


    wire [31:0] axis32_tdata;
    wire axis32_tvalid;
    wire axis32_tlast;
    wire [3:0] axis32_tkeep;
    wire axis32_tready;

    integer i=0;

    axis32_to_axis64 u_axis32_to_axis64(
        .clk           ( clk           ),
        .rst           ( rst           ),
        .s_axis_tdata  ( s_axis_tdata  ),
        .s_axis_tkeep  ( s_axis_tkeep  ),
        .s_axis_tvalid ( s_axis_tvalid ),
        .s_axis_tlast  ( s_axis_tlast  ),
        .s_axis_tready ( s_axis_tready ),
        .m_axis_tdata  ( m_axis_tdata  ),
        .m_axis_tkeep  ( m_axis_tkeep  ),
        .m_axis_tvalid ( m_axis_tvalid ),
        .m_axis_tlast  ( m_axis_tlast  ),
        .m_axis_tready  ( m_axis_tready  )
    );



    axis64_to_axis32 u_axis64_to_axis32(
        .clk           ( clk           ),
        .rst           ( rst           ),
        .s_axis_tdata  ( m_axis_tdata  ),
        .s_axis_tkeep  ( m_axis_tkeep  ),
        .s_axis_tvalid ( m_axis_tvalid ),
        .s_axis_tlast  ( m_axis_tlast  ),
        .s_axis_tready ( m_axis_tready ),
        .m_axis_tdata  ( axis32_tdata  ),
        .m_axis_tkeep  ( axis32_tkeep  ),
        .m_axis_tvalid ( axis32_tvalid ),
        .m_axis_tlast  ( axis32_tlast  ),
        .m_axis_tready  ( 1'b1  )
    );




    // 时钟生成
    initial begin
        clk = 1;
        forever #5 clk = ~clk; // 10ns 周期时钟
    end

    // 测试主程序
    initial begin
        // 初始化信号
        rst = 1;
        s_axis_tdata = 32'b0;
        s_axis_tvalid = 0;
        s_axis_tlast = 0;
        s_axis_tkeep = 4'b0;

        // 复位
        #2000;
        rst = 0;
        repeat(100)@(posedge clk);
        repeat(100)@(posedge clk);

        gen_test_data(100,4'b0011);
        repeat(100)@(posedge clk);
        gen_test_data(777, 4'b1111);

        repeat(100)@(posedge clk);
        gen_test_data(187, 4'b111);

        repeat(100)@(posedge clk);
        gen_test_data(200, 4'b1);

        // 结束测试
        $display("Testbench Finished");
    end

    // 监控输出
    always @(posedge clk) begin
        if (m_axis_tvalid && m_axis_tready) begin
            $display("Time: %0t | Output: tdata = %h, tkeep = %b, tlast = %b",
                     $time, m_axis_tdata, m_axis_tkeep, m_axis_tlast);
        end
    end


    task gen_test_data;
        input [31:0] length;
        input [3:0] tail;
        begin
            for (i=0; i<length-1; i=i+1) begin
                send_32bit_data(i, 4'hf, 1, 0);
            end
            send_32bit_data(i, tail, 1, 1);
            send_32bit_data(32'h0, 4'h0, 0, 0);
        end
    endtask

    // Task: 发送 32-bit 数据
    task send_32bit_data;
        input [31:0] data;
        input [3:0] keep;
        input valid;
        input last;
        
        begin
            @(posedge clk);
            s_axis_tdata = data;
            s_axis_tkeep = keep;
            s_axis_tlast = last;
            s_axis_tvalid = valid;
        end
    endtask

endmodule