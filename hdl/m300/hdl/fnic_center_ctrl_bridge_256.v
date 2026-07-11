`timescale 1ns / 1ps
`default_nettype none

module fnic_center_ctrl_bridge_256 #(
    parameter integer AXI_ADDR_WIDTH = 9,
    parameter [31:0] TIMEOUT_CYCLES = 32'd100000
) (
    input  wire         clk,
    input  wire         rst,

    input  wire         cmd_valid,
    output wire         cmd_ready,
    input  wire [15:0]  cmd_status,
    input  wire [15:0]  cmd_seq,
    input  wire [7:0]   cmd_sid,
    input  wire [63:0]  cmd_timestamp,
    input  wire [15:0]  cmd_id,
    input  wire [31:0]  cmd_arg0,
    input  wire [31:0]  cmd_arg1,

    output reg          resp_valid,
    input  wire         resp_ready,
    output reg  [15:0]  resp_seq,
    output reg  [7:0]   resp_sid,
    output reg  [63:0]  resp_timestamp,
    output reg  [15:0]  resp_cmd_id,
    output reg  [15:0]  resp_status,
    output reg  [31:0]  resp_value0,
    output reg  [31:0]  resp_value1,
    output reg  [31:0]  resp_value2,

    output reg  [AXI_ADDR_WIDTH-1:0] m_axi_awaddr,
    output wire [2:0]                m_axi_awprot,
    output reg                       m_axi_awvalid,
    input  wire                      m_axi_awready,
    output reg  [31:0]               m_axi_wdata,
    output reg  [3:0]                m_axi_wstrb,
    output reg                       m_axi_wvalid,
    input  wire                      m_axi_wready,
    input  wire [1:0]                m_axi_bresp,
    input  wire                      m_axi_bvalid,
    output reg                       m_axi_bready,
    output reg  [AXI_ADDR_WIDTH-1:0] m_axi_araddr,
    output wire [2:0]                m_axi_arprot,
    output reg                       m_axi_arvalid,
    input  wire                      m_axi_arready,
    input  wire [31:0]               m_axi_rdata,
    input  wire [1:0]                m_axi_rresp,
    input  wire                      m_axi_rvalid,
    output reg                       m_axi_rready
);

    localparam [15:0] CMD_WRITE_REG = 16'h0002;
    localparam [15:0] CMD_READ_REG  = 16'h0003;

    localparam [15:0] STATUS_OK         = 16'h0000;
    localparam [15:0] STATUS_BAD_CMD    = 16'h0003;
    localparam [15:0] STATUS_AXI_ERROR  = 16'h0006;
    localparam [15:0] STATUS_TIMEOUT    = 16'h0007;

    localparam [2:0] S_IDLE       = 3'd0;
    localparam [2:0] S_WRITE_ADDR = 3'd1;
    localparam [2:0] S_WRITE_RESP = 3'd2;
    localparam [2:0] S_READ_ADDR  = 3'd3;
    localparam [2:0] S_READ_DATA  = 3'd4;
    localparam [2:0] S_RESP       = 3'd5;

    reg [2:0]  state = S_IDLE;
    reg [31:0] timeout_count = 32'd0;
    reg [15:0] pending_seq = 16'd0;
    reg [7:0]  pending_sid = 8'd0;
    reg [63:0] pending_timestamp = 64'd0;
    reg [15:0] pending_cmd_id = 16'd0;
    reg [15:0] pending_status = STATUS_OK;

    wire resp_slot_ready = !resp_valid || resp_ready;
    wire cmd_fire = cmd_valid && cmd_ready;
    wire timeout = (timeout_count >= TIMEOUT_CYCLES);

    assign cmd_ready = (state == S_IDLE) && resp_slot_ready;
    assign m_axi_awprot = 3'b000;
    assign m_axi_arprot = 3'b000;

    always @(posedge clk) begin
        if (rst) begin
            state <= S_IDLE;
            timeout_count <= 32'd0;
            pending_seq <= 16'd0;
            pending_sid <= 8'd0;
            pending_timestamp <= 64'd0;
            pending_cmd_id <= 16'd0;
            pending_status <= STATUS_OK;
            resp_valid <= 1'b0;
            resp_seq <= 16'd0;
            resp_sid <= 8'd0;
            resp_timestamp <= 64'd0;
            resp_cmd_id <= 16'd0;
            resp_status <= STATUS_OK;
            resp_value0 <= 32'd0;
            resp_value1 <= 32'd0;
            resp_value2 <= 32'd0;
            m_axi_awaddr <= {AXI_ADDR_WIDTH{1'b0}};
            m_axi_awvalid <= 1'b0;
            m_axi_wdata <= 32'd0;
            m_axi_wstrb <= 4'h0;
            m_axi_wvalid <= 1'b0;
            m_axi_bready <= 1'b0;
            m_axi_araddr <= {AXI_ADDR_WIDTH{1'b0}};
            m_axi_arvalid <= 1'b0;
            m_axi_rready <= 1'b0;
        end else begin
            if (resp_valid && resp_ready)
                resp_valid <= 1'b0;

            if (state == S_IDLE)
                timeout_count <= 32'd0;
            else if (!timeout)
                timeout_count <= timeout_count + 1'b1;

            case (state)
            S_IDLE: begin
                m_axi_awvalid <= 1'b0;
                m_axi_wvalid <= 1'b0;
                m_axi_bready <= 1'b0;
                m_axi_arvalid <= 1'b0;
                m_axi_rready <= 1'b0;

                if (cmd_fire) begin
                    pending_seq <= cmd_seq;
                    pending_sid <= cmd_sid;
                    pending_timestamp <= cmd_timestamp;
                    pending_cmd_id <= cmd_id;
                    pending_status <= cmd_status;

                    if (cmd_status != STATUS_OK) begin
                        resp_valid <= 1'b1;
                        resp_seq <= cmd_seq;
                        resp_sid <= cmd_sid;
                        resp_timestamp <= cmd_timestamp;
                        resp_cmd_id <= cmd_id;
                        resp_status <= cmd_status;
                        resp_value0 <= 32'd0;
                        resp_value1 <= 32'd0;
                        resp_value2 <= 32'd0;
                        state <= S_RESP;
                    end else if (cmd_id == CMD_WRITE_REG) begin
                        m_axi_awaddr <= cmd_arg0[AXI_ADDR_WIDTH-1:0];
                        m_axi_wdata <= cmd_arg1;
                        m_axi_wstrb <= 4'hf;
                        m_axi_awvalid <= 1'b1;
                        m_axi_wvalid <= 1'b1;
                        m_axi_bready <= 1'b1;
                        state <= S_WRITE_ADDR;
                    end else if (cmd_id == CMD_READ_REG) begin
                        m_axi_araddr <= cmd_arg0[AXI_ADDR_WIDTH-1:0];
                        m_axi_arvalid <= 1'b1;
                        m_axi_rready <= 1'b1;
                        state <= S_READ_ADDR;
                    end else begin
                        resp_valid <= 1'b1;
                        resp_seq <= cmd_seq;
                        resp_sid <= cmd_sid;
                        resp_timestamp <= cmd_timestamp;
                        resp_cmd_id <= cmd_id;
                        resp_status <= STATUS_BAD_CMD;
                        resp_value0 <= 32'd0;
                        resp_value1 <= 32'd0;
                        resp_value2 <= 32'd0;
                        state <= S_RESP;
                    end
                end
            end

            S_WRITE_ADDR: begin
                if (m_axi_awvalid && m_axi_awready)
                    m_axi_awvalid <= 1'b0;
                if (m_axi_wvalid && m_axi_wready)
                    m_axi_wvalid <= 1'b0;
                if ((!m_axi_awvalid || m_axi_awready) &&
                    (!m_axi_wvalid || m_axi_wready)) begin
                    state <= S_WRITE_RESP;
                end else if (timeout) begin
                    m_axi_awvalid <= 1'b0;
                    m_axi_wvalid <= 1'b0;
                    m_axi_bready <= 1'b0;
                    resp_valid <= 1'b1;
                    resp_seq <= pending_seq;
                    resp_sid <= pending_sid;
                    resp_timestamp <= pending_timestamp;
                    resp_cmd_id <= pending_cmd_id;
                    resp_status <= STATUS_TIMEOUT;
                    resp_value0 <= 32'd0;
                    resp_value1 <= 32'd0;
                    resp_value2 <= 32'd0;
                    state <= S_RESP;
                end
            end

            S_WRITE_RESP: begin
                if (m_axi_bvalid && m_axi_bready) begin
                    m_axi_bready <= 1'b0;
                    resp_valid <= 1'b1;
                    resp_seq <= pending_seq;
                    resp_sid <= pending_sid;
                    resp_timestamp <= pending_timestamp;
                    resp_cmd_id <= pending_cmd_id;
                    resp_status <= (m_axi_bresp == 2'b00) ? pending_status : STATUS_AXI_ERROR;
                    resp_value0 <= 32'd0;
                    resp_value1 <= 32'd0;
                    resp_value2 <= 32'd0;
                    state <= S_RESP;
                end else if (timeout) begin
                    m_axi_bready <= 1'b0;
                    resp_valid <= 1'b1;
                    resp_seq <= pending_seq;
                    resp_sid <= pending_sid;
                    resp_timestamp <= pending_timestamp;
                    resp_cmd_id <= pending_cmd_id;
                    resp_status <= STATUS_TIMEOUT;
                    resp_value0 <= 32'd0;
                    resp_value1 <= 32'd0;
                    resp_value2 <= 32'd0;
                    state <= S_RESP;
                end
            end

            S_READ_ADDR: begin
                if (m_axi_arvalid && m_axi_arready)
                    m_axi_arvalid <= 1'b0;
                if (m_axi_arvalid && m_axi_arready)
                    state <= S_READ_DATA;
                else if (timeout) begin
                    m_axi_arvalid <= 1'b0;
                    m_axi_rready <= 1'b0;
                    resp_valid <= 1'b1;
                    resp_seq <= pending_seq;
                    resp_sid <= pending_sid;
                    resp_timestamp <= pending_timestamp;
                    resp_cmd_id <= pending_cmd_id;
                    resp_status <= STATUS_TIMEOUT;
                    resp_value0 <= 32'd0;
                    resp_value1 <= 32'd0;
                    resp_value2 <= 32'd0;
                    state <= S_RESP;
                end
            end

            S_READ_DATA: begin
                if (m_axi_rvalid && m_axi_rready) begin
                    m_axi_rready <= 1'b0;
                    resp_valid <= 1'b1;
                    resp_seq <= pending_seq;
                    resp_sid <= pending_sid;
                    resp_timestamp <= pending_timestamp;
                    resp_cmd_id <= pending_cmd_id;
                    resp_status <= (m_axi_rresp == 2'b00) ? pending_status : STATUS_AXI_ERROR;
                    resp_value0 <= m_axi_rdata;
                    resp_value1 <= 32'd0;
                    resp_value2 <= 32'd0;
                    state <= S_RESP;
                end else if (timeout) begin
                    m_axi_rready <= 1'b0;
                    resp_valid <= 1'b1;
                    resp_seq <= pending_seq;
                    resp_sid <= pending_sid;
                    resp_timestamp <= pending_timestamp;
                    resp_cmd_id <= pending_cmd_id;
                    resp_status <= STATUS_TIMEOUT;
                    resp_value0 <= 32'd0;
                    resp_value1 <= 32'd0;
                    resp_value2 <= 32'd0;
                    state <= S_RESP;
                end
            end

            S_RESP: begin
                if (!resp_valid || resp_ready)
                    state <= S_IDLE;
            end

            default: begin
                state <= S_IDLE;
            end
            endcase
        end
    end

endmodule

`default_nettype wire
