`timescale 1ns / 1ps
`default_nettype none

// Sequencing layer between control registers, the XDMA byte buffer, and the
// low-level SPI Flash controller.
module update_handler (
    input  wire        clk,
    input  wire        rst,
    input  wire        flash_update_mode,
    input  wire [13:0] flash_buffer_count,

    input  wire [31:0] erase_block_base_addr,
    input  wire [31:0] erase_block_num,
    input  wire        erase_start,
    input  wire        spi_block_erase_done,
    output reg         erase_done,

    input  wire [31:0] update_base_addr,
    input  wire        update_start,
    input  wire        update_stop,
    input  wire        update_4k_ack,
    input  wire        spi_pp256_done,
    input  wire        spi_controller_ready,
    output reg         update_4k_done,

    output reg         spi_sector_erase_start,
    output reg  [31:0] spi_block_erase_addr,
    output reg         spi_page_program_start,
    output reg  [31:0] spi_sector_pp_addr,
    output wire        busy
);

    localparam [2:0] IDLE          = 3'd0;
    localparam [2:0] ERASE_ISSUE   = 3'd1;
    localparam [2:0] ERASE_WAIT    = 3'd2;
    localparam [2:0] PROGRAM_WAIT  = 3'd3;
    localparam [2:0] PROGRAM_ISSUE = 3'd4;
    localparam [2:0] PROGRAM_BUSY  = 3'd5;

    localparam [13:0] PAGE_BYTES = 14'd256;
    localparam [31:0] BLOCK_BYTES = 32'd65536;

    reg [2:0] state;
    reg [31:0] erased_blocks;
    reg [4:0] pages_in_4k;
    reg stop_pending;

    assign busy = (state != IDLE);

    always @(posedge clk) begin
        if (rst || !flash_update_mode) begin
            state <= IDLE;
            erased_blocks <= 32'd0;
            pages_in_4k <= 5'd0;
            stop_pending <= 1'b0;
            erase_done <= 1'b0;
            update_4k_done <= 1'b0;
            spi_sector_erase_start <= 1'b0;
            spi_block_erase_addr <= 32'd0;
            spi_page_program_start <= 1'b0;
            spi_sector_pp_addr <= 32'd0;
        end else begin
            spi_sector_erase_start <= 1'b0;
            spi_page_program_start <= 1'b0;

            if (update_4k_ack)
                update_4k_done <= 1'b0;
            if (update_stop)
                stop_pending <= 1'b1;

            case (state)
            IDLE: begin
                stop_pending <= 1'b0;
                if (erase_start && (erase_block_num != 0)) begin
                    erase_done <= 1'b0;
                    erased_blocks <= 32'd0;
                    spi_block_erase_addr <= erase_block_base_addr;
                    state <= ERASE_ISSUE;
                end else if (update_start) begin
                    pages_in_4k <= 5'd0;
                    update_4k_done <= 1'b0;
                    spi_sector_pp_addr <= update_base_addr;
                    state <= PROGRAM_WAIT;
                end
            end

            ERASE_ISSUE: begin
                if (spi_controller_ready) begin
                    spi_sector_erase_start <= 1'b1;
                    state <= ERASE_WAIT;
                end
            end

            ERASE_WAIT: begin
                if (spi_block_erase_done) begin
                    if (erased_blocks + 1'b1 >= erase_block_num) begin
                        erase_done <= 1'b1;
                        state <= IDLE;
                    end else begin
                        erased_blocks <= erased_blocks + 1'b1;
                        spi_block_erase_addr <=
                            spi_block_erase_addr + BLOCK_BYTES;
                        state <= ERASE_ISSUE;
                    end
                end
            end

            PROGRAM_WAIT: begin
                if (stop_pending || update_stop) begin
                    state <= IDLE;
                end else if (!update_4k_done &&
                             (flash_buffer_count >= PAGE_BYTES)) begin
                    state <= PROGRAM_ISSUE;
                end
            end

            PROGRAM_ISSUE: begin
                if (spi_controller_ready) begin
                    spi_page_program_start <= 1'b1;
                    state <= PROGRAM_BUSY;
                end
            end

            PROGRAM_BUSY: begin
                if (spi_pp256_done) begin
                    spi_sector_pp_addr <= spi_sector_pp_addr + PAGE_BYTES;
                    if (pages_in_4k == 5'd15) begin
                        pages_in_4k <= 5'd0;
                        update_4k_done <= 1'b1;
                    end else begin
                        pages_in_4k <= pages_in_4k + 1'b1;
                    end
                    state <= PROGRAM_WAIT;
                end
            end

            default: state <= IDLE;
            endcase
        end
    end

endmodule

`default_nettype wire
