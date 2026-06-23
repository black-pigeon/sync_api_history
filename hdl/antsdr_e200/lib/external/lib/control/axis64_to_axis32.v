module axis64_to_axis32  (
    input  wire         clk,
    input  wire         rst,
    
    // AXI-Stream 32-bit input
    input  wire [63:0]  s_axis_tdata,
    input  wire [7:0]   s_axis_tkeep,
    input  wire         s_axis_tvalid,
    input  wire         s_axis_tlast,
    output wire         s_axis_tready,
    
    // AXI-Stream 64-bit output
    output wire  [31:0] m_axis_tdata,
    output wire  [3:0]  m_axis_tkeep,
    output wire         m_axis_tvalid,
    output wire         m_axis_tlast,
    input  wire         m_axis_tready
);


    reg     [31:0]  tdata_shift ;
    reg     [3:0]   tkeep_shift ;
    wire            tdata_tvalid ;
    wire            tdata_tlast  ;
    wire            tdata_treay ;

    reg             fetch_flag  ;
    wire            tail_flag;

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            fetch_flag <= 1'b0;
        end else if (tdata_tvalid & tdata_treay & tdata_tlast) begin
            fetch_flag <= 1'b0;
        end else if (tdata_tvalid & tdata_treay) begin
            fetch_flag <= ~fetch_flag;
        end
    end
    assign s_axis_tready = (fetch_flag & tdata_treay) | tail_flag;

    assign tdata_tvalid = s_axis_tvalid;

    assign tail_flag = s_axis_tvalid & s_axis_tlast & tdata_treay & (s_axis_tkeep[7:4]==4'd0);

    assign tdata_tlast = (s_axis_tlast & fetch_flag) | tail_flag; 

    always @(*) begin
        if (fetch_flag) begin
            tdata_shift = s_axis_tdata[63:32];
            tkeep_shift = s_axis_tkeep[7:4];
        end else begin
            tdata_shift = s_axis_tdata[31:0];
            tkeep_shift = s_axis_tkeep[3:0];
        end
    end


    axi_fifo #(.WIDTH(32+4+1), .SIZE(10)) buffer_64to32
    (
    .clk(clk), .reset(rst), .clear(1'b0),
    .i_tdata({tdata_tlast, tkeep_shift, tdata_shift}), .i_tvalid(tdata_tvalid), .i_tready(tdata_treay), .space(),
    .o_tdata({m_axis_tlast, m_axis_tkeep, m_axis_tdata}), .o_tvalid(m_axis_tvalid), .o_tready(m_axis_tready), .occupied()
    );

   
endmodule
