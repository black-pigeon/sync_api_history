// -----------------------------------------------------------------------------
// Copyright (c) 2019-2022 All rights reserved
// -----------------------------------------------------------------------------
// Author 	 : WCC 1530604142@qq.com
// File   	 : uoe_packet_gen
// Create 	 : 2022-09-05
// Revise 	 : 2022-
// Editor 	 : Vscode, tab size (4)
// Functions : UDP offload engine packet_generate
// 			   
// -----------------------------------------------------------------------------
module uoe_packet_gen_ultrascale (
    input   wire        clk     ,
    input   wire        rst     ,
    input   wire [47:0] my_eth_addr ,
    input   wire [31:0] my_ipv4_addr ,

    input   wire [63:0] x2e_tdata,
    input   wire [111:0]x2e_tuser,
    input   wire        x2e_tlast, 
    input   wire        x2e_tvalid, 
    output  wire        x2e_tready,


    output  wire [63:0] x2e_framed_tdata,
    output  reg  [7:0]  x2e_framed_tkeep,
    output  reg         x2e_framed_tlast, 
    output  wire        x2e_framed_tvalid, 
    input   wire        x2e_framed_tready

    


);

    localparam [15:0] MAX_UDP_PAYLOAD_BYTES = 16'd1472;

    //-----------------------------------------------------------------------
    // Byte-swapping function
    // Ethernet fields we wrote out left-to-right, but AXI-Stream time-orders
    // its data right-to-left.
    //-----------------------------------------------------------------------
    function [63:0] bswap64(
        input  [63:0] din
    );
        begin
        bswap64 = {din[0 +: 8], din[8 +: 8], din[16 +: 8], din[24 +: 8],
                    din[32+: 8], din[40+: 8], din[48 +: 8], din[56 +: 8]};
        end
    endfunction

    function [31:0] bswap32(
        input  [31:0] din
    );
        begin
        bswap32 = {din[0 +: 8], din[8 +: 8], din[16 +: 8], din[24 +: 8]};
        end
    endfunction

    function [15:0] bswap16(
        input  [15:0] din
    );
        begin
        bswap16 = {din[0 +: 8], din[8 +: 8]};
        end
    endfunction

    function [24:0] chdr_get_length(input [63:0] header);
        chdr_get_length = header[24:0];
    endfunction

    localparam [3:0] ST_IDLE           = 4'd0;
    localparam [3:0] ST_ETH_L0         = 4'd1;
    localparam [3:0] ST_ETH_L1         = 4'd2;
    localparam [3:0] ST_ETH_L2_IPV4_L0 = 4'd3;
    localparam [3:0] ST_IPV4_L1        = 4'd4;
    localparam [3:0] ST_IPV4_L2        = 4'd5;
    localparam [3:0] ST_IPV4_UDP_HDR   = 4'd6;
    localparam [3:0] ST_CHDR_PAYLOAD   = 4'd7;
    localparam [3:0] ST_CHDR_PAD       = 4'd8;

    reg [3:0]   frame_state = ST_IDLE;
    reg [15:0]  chdr_len = 16'd0;
    reg [63:0]  frame_tdata;
    reg [63:0]  x2e_dly_tdata;
    wire[63:0]  x2e_cmb_data;
    reg         x2e_dly_tvalid;
    reg         x2e_dly_tlast;
    reg [15:0]  cnt_chdr_bytes;

    wire        last_beat;
    wire [24:0] requested_chdr_len;
    wire [16:0] pad_bytes_left;

    assign requested_chdr_len = chdr_get_length(x2e_tdata);
    assign pad_bytes_left = ({1'b0, chdr_len} + 17'd8 > {1'b0, cnt_chdr_bytes}) ?
                            ({1'b0, chdr_len} + 17'd8 - {1'b0, cnt_chdr_bytes}) : 17'd0;

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            // x2e_dly_tdata <= 'd0;
            x2e_dly_tvalid <= 'd0;
            x2e_dly_tlast <= 'd0;
        end  else begin
            // x2e_dly_tdata <= x2e_tdata;
            x2e_dly_tvalid <= x2e_tvalid;
            x2e_dly_tlast <= x2e_tlast;
        end
    end

    wire [63:0] x2e_tdata_swap ;

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            x2e_dly_tdata <= 'd0;
        end else if (x2e_tvalid & x2e_tready) begin
            x2e_dly_tdata <= x2e_tdata_swap;
        end else begin
            x2e_dly_tdata <=  x2e_dly_tdata;
        end
    end
    
    assign x2e_tdata_swap = {bswap32(x2e_tdata[31:0]), bswap32(x2e_tdata[63:32])};
     

    assign x2e_cmb_data = {x2e_dly_tdata[15:0], x2e_tdata_swap[63:16]};

    always @(posedge clk) begin
        if(rst) begin
            frame_state <= ST_IDLE;
            chdr_len <= 'd0;
        end else begin
            case(frame_state)
            ST_IDLE: begin
                if (x2e_tvalid) begin
                    frame_state <= ST_ETH_L0;
                    chdr_len <= (requested_chdr_len > MAX_UDP_PAYLOAD_BYTES) ?
                                MAX_UDP_PAYLOAD_BYTES : requested_chdr_len[15:0];
                end
            end
            ST_CHDR_PAYLOAD: begin
                if (x2e_tvalid & x2e_framed_tready & x2e_tlast)begin
                    if (cnt_chdr_bytes >= chdr_len) begin
                        frame_state <= ST_IDLE;
                    end else begin
                        frame_state <= ST_CHDR_PAD;
                    end
                end
            end

            ST_CHDR_PAD : begin
                if (x2e_framed_tready & x2e_framed_tvalid) begin
                    if (pad_bytes_left <= 17'd8) begin
                        frame_state <= ST_IDLE;
                    end
                end
            end
            default: begin
                if(x2e_framed_tready)
                frame_state <= frame_state + 3'd1;
            end
            endcase
        end
    end

    assign x2e_tready = ((frame_state >= ST_IPV4_UDP_HDR) & (frame_state < ST_CHDR_PAD)) ? x2e_framed_tready : 1'b0;
    assign x2e_framed_tvalid =  (frame_state == ST_CHDR_PAD) ? 1'b1 :
                                (frame_state == ST_CHDR_PAYLOAD) ? x2e_tvalid : 
                                (frame_state == ST_IDLE) ? 1'b0 : 1'b1;
    // assign x2e_framed_tlast = (frame_state == ST_CHDR_PAYLOAD) ? x2e_tlast : 1'b0;
    // assign x2e_framed_tuser = ((frame_state == ST_CHDR_PAYLOAD) & x2e_tlast) ? {1'b0, chdr_len[2:0]} : 4'b0000;
    assign x2e_framed_tdata = x2e_framed_tvalid ? bswap64(frame_tdata) : 'd0;

    always @(*) begin
        if ((frame_state == ST_CHDR_PAYLOAD) && (cnt_chdr_bytes >= chdr_len) && (x2e_tlast==1'b1)) begin
            x2e_framed_tlast = 1'b1;
        end else if ((frame_state == ST_CHDR_PAD)) begin
            x2e_framed_tlast = (pad_bytes_left <= 17'd8);
        end else begin
            x2e_framed_tlast = 1'b0;
        end
    end

    always @(*) begin
        case (frame_state)
            ST_ETH_L0 : x2e_framed_tkeep = 8'hFF;
            ST_ETH_L1 : x2e_framed_tkeep = 8'hFF;
            ST_ETH_L2_IPV4_L0 : x2e_framed_tkeep = 8'hFF;
            ST_IPV4_L1 : x2e_framed_tkeep = 8'hFF;
            ST_IPV4_L2 : x2e_framed_tkeep = 8'hFF;
            ST_IPV4_UDP_HDR : x2e_framed_tkeep = 8'hFF;
            ST_CHDR_PAYLOAD: begin
                if (x2e_tlast) begin
                    if (cnt_chdr_bytes >= chdr_len) begin
                        case (chdr_len + 'd8 - cnt_chdr_bytes)
                            'd1: x2e_framed_tkeep = 8'h01;
                            'd2: x2e_framed_tkeep = 8'h03;
                            'd3: x2e_framed_tkeep = 8'h07;
                            'd4: x2e_framed_tkeep = 8'h0F;
                            'd5: x2e_framed_tkeep = 8'h1F;
                            'd6: x2e_framed_tkeep = 8'h3F;
                            'd7: x2e_framed_tkeep = 8'h7F;
                            'd8: x2e_framed_tkeep = 8'hFF;
                            default : x2e_framed_tkeep = 8'h00;
                        endcase
                    end else begin
                        x2e_framed_tkeep = 8'hFF;
                    end
                end else begin
                    x2e_framed_tkeep = 8'hFF;
                end
            end
            ST_CHDR_PAD: begin
                if (pad_bytes_left > 17'd8) begin
                    x2e_framed_tkeep = 8'hFF;
                end else begin
                    case (pad_bytes_left[3:0])
                        4'd1: x2e_framed_tkeep = 8'h01;
                        4'd2: x2e_framed_tkeep = 8'h03;
                        4'd3: x2e_framed_tkeep = 8'h07;
                        4'd4: x2e_framed_tkeep = 8'h0F;
                        4'd5: x2e_framed_tkeep = 8'h1F;
                        4'd6: x2e_framed_tkeep = 8'h3F;
                        4'd7: x2e_framed_tkeep = 8'h7F;
                        4'd8: x2e_framed_tkeep = 8'hFF;
                        default : x2e_framed_tkeep = 8'h00;
                    endcase
                end
            end

            default : x2e_framed_tkeep = 8'h00;
        endcase
    end

    assign last_beat = ((frame_state == ST_CHDR_PAYLOAD) || (frame_state == ST_CHDR_PAD)) & (cnt_chdr_bytes > chdr_len);



    wire [47:0] pad;
    wire [47:0] mac_dst;
    wire [15:0] eth_type;
    wire [15:0] misc_ip;
    wire [15:0] ip_len;
    wire [15:0] ident;
    wire [15:0] flag_frag;
    wire [15:0] ttl_prot;
    wire [15:0] iphdr_checksum;
    wire [31:0] ip_dst;
    wire [15:0] udp_dst;
    wire [15:0] udp_src;
    wire [15:0] udp_len;
    wire [15:0] udp_checksum;

    assign mac_dst = x2e_tuser[47:0];   // Extract from router lookup results
    assign eth_type = 16'h0800;  // IPv4
    assign misc_ip = { 4'd4 /* IPv4 */, 4'd5 /* IP HDR Len */, 8'h00 /* DSCP and ECN */};
    assign ip_len = (16'd28 + chdr_len);  // 20 for IP, 8 for UDP
    assign ident = 16'h0;
    assign flag_frag = { 3'b010 /* don't fragment */, 13'h0 };
    assign ttl_prot = { 8'h10 /* TTL */, 8'h11 /* UDP */ };

    assign ip_dst = x2e_tuser[79:48];   // Extract from router lookup results
    assign udp_dst = x2e_tuser[95:80];  // Extract from router lookup results
    assign udp_src = x2e_tuser[111:96];
    assign udp_len = (16'd8 + chdr_len);
    assign udp_checksum = 16'h0;

    ip_hdr_checksum ip_hdr_checksum (
    .clk(clk), .in({misc_ip, ip_len, ident, flag_frag, ttl_prot, 16'd0,
    my_ipv4_addr, ip_dst}), .clken(1'b1), .out(iphdr_checksum)
    );

    always @(*) begin
    case(frame_state)
        ST_ETH_L0         : frame_tdata = {mac_dst[47:0], my_eth_addr[47:32]};
        ST_ETH_L1         : frame_tdata = {my_eth_addr[31:0], eth_type[15:0], misc_ip[15:0]};
        ST_ETH_L2_IPV4_L0 : frame_tdata = {ip_len[15:0], ident[15:0], flag_frag[15:0], ttl_prot[15:0]};
        ST_IPV4_L1        : frame_tdata = {iphdr_checksum[15:0], my_ipv4_addr[31:0], ip_dst[31:16]};
        ST_IPV4_L2        : frame_tdata = {ip_dst[15:0], udp_src[15:0], udp_dst[15:0], udp_len[15:0]};
        ST_IPV4_UDP_HDR   : frame_tdata = {udp_checksum[15:0], x2e_tdata_swap[63:16]};
        ST_CHDR_PAD       : frame_tdata = 64'd0;
        default           : frame_tdata = x2e_cmb_data;
    endcase
    end

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            cnt_chdr_bytes <= 'd6;
        end else if (frame_state == ST_CHDR_PAYLOAD || frame_state == ST_IPV4_UDP_HDR) begin
            if ((x2e_tvalid & x2e_tready & x2e_tlast) & cnt_chdr_bytes >= chdr_len) begin
                cnt_chdr_bytes <= 'd6;
            end else if (x2e_tvalid & x2e_tready) begin
                cnt_chdr_bytes <= cnt_chdr_bytes + 'd8;
            end
            
        end else if ((frame_state == ST_CHDR_PAD) & x2e_framed_tvalid & x2e_framed_tready) begin
            if (pad_bytes_left <= 17'd8) begin
                cnt_chdr_bytes <= 'd6;
            end else begin
                cnt_chdr_bytes <= cnt_chdr_bytes + 'd8;
            end
        end
    end



    // wire [511:0] probe0;
    // assign probe0 = {
    //     x2e_tdata,
    //     x2e_tlast,
    //     x2e_tvalid,
    //     x2e_tready,
        
        
    //     x2e_framed_tdata,
    //     x2e_framed_tkeep,
    //     x2e_framed_tlast,
    //     x2e_framed_tvalid,
    //     x2e_framed_tready,

    //     frame_state,
    //     chdr_len,
    //     frame_tdata,
    //     x2e_dly_tdata,
    //     x2e_cmb_data,
    //     x2e_dly_tvalid,
    //     x2e_dly_tlast,
    //     cnt_chdr_bytes,

    //     last_beat,
    //     x2e_tdata_only_valid
       

    // };
    // ila_1 ila_uoe_packet_gen(
    //     .clk(clk), // input wire clk
    
    
    //     .probe0(probe0) // input wire [511:0] probe0
    // );

endmodule
