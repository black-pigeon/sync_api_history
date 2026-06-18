module rxc_offload(
    input   wire            clk             ,
    input   wire            rst             ,
    input   wire [31:0]     rxc_e2x_tdata   ,
    input   wire [3:0]      rxc_e2x_tkeep   ,
    input   wire            rxc_e2x_tlast   ,
    input   wire            rxc_e2x_tvalid  ,
    output  wire            rxc_e2x_tready  ,

    input   wire            uoe_tvalid      ,

    input   wire [63:0]     x2b_tdata   ,
    input   wire [7:0]      x2b_tkeep   ,
    input   wire            x2b_tlast   ,
    input   wire            x2b_tvalid  ,
    output  wire            x2b_tready  ,

    output  wire [31:0]     rxc_x2c_tdata   ,
    output  wire [3:0]      rxc_x2c_tkeep   ,
    output  wire            rxc_x2c_tlast   ,
    output  wire            rxc_x2c_tvalid  ,
    input   wire            rxc_x2c_tready  ,


    output  wire [63:0]     b2c_tdata   ,
    output  wire [7:0]      b2c_tkeep   ,
    output  wire            b2c_tlast   ,
    output  wire            b2c_tvalid  ,
    input   wire            b2c_tready  

);

    //====================================================
    //parameter define
    //====================================================
    localparam  IDLE = 3'd0;
    localparam  X2C  = 3'd1;
    localparam  UOE  = 3'd2;

    reg     [2:0]  state;

    reg     [1:0]   uoe_tvalid_dd;
    reg     [1:0]   x2b_tvalid_dd;



    wire            rxc_x2c_buf_tvalid  ;
    wire            rxc_x2c_buf_tready  ;


    axi_fifo #(
        .WIDTH(32+4+1),.SIZE(10)
    ) rxc_buffer (
        .clk(clk), .reset(rst), .clear(1'b0),
        .i_tdata({rxc_e2x_tlast, rxc_e2x_tkeep, rxc_e2x_tdata}),
        .i_tvalid(rxc_e2x_tvalid), .i_tready(rxc_e2x_tready),
        .o_tdata({rxc_x2c_tlast, rxc_x2c_tkeep, rxc_x2c_tdata}),
        .o_tvalid(rxc_x2c_buf_tvalid), .o_tready(rxc_x2c_buf_tready),
        .space(), .occupied()
    );

    always @(posedge clk ) begin
        uoe_tvalid_dd <= {uoe_tvalid_dd[0], uoe_tvalid};
        x2b_tvalid_dd <= {x2b_tvalid_dd[0], x2b_tvalid};
    end

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            state <= IDLE;
        end else begin
            case (state)
                IDLE : begin
                    if(x2b_tvalid_dd == 2'b01)begin
                        state <= X2C;
                    end else if (uoe_tvalid_dd == 2'b01) begin
                        state <= UOE;
                    end
                end

                X2C : begin
                    if(rxc_x2c_buf_tvalid & rxc_x2c_buf_tready & rxc_x2c_tlast)begin
                        state <= IDLE;
                    end
                end

                UOE : begin
                    if(rxc_x2c_buf_tvalid & rxc_x2c_buf_tready & rxc_x2c_tlast)begin
                        state <= IDLE;
                    end
                end

                default : state <= IDLE;
            endcase
        end
    end

    assign rxc_x2c_tvalid = (state == X2C) & rxc_x2c_buf_tvalid;

    assign rxc_x2c_buf_tready = (state == UOE) ? 1'b1 : 
                                (state == X2C) ? rxc_x2c_tready : 1'b0;



    axi_packet_gate #( .WIDTH(64+8), .SIZE(11), .USE_AS_BUFF(0) ) b2c_gate (
        .clk(clk), .reset(rst), .clear(1'b0),
        .i_tdata({x2b_tkeep, x2b_tdata}), .i_tlast(x2b_tlast), .i_terror(1'b0),
        .i_tvalid(x2b_tvalid), .i_tready(x2b_tready),
        .o_tdata({b2c_tkeep, b2c_tdata}), .o_tlast(b2c_tlast),
        .o_tvalid(b2c_tvalid), .o_tready(b2c_tready)
    );



endmodule