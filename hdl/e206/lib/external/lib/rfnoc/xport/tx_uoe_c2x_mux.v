module tx_uoe_c2x_mux(
    input   wire            clk             ,
    input   wire            rst             ,

    input   wire [31:0]     txc_c2x_tdata   ,
    input   wire [3:0]      txc_c2x_tkeep   ,
    input   wire            txc_c2x_tlast   ,
    input   wire            txc_c2x_tvalid  ,
    output  wire            txc_c2x_tready  ,

    input   wire [31:0]     c2x_tdata       ,
    input   wire [3:0]      c2x_tkeep       ,
    input   wire            c2x_tlast       ,
    output  wire            c2x_tready      ,
    input   wire            c2x_tvalid      ,

    input   wire [31:0]     uoe_tdata       ,
    input   wire [3:0]      uoe_tkeep       ,
    input   wire            uoe_tlast       ,
    output  wire            uoe_tready      ,
    input   wire            uoe_tvalid      ,

    output  wire [31:0]     txc_x2e_tdata   ,
    output  wire [3:0]      txc_x2e_tkeep   ,
    output  wire            txc_x2e_tlast   ,
    output  wire            txc_x2e_tvalid  ,
    input   wire            txc_x2e_tready  ,

    output  wire [31:0]     x2e_tdata       ,
    output  wire [3:0]      x2e_tkeep       ,
    output  wire            x2e_tlast       ,
    output  wire            x2e_tvalid      ,
    input   wire            x2e_tready      

);

    //====================================================
    //parameter define
    //====================================================
    localparam  IDLE        = 3'd0;
    localparam  GEN_UOE_TXC = 3'd1;
    localparam  POP_C2X_TXC = 3'd2;
    localparam  POP_UOE     = 3'd3;
    localparam  POP_C2X     = 3'd4;

    //====================================================
    //internal signals and registers
    //====================================================
    reg [2:0]   state;
    

    wire [31:0]     txc_c2b_tdata   ;
    wire [3:0]      txc_c2b_tkeep   ;
    wire            txc_c2b_tlast   ;
    wire            txc_c2b_tvalid  ;
    wire            txc_c2b_tready  ;


    wire [31:0]     c2b_tdata       ;
    wire [3:0]      c2b_tkeep       ;
    wire            c2b_tlast       ;
    wire            c2b_tready      ;
    wire            c2b_tvalid      ;

    wire [31:0]     u2b_tdata       ;
    wire [3:0]      u2b_tkeep       ;
    wire            u2b_tlast       ;
    wire            u2b_tready      ;
    wire            u2b_tvalid      ;


    reg [31:0]     txc_u2b_tdata       ;
    wire[3:0]      txc_u2b_tkeep       ;
    wire           txc_u2b_tlast       ;
    wire           txc_u2b_tready      ;
    wire           txc_u2b_tvalid      ;

    reg [3:0]       cnt_txc_u2b;



    axi_fifo #(
        .WIDTH(32+4+1),.SIZE(6)
    ) txc_c2x_buffer (
        .clk(clk), .reset(rst), .clear(1'b0),
        .i_tdata({txc_c2x_tlast, txc_c2x_tkeep, txc_c2x_tdata}),
        .i_tvalid(txc_c2x_tvalid), .i_tready(txc_c2x_tready),
        .o_tdata({txc_c2b_tlast, txc_c2b_tkeep, txc_c2b_tdata}),
        .o_tvalid(txc_c2b_tvalid), .o_tready(txc_c2b_tready),
        .space(), .occupied()
    );

    axi_packet_gate #( .WIDTH(32+4), .SIZE(11), .USE_AS_BUFF(0) ) c2b_gate (
        .clk(clk), .reset(rst), .clear(1'b0),
        .i_tdata({c2x_tkeep, c2x_tdata}), .i_tlast(c2x_tlast), .i_terror(1'b0),
        .i_tvalid(c2x_tvalid), .i_tready(c2x_tready),
        .o_tdata({c2b_tkeep, c2b_tdata}), .o_tlast(c2b_tlast),
        .o_tvalid(c2b_tvalid), .o_tready(c2b_tready)
    );

    axi_packet_gate #( .WIDTH(32+4), .SIZE(11), .USE_AS_BUFF(0) ) u2b_gate (
        .clk(clk), .reset(rst), .clear(1'b0),
        .i_tdata({uoe_tkeep, uoe_tdata}), .i_tlast(uoe_tlast), .i_terror(1'b0),
        .i_tvalid(uoe_tvalid), .i_tready(uoe_tready),
        .o_tdata({u2b_tkeep, u2b_tdata}), .o_tlast(u2b_tlast),
        .o_tvalid(u2b_tvalid), .o_tready(u2b_tready)
    );


    always @(posedge clk ) begin
        if (rst==1'b1) begin
            state <= IDLE;
        end else begin
            case (state)
                IDLE: begin
                    if(c2b_tvalid) begin
                        state <= POP_C2X_TXC;
                    end else if (u2b_tvalid) begin
                        state <= GEN_UOE_TXC;
                    end
                end 

                POP_C2X_TXC : begin
                    if(txc_c2b_tvalid & txc_c2b_tready & txc_c2b_tlast) begin
                        state <= POP_C2X;
                    end
                end

                POP_C2X : begin
                    if(c2b_tlast& c2b_tvalid & c2b_tready)begin
                        state <= IDLE;
                    end
                end

                GEN_UOE_TXC : begin
                    if(txc_u2b_tlast & txc_u2b_tready & txc_u2b_tvalid)begin
                        state <= POP_UOE;
                    end
                end

                POP_UOE : begin
                    if(u2b_tlast & u2b_tvalid & u2b_tready)begin
                        state <= IDLE;
                    end
                end

                default:  state <= IDLE;
            endcase
        end
    end





    assign x2e_tvalid = (state == POP_C2X) ? c2b_tvalid : 
                        (state == POP_UOE) ? u2b_tvalid : 1'b0;

    assign x2e_tdata  = (state == POP_C2X) ? c2b_tdata  : 
                        (state == POP_UOE) ? u2b_tdata  : 'd0;

    assign x2e_tkeep  = (state == POP_C2X) ? c2b_tkeep  : 
                        (state == POP_UOE) ? u2b_tkeep  : 'd0;

    assign x2e_tlast  = (state == POP_C2X) ? c2b_tlast  : 
                        (state == POP_UOE) ? u2b_tlast  : 1'b0;



    assign c2b_tready = (state == POP_C2X) ? x2e_tready : 1'b0;
    assign u2b_tready = (state == POP_UOE) ? x2e_tready : 1'b0;



    // reg [31:0]     txc_u2b_tdata       ;
    // reg [3:0]      txc_u2b_tkeep       ;
    // reg            txc_u2b_tlast       ;
    // wire           txc_u2b_tready      ;
    // reg            txc_u2b_tvalid      ;
    always @(posedge clk ) begin
        if (rst==1'b1) begin
            cnt_txc_u2b <= 'd0;
        end else if (state == GEN_UOE_TXC) begin
            if(txc_u2b_tvalid & txc_u2b_tready & (cnt_txc_u2b == 'd5)) begin
                cnt_txc_u2b <= 'd0;
            end else if (txc_u2b_tvalid & txc_u2b_tready) begin
                cnt_txc_u2b <= cnt_txc_u2b + 1'b1;
            end else begin
                cnt_txc_u2b <= cnt_txc_u2b;
            end
        end else begin
            cnt_txc_u2b <=  'd0;
        end
    end

    assign txc_u2b_tvalid = (state == GEN_UOE_TXC);
    assign txc_u2b_tkeep  = (state == GEN_UOE_TXC) ? 4'hF : 4'h0;
    assign txc_u2b_tlast  = (txc_u2b_tvalid & txc_u2b_tready & (cnt_txc_u2b == 'd5));
    assign txc_u2b_tready = (state == GEN_UOE_TXC) ? txc_x2e_tready : 1'b0;

    always @(*) begin
        if(state == GEN_UOE_TXC) begin
            case (cnt_txc_u2b)
                'd0 : txc_u2b_tdata = 32'ha0000000;
                default: txc_u2b_tdata = 32'h00000000;
            endcase
        end else begin
            txc_u2b_tdata = 32'h00000000;
        end
    end


    assign txc_x2e_tvalid = (state == POP_C2X_TXC) ? txc_c2b_tvalid : 
                            (state == GEN_UOE_TXC) ? txc_u2b_tvalid : 1'b0;

    assign txc_x2e_tdata  = (state == POP_C2X_TXC) ? txc_c2b_tdata :
                            (state == GEN_UOE_TXC) ? txc_u2b_tdata : 'd0;

    assign txc_x2e_tkeep  = (state == POP_C2X_TXC) ? txc_c2b_tkeep :
                            (state == GEN_UOE_TXC) ? txc_u2b_tkeep : 'd0;

    assign txc_x2e_tlast  = (state == POP_C2X_TXC) ? txc_c2b_tlast :
                            (state == GEN_UOE_TXC) ? txc_u2b_tlast :  1'b0;

    assign txc_c2b_tready = (state == POP_C2X_TXC) ? txc_x2e_tready : 1'b0;




endmodule //tx_uoe_c2x_mux
