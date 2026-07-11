`timescale 1ns / 1ps
`default_nettype none

module fnic_ad9361_spi_bridge_256 #(
    parameter integer SCLK_HALF_PERIOD = 5
) (
    input  wire        clk,
    input  wire        rst,

    input  wire        cmd_valid,
    output wire        cmd_ready,
    input  wire [15:0] cmd_status,
    input  wire [15:0] cmd_seq,
    input  wire [7:0]  cmd_sid,
    input  wire [63:0] cmd_timestamp,
    input  wire [15:0] cmd_id,
    input  wire [7:0]  cmd_flags,
    input  wire [31:0] cmd_arg0,
    input  wire [31:0] cmd_arg1,
    input  wire [31:0] cmd_arg2,

    output reg         resp_valid,
    input  wire        resp_ready,
    output reg  [15:0] resp_seq,
    output reg  [7:0]  resp_sid,
    output reg  [63:0] resp_timestamp,
    output reg  [15:0] resp_cmd_id,
    output reg  [15:0] resp_status,
    output reg  [31:0] resp_value0,
    output reg  [31:0] resp_value1,
    output reg  [31:0] resp_value2,

    output reg         spi_csn,
    output reg         spi_clk,
    output reg         spi_mosi,
    input  wire        spi_miso
);

    localparam [15:0] CMD_WRITE_REG = 16'h0002;
    localparam [15:0] CMD_READ_REG  = 16'h0003;

    localparam [15:0] STATUS_OK      = 16'h0000;
    localparam [15:0] STATUS_BAD_CMD = 16'h0003;

    localparam        FLAG_SPI_BURST = 1'b1;

    localparam [1:0] S_IDLE = 2'd0;
    localparam [1:0] S_XFER = 2'd1;
    localparam [1:0] S_HOLD = 2'd2;
    localparam [1:0] S_RESP = 2'd3;

    reg [1:0]  state = S_IDLE;
    reg [15:0] div_count = 16'd0;
    reg [6:0]  bit_index = 7'd0;
    reg [79:0] tx_shift = 80'd0;
    reg [79:0] rx_shift = 80'd0;
    reg        pending_read = 1'b0;
    reg [15:0] pending_seq = 16'd0;
    reg [7:0]  pending_sid = 8'd0;
    reg [63:0] pending_timestamp = 64'd0;
    reg [15:0] pending_cmd_id = 16'd0;
    reg [15:0] pending_status = STATUS_OK;
    reg [79:0] spi_tx_word;

    wire resp_slot_ready = !resp_valid || resp_ready;
    wire cmd_fire = cmd_valid && cmd_ready;
    wire burst_write_req = (cmd_id == CMD_WRITE_REG) && cmd_flags[4];
    wire [3:0] burst_count_raw = cmd_flags[3:0];
    wire [3:0] burst_count = (burst_count_raw == 4'd0) ? 4'd1 :
                             (burst_count_raw > 4'd8) ? 4'd8 :
                             burst_count_raw;
    wire [6:0] xfer_bits = burst_write_req ?
                           (7'd16 + {burst_count, 3'd0}) :
                           7'd24;
    wire [2:0] burst_count_minus1 = burst_count[2:0] - 3'd1;
    wire [15:0] spi_cmd_word = {
        (cmd_id == CMD_WRITE_REG),
        burst_write_req ? burst_count_minus1 : 3'd0,
        2'd0,
        cmd_arg0[9:0]
    };
    wire [7:0] payload0 = cmd_arg1[7:0];
    wire [7:0] payload1 = cmd_arg1[15:8];
    wire [7:0] payload2 = cmd_arg1[23:16];
    wire [7:0] payload3 = cmd_arg1[31:24];
    wire [7:0] payload4 = cmd_arg2[7:0];
    wire [7:0] payload5 = cmd_arg2[15:8];
    wire [7:0] payload6 = cmd_arg2[23:16];
    wire [7:0] payload7 = cmd_arg2[31:24];

    assign cmd_ready = (state == S_IDLE) && resp_slot_ready;

    always @* begin
        case (burst_write_req ? burst_count : 4'd1)
        4'd2: spi_tx_word = {48'd0, spi_cmd_word, payload0, payload1};
        4'd3: spi_tx_word = {40'd0, spi_cmd_word, payload0, payload1, payload2};
        4'd4: spi_tx_word = {32'd0, spi_cmd_word, payload0, payload1, payload2, payload3};
        4'd5: spi_tx_word = {24'd0, spi_cmd_word, payload0, payload1, payload2, payload3,
                              payload4};
        4'd6: spi_tx_word = {16'd0, spi_cmd_word, payload0, payload1, payload2, payload3,
                              payload4, payload5};
        4'd7: spi_tx_word = {8'd0, spi_cmd_word, payload0, payload1, payload2, payload3,
                              payload4, payload5, payload6};
        4'd8: spi_tx_word = {spi_cmd_word, payload0, payload1, payload2, payload3,
                              payload4, payload5, payload6, payload7};
        default: spi_tx_word = {56'd0, spi_cmd_word, payload0};
        endcase
    end

    always @(posedge clk) begin
        if (rst) begin
            state <= S_IDLE;
            div_count <= 16'd0;
            bit_index <= 5'd0;
            tx_shift <= 80'd0;
            rx_shift <= 80'd0;
            pending_read <= 1'b0;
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
            spi_csn <= 1'b1;
            spi_clk <= 1'b0;
            spi_mosi <= 1'b0;
        end else begin
            if (resp_valid && resp_ready)
                resp_valid <= 1'b0;

            case (state)
            S_IDLE: begin
                spi_csn <= 1'b1;
                spi_clk <= 1'b0;
                spi_mosi <= 1'b0;
                div_count <= 16'd0;

                if (cmd_fire) begin
                    pending_seq <= cmd_seq;
                    pending_sid <= cmd_sid;
                    pending_timestamp <= cmd_timestamp;
                    pending_cmd_id <= cmd_id;
                    pending_status <= cmd_status;
                    pending_read <= (cmd_id == CMD_READ_REG);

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
                    end else if ((cmd_id == CMD_WRITE_REG) ||
                                 (cmd_id == CMD_READ_REG)) begin
                        tx_shift <= spi_tx_word;
                        rx_shift <= 80'd0;
                        bit_index <= xfer_bits - 1'b1;
                        spi_csn <= 1'b0;
                        spi_clk <= 1'b0;
                        spi_mosi <= spi_tx_word[xfer_bits - 1'b1];
                        state <= S_XFER;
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

            S_XFER: begin
                if (div_count != (SCLK_HALF_PERIOD[15:0] - 16'd1)) begin
                    div_count <= div_count + 1'b1;
                end else begin
                    div_count <= 16'd0;

                    if (!spi_clk) begin
                        spi_clk <= 1'b1;
                        // AD9361 no-OS uses SPI mode 1: update MOSI on the
                        // leading edge and sample MISO on the trailing edge.
                        spi_mosi <= tx_shift[bit_index];
                    end else begin
                        spi_clk <= 1'b0;
                        rx_shift[bit_index] <= spi_miso;
                        if (bit_index == 7'd0) begin
                            spi_mosi <= 1'b0;
                            div_count <= 16'd0;
                            state <= S_HOLD;
                        end else begin
                            bit_index <= bit_index - 1'b1;
                        end
                    end
                end
            end

            S_HOLD: begin
                spi_csn <= 1'b0;
                spi_clk <= 1'b0;
                spi_mosi <= 1'b0;

                if (div_count != (SCLK_HALF_PERIOD[15:0] - 16'd1)) begin
                    div_count <= div_count + 1'b1;
                end else begin
                    div_count <= 16'd0;
                    spi_csn <= 1'b1;
                    resp_valid <= 1'b1;
                    resp_seq <= pending_seq;
                    resp_sid <= pending_sid;
                    resp_timestamp <= pending_timestamp;
                    resp_cmd_id <= pending_cmd_id;
                    resp_status <= pending_status;
                    resp_value0 <= pending_read ? {24'd0, rx_shift[7:0]} : 32'd0;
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
