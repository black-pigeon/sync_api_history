module axis32_to_axis64 (
    input  wire         clk,
    input  wire         rst,
    
    // AXI-Stream 32-bit input
    input  wire [31:0]  s_axis_tdata,
    input  wire [3:0]   s_axis_tkeep,
    input  wire [111:0] s_axis_tuser,
    input  wire         s_axis_tvalid,
    input  wire         s_axis_tlast,
    output wire         s_axis_tready,
    
    // AXI-Stream 64-bit output
    output wire  [63:0] m_axis_tdata,
    output wire  [7:0]  m_axis_tkeep,
    output wire  [111:0]m_axis_tuser,
    output wire         m_axis_tvalid,
    output wire         m_axis_tlast,
    input  wire         m_axis_tready
);


    //====================================================
    //internal signal and registers
    //====================================================
    reg     [31:0]  buffer_tdata;
    reg     [3:0]   buffer_tkeep;
    reg     [111:0] buffer_tuser;
    reg             buffer_flag;

    reg     [63:0]  tdata_shift;
    reg     [7:0]   tkeep_shift;
    reg     [111:0] tuser_shift;
    wire            tdata_tvalid;
    wire            tdata_tlast;
    wire            tdata_tready;
    wire            accept_input;

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            buffer_tdata <= 'd0;
            buffer_tkeep <= 'd0;
            buffer_tuser <= 'd0;
        end else if (accept_input) begin
            buffer_tdata <= s_axis_tdata;
            buffer_tkeep <= s_axis_tkeep;
            buffer_tuser <= s_axis_tuser;
        end
    end

    assign s_axis_tready = tdata_tready;
    assign accept_input = s_axis_tready & s_axis_tvalid;

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            buffer_flag <= 1'b0;
        end else if (accept_input & s_axis_tlast) begin
            buffer_flag <= 1'b0;
        end else if (accept_input) begin
            buffer_flag <=  ~buffer_flag;
        end
    end

    assign tdata_tvalid = accept_input & (buffer_flag | s_axis_tlast);
    assign tdata_tlast = s_axis_tlast;

    always @(*) begin
        if (accept_input & s_axis_tlast) begin
            if (buffer_flag) begin
                tdata_shift = {s_axis_tdata, buffer_tdata};
                tkeep_shift = {s_axis_tkeep, buffer_tkeep};
                tuser_shift = buffer_tuser;
            end else begin
                tdata_shift = {32'd0, s_axis_tdata};
                tkeep_shift = {4'd0, s_axis_tkeep};
                tuser_shift = s_axis_tuser;
            end 
        end else if (accept_input & buffer_flag) begin
            tdata_shift = {s_axis_tdata, buffer_tdata};
            tkeep_shift = {s_axis_tkeep, buffer_tkeep};
            tuser_shift = buffer_tuser;
        end else begin
            tdata_shift = 64'd0;
            tkeep_shift = 8'd0;
            tuser_shift = 112'd0;
        end
    end

    axi_fifo #(.WIDTH(112+64+8+1), .SIZE(10)) buffer_32to64
    (
    .clk(clk), .reset(rst), .clear(1'b0),
    .i_tdata({tuser_shift, tdata_tlast, tkeep_shift, tdata_shift}), .i_tvalid(tdata_tvalid), .i_tready(tdata_tready), .space(),
    .o_tdata({m_axis_tuser, m_axis_tlast, m_axis_tkeep, m_axis_tdata}), .o_tvalid(m_axis_tvalid), .o_tready(m_axis_tready), .occupied()
    );

endmodule
