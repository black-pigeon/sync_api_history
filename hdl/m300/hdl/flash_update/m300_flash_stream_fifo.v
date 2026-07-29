`timescale 1ns / 1ps
`default_nettype none

// Buffers the 128-bit XDMA H2C stream and presents firmware bytes in host
// memory order.  Storing complete beats avoids a 16-write-port byte RAM.
module m300_flash_stream_fifo #(
    parameter integer DEPTH = 512,
    parameter integer COUNT_WIDTH = 14
) (
    input  wire         clk,
    input  wire         rst,

    input  wire [127:0] s_axis_tdata,
    input  wire [15:0]  s_axis_tkeep,
    input  wire         s_axis_tvalid,
    output wire         s_axis_tready,

    output wire [7:0]   byte_data,
    output wire         byte_valid,
    input  wire         byte_ready,
    output reg  [COUNT_WIDTH-1:0] byte_count
);

    localparam integer PTR_WIDTH = $clog2(DEPTH);

    reg [127:0] data_mem [0:DEPTH-1];
    reg [4:0]   length_mem [0:DEPTH-1];
    reg [PTR_WIDTH-1:0] write_ptr;
    reg [PTR_WIDTH-1:0] read_ptr;
    reg [PTR_WIDTH:0]   word_count;

    reg [127:0] current_data;
    reg [4:0]   current_length;
    reg         current_valid;

    integer keep_index;
    integer pack_index;
    reg [4:0] input_length;
    reg [127:0] packed_input_data;

    wire load_word = !current_valid && (word_count != 0);
    wire write_word = s_axis_tvalid && s_axis_tready;
    wire pop_byte = byte_valid && byte_ready;

    always @(*) begin
        input_length = 5'd0;
        packed_input_data = 128'd0;
        pack_index = 0;
        for (keep_index = 0; keep_index < 16; keep_index = keep_index + 1) begin
            if (s_axis_tkeep[keep_index]) begin
                packed_input_data[pack_index*8 +: 8] =
                    s_axis_tdata[keep_index*8 +: 8];
                input_length = input_length + 1'b1;
                pack_index = pack_index + 1;
            end
        end
    end

    // Do not write and synchronously read the same full-memory address in one
    // cycle.  One cycle of backpressure at the full boundary gives identical
    // behaviour for inferred block RAM and RTL simulation.
    assign s_axis_tready = (word_count < DEPTH);
    assign byte_data = current_data[7:0];
    assign byte_valid = current_valid;

    always @(posedge clk) begin
        if (rst) begin
            write_ptr <= {PTR_WIDTH{1'b0}};
            read_ptr <= {PTR_WIDTH{1'b0}};
            word_count <= {(PTR_WIDTH+1){1'b0}};
            current_data <= 128'd0;
            current_length <= 5'd0;
            current_valid <= 1'b0;
            byte_count <= {COUNT_WIDTH{1'b0}};
        end else begin
            if (write_word && (input_length != 0)) begin
                data_mem[write_ptr] <= packed_input_data;
                length_mem[write_ptr] <= input_length;
                write_ptr <= write_ptr + 1'b1;
            end

            if (load_word) begin
                current_data <= data_mem[read_ptr];
                current_length <= length_mem[read_ptr];
                current_valid <= 1'b1;
                read_ptr <= read_ptr + 1'b1;
            end else if (pop_byte) begin
                current_data <= {8'd0, current_data[127:8]};
                if (current_length == 5'd1) begin
                    current_length <= 5'd0;
                    current_valid <= 1'b0;
                end else begin
                    current_length <= current_length - 1'b1;
                end
            end

            case ({write_word && (input_length != 0), load_word})
            2'b10: word_count <= word_count + 1'b1;
            2'b01: word_count <= word_count - 1'b1;
            default: word_count <= word_count;
            endcase

            case ({write_word && (input_length != 0), pop_byte})
            2'b10: byte_count <= byte_count + input_length;
            2'b01: byte_count <= byte_count - 1'b1;
            2'b11: byte_count <= byte_count + input_length - 1'b1;
            default: byte_count <= byte_count;
            endcase
        end
    end

endmodule

`default_nettype wire
