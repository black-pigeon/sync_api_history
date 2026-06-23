

`default_nettype none
module eth_ipv4_chdr64_dispatch_axi_1g_32bit (
    // Clocking and reset interface
    input  wire             clk,
    input  wire             rst,
    // Input 68bit AXI-Stream interface (from MAC)
    input  wire [31:0]      s_mac_tdata,
    input  wire [3:0]       s_mac_tkeep,
    input  wire             s_mac_tlast,
    input  wire             s_mac_tvalid,
    output wire             s_mac_tready,

    input   wire [31:0]     rxc_e2x_tdata,
    input   wire [3:0]      rxc_e2x_tkeep,
    input   wire            rxc_e2x_tlast,
    input   wire            rxc_e2x_tvalid,
    output  wire            rxc_e2x_tready,
        
    // Output AXI-Stream interface to UOE infrastructure
    output wire [31:0]      m_uoe_tdata,
    output wire [111:0]     m_uoe_tuser,
    output wire             m_uoe_tlast,
    output wire             m_uoe_tvalid,
    input  wire             m_uoe_tready,


    // Output AXI-Stream interface to CPU
    output wire [31:0]      m_cpu_tdata,
    output wire [3:0]       m_cpu_tkeep,
    output wire             m_cpu_tlast,
    output wire             m_cpu_tvalid,
    input  wire             m_cpu_tready,

    output  wire [31:0]     rxc_x2c_tdata,
    output  wire [3:0]      rxc_x2c_tkeep,
    output  wire            rxc_x2c_tlast,
    output  wire            rxc_x2c_tvalid,
    input   wire            rxc_x2c_tready,
    // Device addresses
    input  wire [47:0]      my_eth_addr,
    input  wire [31:0]      my_ipv4_addr,
    input  wire [15:0]      my_udp_chdr_port
);

  //---------------------------------------
  // Ethernet/IP/UDP Magic Numbers
  //---------------------------------------

  localparam [47:0] ETH_ADDR_BCAST = {48{1'b1}};
  localparam [15:0] ETH_TYPE_IPV4  = 16'h0800;
  localparam [7:0]  IPV4_PROTO_UDP = 8'h11;
  localparam [7:0]  IPV4_PROTO_TCP = 8'h06;
  localparam [15:0] OFFLOAD_PORT1 = 49200;
  localparam [15:0] OFFLOAD_PORT2 = 49202;
  localparam [15:0] OFFLOAD_PORT3 = 49203;
  localparam [15:0] OFFLOAD_PORT4 = 49204;
  //---------------------------------------
  // Byte-swapping function
  //---------------------------------------
  function [15:0] bswap16(
    input  [15:0] din
  );
    begin
      bswap16 = {din[0 +: 8], din[8 +: 8]};
    end
  endfunction

  function [31:0] bswap32(
    input  [31:0] din
  );
    begin
      bswap32 = {din[0 +: 8], din[8 +: 8],
                 din[16+: 8], din[24+: 8]};
    end
  endfunction

  function [47:0] bswap48(
    input  [47:0] din
  );
    begin
      bswap48 = {din[0 +: 8], din[8 +: 8], din[16 +: 8], 
                 din[24 +: 8], din[32+: 8], din[40+: 8]};
    end
  endfunction

  function [63:0] bswap64(
    input  [63:0] din
  );
    begin
      bswap64 = {din[0 +: 8], din[8 +: 8], din[16 +: 8], din[24 +: 8],
                 din[32+: 8], din[40+: 8], din[48 +: 8], din[56 +: 8]};
    end
  endfunction

  //---------------------------------------
  // Input pipeline stage
  //---------------------------------------

  wire [31:0] in_tdata;
  wire [3:0]  in_tkeep;
  wire        in_tlast, in_tvalid;
  reg         in_tready;


  reg  [31:0] in_dly_tdata;
  reg  [3:0]  in_dly_tkeep;
  reg         in_dly_tlast, in_dly_tvalid;
  wire        in_dly_tready;

  wire [31:0] cpu_tdata;
  wire [3:0]  cpu_tkeep;
  reg         cpu_tlast, cpu_terror, cpu_tvalid;
  wire        cpu_tready;

  wire [31:0] uoe_tdata;
  wire [111:0] uoe_tuser;
  wire        uoe_tlast, uoe_tvalid, uoe_tready;
//   wire        uoe_terror;




	axi_fifo #(
		.WIDTH(32+4+1),.SIZE(10)
	) in_reg_i (
		.clk(clk), .reset(rst), .clear(1'b0),
		.i_tdata({s_mac_tlast, s_mac_tkeep, s_mac_tdata}),
		.i_tvalid(s_mac_tvalid), .i_tready(s_mac_tready),
		.o_tdata({in_tlast, in_tkeep, in_tdata}),
		.o_tvalid(in_tvalid), .o_tready(in_tready),
		.space(), .occupied()
	);


	always @(posedge clk ) begin
		if (rst==1'b1) begin
		in_dly_tdata <= 'd0;
		in_dly_tkeep <= 'd0;
		in_dly_tlast <= 'd0;
		in_dly_tvalid <= 'd0;
		end  else begin
		in_dly_tdata <= in_tdata;
		in_dly_tkeep <= in_tkeep;
		in_dly_tlast <= in_tlast;
		in_dly_tvalid  <= in_tvalid;
		end
	end

  //---------------------------------------
  // Classification state machine
  //---------------------------------------

	localparam [3:0] ST_IDLE_ETH_L0    = 4'd0;
	localparam [3:0] ST_IDLE_ETH_L1    = 4'd1;
	localparam [3:0] ST_IDLE_ETH_L2    = 4'd2;
	localparam [3:0] ST_ETH_IPV4  	   = 4'd3;
	localparam [3:0] ST_IPV4_L1        = 4'd4;
	localparam [3:0] ST_IPV4_L2        = 4'd5;
	localparam [3:0] ST_IPV4_L3        = 4'd6;
	localparam [3:0] ST_IPV4_L4        = 4'd7;
	localparam [3:0] ST_IPV4_UDP       = 4'd8;
	localparam [3:0] ST_UDP_L1         = 4'd9;
	localparam [3:0] ST_FWD_UOE        = 4'd10;
	localparam [3:0] ST_FWD_UOE_WAIT   = 4'd11;
	localparam [3:0] ST_FWD_CPU        = 4'd12;
	localparam [3:0] ST_DROP_PKT       = 4'd13;

	// State info
	reg [3:0] state = ST_IDLE_ETH_L0;
	reg [3:0] state_dly = 0;
	reg       discard_cpu_pkt = 1'b0;
	// reg [31:0]    cnt_rx_bytes;

	// Cached fields
	reg [47:0] eth_dst_addr_cached, eth_src_addr_cached;
	reg [15:0] mac_type_cached;
	reg [7:0]  ipv4_proto_type_cached;
	reg [31:0] ipv4_src_addr_cached;
	reg [31:0] ipv4_dst_addr_cached;
	reg [15:0] udp_src_port_cached;
	reg [15:0] udp_dst_port_cached;

  
    always @(posedge clk) begin
        if (rst) begin
            state <= ST_IDLE_ETH_L0;
        end else if (in_tvalid && in_tready)begin
			case (state)
				// ----------------------------------
				// | 		DstMAC_HI (47:16) 		|
				// ----------------------------------
				ST_IDLE_ETH_L0 :begin
					if(!in_tlast) begin
						state <= ST_IDLE_ETH_L1;
					end else begin
						state <= ST_IDLE_ETH_L0;
					end
				end
				// --------------------------------------
				// | SRC_MAC_HI(47:32)| DstMAC_L (15:0) |
				// --------------------------------------
				ST_IDLE_ETH_L1 : begin
					if(!in_tlast) begin
						state <= ST_IDLE_ETH_L2;
					end else begin
						state <= ST_IDLE_ETH_L0;
					end
				end

				// ------------------------------------
				// | 			SRC_MAC_LOW(31:0)     |
				// ------------------------------------
				ST_IDLE_ETH_L2 : begin
					if(!in_tlast) begin
						// E200 shares the physical Ethernet path with the PS/Linux
						// stack. The host often addresses packets to the PS MAC, so
						// let the IP/UDP filter decide whether this is an offload
						// packet instead of requiring the hard-coded PL MAC here.
						state <= ST_ETH_IPV4;
					end else begin
						state <= ST_IDLE_ETH_L0;
					end
				end

				// ------------------------------------
				// | 	IPV4		| ETH_TYPE（8080）|
				// ------------------------------------
				ST_ETH_IPV4 : begin
					if(!in_tlast) begin
						// 不是IP包， forward to cpu 
						if(bswap16(in_tdata[15:0]) != ETH_TYPE_IPV4)begin
							state <= ST_FWD_CPU;
						end else begin
							state <= ST_IPV4_L1;
						end
					end else begin
						state <= ST_IDLE_ETH_L0;
					end
				end

				// ------------------------------------
				// | 	ID		 	| LENGTH 		  |
				// ------------------------------------
				ST_IPV4_L1: begin
					if(!in_tlast) begin
						state <= ST_IPV4_L2;
					end else begin
						state <= ST_IDLE_ETH_L0;
					end
				end

				// ------------------------------------
				// | UDP	| TTL    | OFFSET 		  |
				// ------------------------------------
				ST_IPV4_L2: begin
					if(!in_tlast) begin
						// 不是UDP包，forward to cpu 
						if(in_tdata[31:24] != IPV4_PROTO_UDP) begin
							state <= ST_FWD_CPU;
						end else begin
							state <= ST_IPV4_L3;
						end
					end else begin
						state <= ST_IDLE_ETH_L0;
					end
				end

				// ------------------------------------
				// | SRC_IP[31:16]   	| CHECK_SUM   |
				// ------------------------------------
				ST_IPV4_L3 : begin
					if(!in_tlast) begin
						state <= ST_IPV4_L4;
					end else begin
						state <= ST_IDLE_ETH_L0;
					end
				end

				// ------------------------------------
				// | DST_IP[31:16]  | SRC_IP[15:0]	  |
				// ------------------------------------
				ST_IPV4_L4 : begin
					if(!in_tlast) begin
						state <= ST_IPV4_UDP;
					end else begin
						state <= ST_IDLE_ETH_L0;
					end
				end

				// ------------------------------------
				// | SRC_PORT    | DST_IP[15:0]       |
				// ------------------------------------
				ST_IPV4_UDP : begin
					if(!in_tlast) begin
						state <= ST_UDP_L1;
					end else begin
						state <= ST_IDLE_ETH_L0;
					end
				end

				// ------------------------------------
				// | LENGTH    | DST_PORT[15:0]		  |
				// ------------------------------------
				ST_UDP_L1 : begin
					if(!in_tlast) begin
						if(ipv4_dst_addr_cached != my_ipv4_addr) begin
							state <= ST_FWD_CPU;
						end else if(bswap16(in_tdata[15:0]) == OFFLOAD_PORT1) begin
							state <= ST_FWD_UOE;
						end else if(bswap16(in_tdata[15:0]) == OFFLOAD_PORT2) begin
							state <= ST_FWD_UOE;
						end else begin
							state <= ST_FWD_CPU;
						end
					end else begin
						state <= ST_IDLE_ETH_L0;
					end
				end

				ST_FWD_CPU : begin
					if(in_tlast) begin
						state <= ST_IDLE_ETH_L0;
					end
				end

				ST_FWD_UOE : begin
					if(in_tlast) begin
						state <= ST_IDLE_ETH_L0;
					end
				end

				default : state <= ST_IDLE_ETH_L0;
			endcase
        end
    end

	always @(posedge clk ) begin
		if (rst==1'b1) begin
			eth_dst_addr_cached <= 'd0;
		end else if (state == ST_IDLE_ETH_L0) begin
			eth_dst_addr_cached[47:16] <= bswap32(in_tdata);
		end else if(state == ST_IDLE_ETH_L1)begin
			eth_dst_addr_cached[15:0] <=  bswap16(in_tdata[15:0]);
		end
	end

	always @(posedge clk ) begin
		if (rst==1'b1) begin
			eth_src_addr_cached <= 'd0;
		end else if (state == ST_IDLE_ETH_L1) begin
			eth_src_addr_cached[47:32] <= bswap16(in_tdata[31:16]);
		end else if(state == ST_IDLE_ETH_L2)begin
			eth_src_addr_cached[31:0] <=  bswap32(in_tdata);
		end
	end

	always @(posedge clk ) begin
		if (rst==1'b1) begin
			mac_type_cached <= 'd0;
		end else if (state == ST_ETH_IPV4) begin
			mac_type_cached <= bswap16(in_tdata[15:0]);
		end
	end

	always @(posedge clk ) begin
		if (rst==1'b1) begin
			ipv4_proto_type_cached <= 'd0;
		end else if (state == ST_IPV4_L2) begin
			ipv4_proto_type_cached <= in_tdata[31:24];
		end
	end

	always @(posedge clk ) begin
		if (rst==1'b1) begin
			ipv4_src_addr_cached <= 'd0;
		end else if (state == ST_IPV4_L3) begin
			ipv4_src_addr_cached[31:16] <= bswap16(in_tdata[31:16]);
		end else if (state == ST_IPV4_L4) begin
			ipv4_src_addr_cached[15:0] <= bswap16(in_tdata[15:0]);
		end
	end

	always @(posedge clk ) begin
		if (rst==1'b1) begin
			ipv4_dst_addr_cached <= 'd0;
		end else if (state == ST_IPV4_L4) begin
			ipv4_dst_addr_cached[31:16] <= bswap16(in_tdata[31:16]);
		end else if (state == ST_IPV4_UDP) begin
			ipv4_dst_addr_cached[15:0] <= bswap16(in_tdata[15:0]);
		end
	end

	always @(posedge clk ) begin
		if (rst==1'b1) begin
			udp_src_port_cached <= 'd0;
		end else if (state == ST_IPV4_UDP) begin
			udp_src_port_cached <= bswap16(in_tdata[31:16]);
		end
	end

	always @(posedge clk ) begin
		if (rst==1'b1) begin
			udp_dst_port_cached <= 'd0;
		end else if (state == ST_UDP_L1) begin
			udp_dst_port_cached <= bswap16(in_tdata[15:0]);
		end
	end

	always @(posedge clk ) begin
		if (rst==1'b1) begin
			discard_cpu_pkt <= 1'b0;
		end else if ((state == ST_UDP_L1) && (ipv4_dst_addr_cached == my_ipv4_addr)) begin
			if (in_tvalid & in_tready) begin
				if (bswap16(in_tdata[15:0]) == OFFLOAD_PORT1) begin
					discard_cpu_pkt <= 1'b1;
				end else if (bswap16(in_tdata[15:0]) == OFFLOAD_PORT2) begin
					discard_cpu_pkt <= 1'b1;
				end else begin
					discard_cpu_pkt <= 1'b0;
				end
			end
		end else if((in_tvalid & in_tready) & (state == ST_FWD_UOE))begin
			discard_cpu_pkt <=  1'b0;
		end
	end

  
	always @(*) begin
		case (state)
		ST_IDLE_ETH_L0: begin
			in_tready   = cpu_tready;
			cpu_tvalid  = in_tvalid;
			cpu_tlast   = in_tlast;
			cpu_terror  = in_tlast;   // Illegal short packet: Drop it
		end
		ST_IDLE_ETH_L1: begin 
			in_tready   = cpu_tready;
			cpu_tvalid  = in_tvalid;
			cpu_tlast   = in_tlast;
			cpu_terror  = in_tlast;   // Illegal short packet: Drop it
		end
		ST_IDLE_ETH_L2: begin 
			in_tready   = cpu_tready;
			cpu_tvalid  = in_tvalid;
			cpu_tlast   = in_tlast;
			cpu_terror  = in_tlast;   // Illegal short packet: Drop it
		end
		ST_ETH_IPV4: begin 
			in_tready   = cpu_tready;
			cpu_tvalid  = in_tvalid;
			cpu_tlast   = in_tlast;
			cpu_terror  = in_tlast;   // Illegal short packet: Drop it
		end
		ST_IPV4_L1: begin 
			in_tready   = cpu_tready;
			cpu_tvalid  = in_tvalid;
			cpu_tlast   = in_tlast;
			cpu_terror  = in_tlast;   // Illegal short packet: Drop it
		end

		ST_IPV4_L2: begin 
			in_tready   = cpu_tready;
			cpu_tvalid  = in_tvalid;
			cpu_tlast   = in_tlast;
			cpu_terror  = in_tlast;   // Illegal short packet: Drop it
		end

		ST_IPV4_L3: begin 
			in_tready   = cpu_tready;
			cpu_tvalid  = in_tvalid;
			cpu_tlast   = in_tlast;
			cpu_terror  = in_tlast;   // Illegal short packet: Drop it
		end

		ST_IPV4_L4: begin 
			in_tready   = cpu_tready;
			cpu_tvalid  = in_tvalid;
			cpu_tlast   = in_tlast;
			cpu_terror  = in_tlast;   // Illegal short packet: Drop it
		end

		ST_IPV4_UDP: begin
			in_tready   = cpu_tready;
			cpu_tvalid  = in_tvalid;
			cpu_tlast   = in_tlast;
			cpu_terror  = in_tlast;   // Illegal short packet: Drop it
		end

		ST_UDP_L1 : begin
			in_tready   = cpu_tready;
			cpu_tvalid  = in_tvalid;
			cpu_tlast   = in_tlast;
			cpu_terror  = in_tlast;   // Illegal short packet: Drop it
		end

		ST_FWD_UOE: begin 
			in_tready   = uoe_tready & (discard_cpu_pkt ? cpu_tready : 1'b1);
			cpu_tvalid  = discard_cpu_pkt;
			cpu_tlast   = discard_cpu_pkt;
			cpu_terror  = discard_cpu_pkt;
		end

		ST_FWD_CPU: begin 
			in_tready   = cpu_tready;
			cpu_tvalid  = in_tvalid;
			cpu_tlast   = in_tlast;
			cpu_terror  = 1'b0;
		end

		default: begin
			in_tready   = 1'b0;
			cpu_tvalid  = 1'b0;
			cpu_tlast   = 1'b0;
			cpu_terror  = 1'b0;
		end
		endcase
	end


  assign cpu_tdata  = in_tdata;
  assign cpu_tkeep  = in_tkeep;

  reg pad_valid;

  always @(posedge clk ) begin
    if (rst==1'b1) begin
      pad_valid <= 1'b0;
    end else if ((in_tlast & in_tvalid & in_tready) && (state == ST_FWD_UOE)) begin
      case (in_tkeep)
        4'h3: pad_valid <= 1'b1;
        4'hF: pad_valid <= 1'b1;
        default: pad_valid <= 1'b0;
      endcase
	end else if(pad_valid & uoe_tready)begin
      pad_valid <= 1'b0;
    end
  end

  assign uoe_tdata  = {in_tdata[15:0], in_dly_tdata[31:16]};
  assign uoe_tuser  = { udp_dst_port_cached, udp_src_port_cached, ipv4_src_addr_cached, eth_src_addr_cached};
  assign uoe_tlast  = (((in_tkeep==8'h1) || (in_tkeep == 8'h3)) & (state == ST_FWD_UOE))? in_tlast : (pad_valid);
  assign uoe_tvalid = ((~discard_cpu_pkt) & (state == ST_FWD_UOE) & in_tvalid) | pad_valid;


  //---------------------------------------
  // Output processing
  //---------------------------------------

//   wire [31:0] o_cpu_tdata;
//   wire [3:0]  o_cpu_tkeep;
//   wire        o_cpu_terror, o_cpu_tlast, o_cpu_tvalid, o_cpu_tready;

//   axi_fifo #(
//     .WIDTH(32+4+1+1),.SIZE(1)
//   ) out_reg_cpu_i (
//     .clk(clk), .reset(rst), .clear(1'b0),
//     .i_tdata({cpu_tlast, cpu_terror, cpu_tkeep, cpu_tdata}),
//     .i_tvalid(cpu_tvalid), .i_tready(cpu_tready),
//     .o_tdata({o_cpu_tlast, o_cpu_terror, o_cpu_tkeep, o_cpu_tdata}),
//     .o_tvalid(o_cpu_tvalid), .o_tready(o_cpu_tready),
//     .space(), .occupied()
//   );

  // We cannot make a CHDR/noCHDR routing decision until we are in the middle
  // of a packet so we use a packet gate for the CPU path because we can rewind 
  // the write pointer and drop the packet in case it's destined for the CHDR
  // path.
  // NOTE: The SIZE of this FIFO must be 11 to accomodate a 9000 byte jumbo frame
  //       regardless of the CHDR MTU
  axi_packet_gate #( .WIDTH(32+4), .SIZE(11), .USE_AS_BUFF(0) ) cpu_out_gate_i (
    .clk(clk), .reset(rst), .clear(1'b0),
    .i_tdata({cpu_tkeep, cpu_tdata}), .i_tlast(cpu_tlast), .i_terror(cpu_terror),
    .i_tvalid(cpu_tvalid), .i_tready(cpu_tready),
    .o_tdata({m_cpu_tkeep, m_cpu_tdata}), .o_tlast(m_cpu_tlast),
    .o_tvalid(m_cpu_tvalid), .o_tready(m_cpu_tready)
  );

  wire        o_uoe_data_tvalid, o_uoe_user_tvalid;
  wire        o_uoe_data_tready, o_uoe_user_tready;

  axi_fifo #(
    .WIDTH(112),.SIZE(8)
  ) uoe_user_fifo_i (
    .clk(clk), .reset(rst), .clear(1'b0),
    .i_tdata(uoe_tuser),
    .i_tvalid(uoe_tvalid & uoe_tready & uoe_tlast ), .i_tready(/* Always ready */),
    .o_tdata(m_uoe_tuser),
    .o_tvalid(o_uoe_user_tvalid), .o_tready(o_uoe_user_tready),
    .space(), .occupied()
  );

  axi_packet_gate #(
    .WIDTH(32), .SIZE(11), .USE_AS_BUFF(1), .MIN_PKT_SIZE(1)
  ) uoe_out_gate_i (
    .clk(clk), .reset(rst), .clear(1'b0),
    .i_tdata(uoe_tdata), .i_tlast(uoe_tlast), .i_terror(1'b0),
    .i_tvalid(uoe_tvalid), .i_tready(uoe_tready),
    .o_tdata(m_uoe_tdata), .o_tlast(m_uoe_tlast),
    .o_tvalid(o_uoe_data_tvalid), .o_tready(o_uoe_data_tready)
  );

  assign m_uoe_tvalid = o_uoe_data_tvalid & o_uoe_user_tvalid;
  assign o_uoe_user_tready = m_uoe_tready & m_uoe_tvalid & m_uoe_tlast;
  assign o_uoe_data_tready = m_uoe_tready & o_uoe_user_tvalid;


  	localparam 		RXC_IDLE = 'd0 ;
	localparam 		RXC_X2C  = 'd1 ;
	localparam	 	RXC_UOE  = 'd2 ;

    reg 	[3:0]	rxc_state;
	wire [31:0]     rxc_e2b_tdata;
	wire [3:0]      rxc_e2b_tkeep;
	wire            rxc_e2b_tlast;
	wire            rxc_e2b_tvalid;
	wire            rxc_e2b_tready;

	axi_fifo #(
		.WIDTH(32+4+1),.SIZE(7)
	) axi_rxc_buffer (
		.clk(clk), .reset(rst), .clear(1'b0),
		.i_tdata({rxc_e2x_tlast, rxc_e2x_tkeep, rxc_e2x_tdata}),
		.i_tvalid(rxc_e2x_tvalid), .i_tready(rxc_e2x_tready),
		.o_tdata({rxc_e2b_tlast, rxc_e2b_tkeep, rxc_e2b_tdata}),
		.o_tvalid(rxc_e2b_tvalid), .o_tready(rxc_e2b_tready),
		.space(), .occupied()
	);

	always @(posedge clk ) begin
		state_dly <= state;
	end

	always @(posedge clk ) begin
		if (rst==1'b1) begin
			rxc_state <= RXC_IDLE;
		end else begin
			case (rxc_state)
				RXC_IDLE : begin
					if ((state != state_dly) && (state == ST_FWD_CPU)) begin
						rxc_state <= RXC_X2C;
					end else if ((state != state_dly) && (state == ST_FWD_UOE)) begin
						rxc_state <= RXC_UOE;
					end
				end

				RXC_X2C : begin
					if (rxc_e2b_tvalid & rxc_e2b_tready & rxc_e2b_tlast) begin
						rxc_state <= RXC_IDLE;
					end
				end	

				RXC_UOE : begin
					if (rxc_e2b_tvalid & rxc_e2b_tready & rxc_e2b_tlast) begin
						rxc_state <= RXC_IDLE;
					end
				end

				default: rxc_state <= RXC_IDLE;
			endcase
		end
	end

	assign rxc_x2c_tdata = rxc_e2b_tdata;
	assign rxc_x2c_tkeep = rxc_e2b_tkeep;
	assign rxc_x2c_tlast = (rxc_state == RXC_X2C) & rxc_e2b_tlast;

	assign rxc_x2c_tvalid = (rxc_state == RXC_X2C) & rxc_e2b_tvalid;
	assign rxc_e2b_tready = (rxc_state==RXC_X2C) ? rxc_x2c_tready :
							(rxc_state==RXC_UOE) ? 1'b1 : 1'b0;

endmodule // eth_ipv4_chdr64_dispatch
`default_nettype wire
