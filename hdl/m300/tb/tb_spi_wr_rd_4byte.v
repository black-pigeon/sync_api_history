`timescale 1ns / 1ps
`default_nettype none

module tb_spi_wr_rd_4byte;
    reg         clk = 1'b0;
    reg         rst = 1'b1;
    reg         cmd_start = 1'b0;
    reg [7:0]   cmd = 8'd0;
    reg [31:0]  cmd_addr = 32'd0;
    reg [7:0]   wr_data = 8'h5a;
    reg [31:0]  wr_len = 32'd1;
    wire        wr_data_pop;
    wire        wr_done;
    wire [7:0]  rd_data;
    reg [31:0]  rd_len = 32'd1;
    wire        rd_data_valid;
    wire        rd_done;
    wire        spi_clk;
    wire        spi_cs_n;
    wire        spi_mosi;
    reg         spi_miso = 1'b0;
    reg [7:0]   captured [0:15];
    reg [7:0]   shift = 8'd0;
    integer     bit_count = 0;
    integer     byte_count = 0;
    integer     errors = 0;

    spi_wr_rd #(.FLASH_ADDR_BYTES(4)) dut (
        .clk(clk), .rst(rst), .cmd_start(cmd_start), .cmd(cmd),
        .cmd_addr(cmd_addr), .wr_data(wr_data), .wr_len(wr_len),
        .wr_data_pop(wr_data_pop), .wr_done(wr_done),
        .rd_data(rd_data), .rd_len(rd_len),
        .rd_data_valid(rd_data_valid), .rd_done(rd_done),
        .spi_clk(spi_clk), .spi_cs_n(spi_cs_n),
        .spi_mosi(spi_mosi), .spi_miso(spi_miso)
    );

    always #5 clk = ~clk;

    always @(negedge spi_cs_n) begin
        bit_count = 0;
        byte_count = 0;
        shift = 8'd0;
    end

    always @(posedge spi_clk) begin
        shift = {shift[6:0], spi_mosi};
        bit_count = bit_count + 1;
        if (bit_count == 8) begin
            captured[byte_count] = shift;
            byte_count = byte_count + 1;
            bit_count = 0;
        end
    end

    task issue;
        input [7:0] command;
        input [31:0] address;
        begin
            @(negedge clk);
            cmd = command;
            cmd_addr = address;
            cmd_start = 1'b1;
            @(negedge clk);
            cmd_start = 1'b0;
            @(negedge spi_cs_n);
            @(posedge spi_cs_n);
            #1;
        end
    endtask

    task expect_byte;
        input integer index;
        input [7:0] expected;
        begin
            if (captured[index] !== expected) begin
                $display("FAIL byte[%0d] expected=%02x actual=%02x",
                         index, expected, captured[index]);
                errors = errors + 1;
            end
        end
    endtask

    initial begin
        repeat (3) @(posedge clk);
        @(negedge clk); rst = 1'b0;

        issue(8'hb7, 32'd0);
        if (byte_count != 1) errors = errors + 1;
        expect_byte(0, 8'hb7);

        issue(8'he9, 32'd0);
        if (byte_count != 1) errors = errors + 1;
        expect_byte(0, 8'he9);

        issue(8'hd8, 32'h12ab_cdef);
        if (byte_count != 5) errors = errors + 1;
        expect_byte(0, 8'hd8);
        expect_byte(1, 8'h12);
        expect_byte(2, 8'hab);
        expect_byte(3, 8'hcd);
        expect_byte(4, 8'hef);

        issue(8'h03, 32'h89ab_cdef);
        if (byte_count != 6) errors = errors + 1;
        expect_byte(0, 8'h03);
        expect_byte(1, 8'h89);
        expect_byte(2, 8'hab);
        expect_byte(3, 8'hcd);
        expect_byte(4, 8'hef);

        if (errors == 0)
            $display("PASS tb_spi_wr_rd_4byte");
        else
            $fatal(1, "tb_spi_wr_rd_4byte: %0d errors", errors);
        $finish;
    end
endmodule

`default_nettype wire
