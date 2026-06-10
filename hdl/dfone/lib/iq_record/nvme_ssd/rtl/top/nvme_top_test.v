`timescale 1ns / 1ps

module nvme_top_test (
    input  wire                         clk_50,
    output wire                         led,

    output wire                         perstn,
    output wire                         ssd_en,
    input  wire                         pcie_sys_clk_p,
    input  wire                         pcie_sys_clk_n,
    input  wire                         pcie_sys_rst_n,
    output wire [3:0]                   pci_exp_txp,
    output wire [3:0]                   pci_exp_txn,
    input  wire [3:0]                   pci_exp_rxp,
    input  wire [3:0]                   pci_exp_rxn
);
//`define NVME_TOP_TEST_MODE_AXIS
 `define NVME_TOP_TEST_MODE_RADIO
`ifdef NVME_TOP_TEST_MODE_RADIO

localparam [63:0] CAPTURE_LEN_BYTES        = 64'h0000_0000_4000_0000;
localparam [31:0] CAPTURE_START_DELAY_CYCLES = 32'd1024;

localparam [2:0] ST_IDLE      = 3'd0;
localparam [2:0] ST_WAIT_RDY  = 3'd1;
localparam [2:0] ST_DELAY     = 3'd2;
localparam [2:0] ST_START_PLS = 3'd3;
localparam [2:0] ST_RUN       = 3'd4;
localparam [2:0] ST_DONE      = 3'd5;

wire                                led_inner;
wire                                radio_clk;
wire                                radio_rstn;
wire [127:0]                        radio_data;
wire                                radio_ready;
wire                                radio_valid;
wire                                radio_fire;
wire                                admin_done_reg;
wire                                user_clk;
wire                                user_rst_n;
wire                                dma_is_ready;
wire                                dma_axis_tvalid;
wire                                dma_axis_tready;
wire [127:0]                        dma_axis_tdata;
wire [15:0]                         dma_axis_tkeep;
wire                                dma_axis_tlast;
wire                                dma_axis_fire;
wire                                dma_last_w;
wire                                dma_keep_error_w;
wire                                dma_data_error_w;
wire                                dma_last_error_w;

reg  [2:0]                          state;
reg  [31:0]                         start_delay_cnt;
reg                                 capture_start;
reg                                 start_toggle_user;
reg                                 test_done;
reg                                 test_error;
reg                                 dma_data_error;
reg  [63:0]                         dma_byte_count;
reg  [127:0]                        dma_data_cnt;
reg  [63:0]                         radio_byte_count;
reg  [127:0]                        radio_data_cnt;
reg                                 radio_active;
reg  [2:0]                          start_toggle_radio_sync;
reg                                 dma_ready_toggle_user;
reg  [2:0]                          dma_ready_toggle_radio_sync;

wire                                dma_ready_radio_pulse_w;

assign led                  = led_inner;
assign radio_clk            = clk_50;
assign radio_rstn           = pcie_sys_rst_n;
assign radio_data           = radio_data_cnt;
assign radio_valid          = radio_active;
assign radio_fire           = radio_valid && radio_ready;
assign dma_axis_tready      = user_rst_n;
assign dma_axis_fire        = dma_axis_tvalid && dma_axis_tready;
assign dma_last_w           = (dma_byte_count + 64'd16) >= CAPTURE_LEN_BYTES;
assign dma_keep_error_w     = dma_axis_fire && (dma_axis_tkeep != 16'hffff);
assign dma_data_error_w     = dma_axis_fire && (dma_axis_tdata != dma_data_cnt);
assign dma_last_error_w     = dma_axis_fire && (dma_axis_tlast != dma_last_w);
assign dma_ready_radio_pulse_w = dma_ready_toggle_radio_sync[2] ^ dma_ready_toggle_radio_sync[1];

nvme_radio_record u_nvme_radio_record (
    .clk_50                             (clk_50                    ),
    .led                                (led_inner                 ),
    .radio_clk                          (radio_clk                 ),
    .radio_rstn                         (radio_rstn                ),
    .radio_data                         (radio_data                ),
    .radio_ready                        (radio_ready               ),
    .radio_valid                        (radio_valid               ),
    .perstn                             (perstn                    ),
    .ssd_en                             (ssd_en                    ),
    .pcie_sys_clk_p                     (pcie_sys_clk_p            ),
    .pcie_sys_clk_n                     (pcie_sys_clk_n            ),
    .pcie_sys_rst_n                     (pcie_sys_rst_n            ),
    .pci_exp_txp                        (pci_exp_txp               ),
    .pci_exp_txn                        (pci_exp_txn               ),
    .pci_exp_rxp                        (pci_exp_rxp               ),
    .pci_exp_rxn                        (pci_exp_rxn               ),
    .admin_done_reg                     (admin_done_reg            ),
    .user_clk_out                       (user_clk                  ),
    .user_rst_n_out                     (user_rst_n                ),
    .capture_len                        (CAPTURE_LEN_BYTES         ),
    .capture_start                      (capture_start             ),
    .dma_is_ready                       (dma_is_ready              ),
    .dma_done                           (),
    .dma_axis_tvalid                    (dma_axis_tvalid           ),
    .dma_axis_tready                    (dma_axis_tready           ),
    .dma_axis_tdata                     (dma_axis_tdata            ),
    .dma_axis_tkeep                     (dma_axis_tkeep            ),
    .dma_axis_tlast                     (dma_axis_tlast            )
);

always @(posedge user_clk) begin
    if (user_rst_n == 1'b0) begin
        state             <= ST_IDLE;
        start_delay_cnt   <= 32'd0;
        capture_start     <= 1'b0;
        start_toggle_user <= 1'b0;
    end
    else begin
        capture_start <= 1'b0;

        case (state)
            ST_IDLE: begin
                start_delay_cnt <= 32'd0;
                if (admin_done_reg == 1'b1)
                    state <= ST_WAIT_RDY;
                else
                    state <= ST_IDLE;
            end

            ST_WAIT_RDY: begin
                start_delay_cnt <= 32'd0;
                state <= ST_DELAY;
            end

            ST_DELAY: begin
                if (start_delay_cnt >= CAPTURE_START_DELAY_CYCLES)
                    state <= ST_START_PLS;
                else begin
                    start_delay_cnt <= start_delay_cnt + 1'b1;
                    state <= ST_DELAY;
                end
            end

            ST_START_PLS: begin
                capture_start     <= 1'b1;
                start_toggle_user <= ~start_toggle_user;
                state             <= ST_RUN;
            end

            ST_RUN: begin
                if (dma_axis_fire == 1'b1 && dma_axis_tlast == 1'b1)
                    state <= ST_DONE;
                else
                    state <= ST_RUN;
            end

            ST_DONE: begin
                state <= ST_DONE;
            end

            default: begin
                state <= ST_IDLE;
            end
        endcase
    end
end

always @(posedge user_clk) begin
    if (user_rst_n == 1'b0) begin
        dma_ready_toggle_user <= 1'b0;
    end
    else if (capture_start == 1'b1) begin
        dma_ready_toggle_user <= 1'b0;
    end
    else if (dma_is_ready == 1'b1) begin
        dma_ready_toggle_user <= ~dma_ready_toggle_user;
    end
end

always @(posedge radio_clk or negedge radio_rstn) begin
    if (radio_rstn == 1'b0) begin
        start_toggle_radio_sync <= 3'b000;
        dma_ready_toggle_radio_sync <= 3'b000;
    end
    else begin
        start_toggle_radio_sync     <= {start_toggle_radio_sync[1:0], start_toggle_user};
        dma_ready_toggle_radio_sync <= {dma_ready_toggle_radio_sync[1:0], dma_ready_toggle_user};
    end
end

always @(posedge radio_clk or negedge radio_rstn) begin
    if (radio_rstn == 1'b0) begin
        radio_active     <= 1'b0;
        radio_data_cnt   <= 128'd0;
        radio_byte_count <= 64'd0;
    end
    else if (start_toggle_radio_sync[2] ^ start_toggle_radio_sync[1]) begin
        radio_active     <= 1'b1;
        radio_data_cnt   <= 128'd0;
        radio_byte_count <= 64'd0;
    end
    else if (dma_ready_radio_pulse_w == 1'b1) begin
        radio_active <= 1'b0;
    end
    else if (radio_fire == 1'b1) begin
        radio_data_cnt   <= radio_data_cnt + 128'd1;
        radio_byte_count <= radio_byte_count + 64'd16;
    end
end

always @(posedge user_clk) begin
    if (user_rst_n == 1'b0) begin
        dma_data_cnt   <= 128'd0;
        dma_byte_count <= 64'd0;
        dma_data_error <= 1'b0;
    end
    else if (capture_start == 1'b1) begin
        dma_data_cnt   <= 128'd0;
        dma_byte_count <= 64'd0;
        dma_data_error <= 1'b0;
    end
    else if (dma_axis_fire == 1'b1) begin
        dma_data_cnt   <= dma_data_cnt + 128'd1;
        dma_byte_count <= dma_byte_count + 64'd16;

        if ( dma_data_error_w == 1'b1 )
            dma_data_error <= 1'b1;
    end
end

always @(posedge user_clk) begin
    if (user_rst_n == 1'b0) begin
        test_done  <= 1'b0;
        test_error <= 1'b0;
    end
    else begin
        if (dma_data_error == 1'b1)
            test_error <= 1'b1;

        if (dma_axis_fire == 1'b1 && dma_axis_tlast == 1'b1) begin
            test_done <= 1'b1;

            if ((dma_byte_count + 64'd16) != CAPTURE_LEN_BYTES)
                test_error <= 1'b1;
        end
    end
end

wire [138:0] probe0;
ila_1 ila_tx (
    .clk   (user_clk),
    .probe0(probe0)
);

assign probe0 = {
    state,
    admin_done_reg,
    dma_is_ready,
    capture_start,
    radio_valid,
    radio_ready,
    radio_fire,
    radio_byte_count[31:0],
    dma_axis_tvalid,
    dma_axis_tready,
    dma_axis_tlast,
    dma_axis_tkeep,
    dma_axis_tdata[7:0],
    dma_byte_count[31:0],
    dma_keep_error_w,
    dma_data_error_w,
    dma_last_error_w,
    dma_data_error,
    dma_is_ready,
    test_done,
    test_error
};
`else
localparam [63:0] TEST_START_LBA = 64'd0;
localparam [31:0] TEST_BYTE_LEN  = 32'h4000_0000;
localparam [63:0] TEST_RD_BUF_BASE = 64'h0000_0003_0000_0000;
localparam [63:0] TEST_WR_BUF_BASE = 64'h0000_0002_0000_0000;
localparam [31:0] RD_START_DELAY_CYCLES = 32'd1024;

localparam [2:0] ST_IDLE     = 3'd0;
localparam [2:0] ST_WR_PLS   = 3'd1;
localparam [2:0] ST_WR_WAIT  = 3'd2;
localparam [2:0] ST_RD_DELAY = 3'd3;
localparam [2:0] ST_RD_PLS   = 3'd4;
localparam [2:0] ST_RD_WAIT  = 3'd5;
localparam [2:0] ST_DONE     = 3'd6;

reg  [2:0]                          state;
reg                                 wr_start;
reg                                 rd_start;
reg  [255:0]                        tx_data_cnt;
reg  [255:0]                        rx_data_cnt;
reg  [63:0]                         tx_byte_count;
reg  [63:0]                         rx_byte_count;
reg  [31:0]                         rd_start_delay_cnt;
reg                                 admin_done;
reg                                 wr_measure_active;
reg  [63:0]                         wr_measure_cycle_count;
reg                                 rd_measure_active;
reg  [63:0]                         rd_measure_cycle_count;
reg                                 test_done;
reg                                 test_error;
reg                                 rx_data_error;
reg                                 rd_done_latched = 1'b0;
reg  [1:0]                          led_enable_sync = 2'b00;

wire                                led_inner;
wire                                user_clk;
wire                                user_rst_n;
wire                                admin_done_w;
wire                                rd_busy;
wire                                rd_done;
wire                                rd_error;
wire                                wr_busy;
wire                                wr_done;
wire                                wr_error;
wire                                tx_axis_tvalid;
wire                                tx_axis_tready;
wire [255:0]                        tx_axis_tdata;
wire [31:0]                         tx_axis_tkeep;
wire                                tx_axis_tlast;
wire                                rx_axis_tvalid;
wire                                rx_axis_tready;
wire [255:0]                        rx_axis_tdata;
wire [31:0]                         rx_axis_tkeep;
wire                                rx_axis_tlast;
wire                                tx_axis_fire;
wire                                rx_axis_fire;
wire                                tx_last_w;
wire                                rx_last_w;
wire                                rx_keep_error_w;
wire                                rx_data_error_w;
wire                                rx_last_error_w;

assign tx_axis_tvalid  = (state == ST_WR_WAIT) && (tx_byte_count < {32'd0, TEST_BYTE_LEN});
assign tx_axis_tdata   = tx_data_cnt;
assign tx_axis_tkeep   = 32'hffff_ffff;
assign tx_last_w       = (tx_byte_count + 64'd32) >= {32'd0, TEST_BYTE_LEN};
assign tx_axis_tlast   = tx_axis_tvalid && tx_last_w;
assign rx_axis_tready  = (state == ST_RD_WAIT);
assign tx_axis_fire    = tx_axis_tvalid && tx_axis_tready;
assign rx_axis_fire    = rx_axis_tvalid && rx_axis_tready;
assign rx_last_w       = (rx_byte_count + 64'd32) >= {32'd0, TEST_BYTE_LEN};
assign rx_keep_error_w = rx_axis_fire && (rx_axis_tkeep != 32'hffff_ffff);
assign rx_data_error_w = rx_axis_fire && (rx_axis_tdata != rx_data_cnt);
assign rx_last_error_w = rx_axis_fire && (rx_axis_tlast != rx_last_w);
assign led             = led_enable_sync[1] ? led_inner : 1'b0;

nvme_top u_nvme_top (
    .clk_50                             (clk_50                    ),
    .led                                (led_inner                 ),
    .perstn                             (perstn                    ),
    .ssd_en                             (ssd_en                    ),
    .pcie_sys_clk_p                     (pcie_sys_clk_p            ),
    .pcie_sys_clk_n                     (pcie_sys_clk_n            ),
    .pcie_sys_rst_n                     (pcie_sys_rst_n            ),
    .pci_exp_txp                        (pci_exp_txp               ),
    .pci_exp_txn                        (pci_exp_txn               ),
    .pci_exp_rxp                        (pci_exp_rxp               ),
    .pci_exp_rxn                        (pci_exp_rxn               ),
    .rd_start                           (rd_start                  ),
    .rd_start_lba                       (TEST_START_LBA            ),
    .rd_byte_len                        (TEST_BYTE_LEN             ),
    .rd_buf_base                        (TEST_RD_BUF_BASE          ),
    .rd_busy                            (rd_busy                   ),
    .rd_done                            (rd_done                   ),
    .rd_error                           (rd_error                  ),
    .wr_start                           (wr_start                  ),
    .wr_start_lba                       (TEST_START_LBA            ),
    .wr_byte_len                        (TEST_BYTE_LEN             ),
    .wr_buf_base                        (TEST_WR_BUF_BASE          ),
    .wr_cmd_data_ready                  (1'b1                      ),
    .wr_busy                            (wr_busy                   ),
    .wr_done                            (wr_done                   ),
    .wr_error                           (wr_error                  ),
    .admin_done_reg                     (admin_done_w              ),
    .user_clk_out                       (user_clk                  ),
    .user_rst_n_out                     (user_rst_n                ),
    .user_lnk_up_out                    (),
    .user_reset_out                     (),
    .tx_axis_tvalid                     (tx_axis_tvalid            ),
    .tx_axis_tready                     (tx_axis_tready            ),
    .tx_axis_tdata                      (tx_axis_tdata             ),
    .tx_axis_tkeep                      (tx_axis_tkeep             ),
    .tx_axis_tlast                      (tx_axis_tlast             ),
    .rx_axis_tvalid                     (rx_axis_tvalid            ),
    .rx_axis_tready                     (rx_axis_tready            ),
    .rx_axis_tdata                      (rx_axis_tdata             ),
    .rx_axis_tkeep                      (rx_axis_tkeep             ),
    .rx_axis_tlast                      (rx_axis_tlast             )
);

always @(posedge user_clk) begin
    if (user_rst_n == 1'b0) begin
        rd_done_latched <= 1'b0;
    end
    else if (rd_done == 1'b1) begin
        rd_done_latched <= 1'b1;
    end
end

always @(posedge clk_50 or negedge pcie_sys_rst_n) begin
    if (pcie_sys_rst_n == 1'b0) begin
        led_enable_sync <= 2'b00;
    end
    else begin
        led_enable_sync <= {led_enable_sync[0], rd_done_latched};
    end
end

always @(posedge user_clk) begin
    if (user_rst_n == 1'b0) begin
        state <= ST_IDLE;
    end
    else begin
        case (state)
            ST_IDLE: begin
                if (admin_done_w == 1'b1)
                    state <= ST_WR_PLS;
                else
                    state <= ST_IDLE;
            end

            ST_WR_PLS: begin
                state <= ST_WR_WAIT;
            end

            ST_WR_WAIT: begin
                if (wr_done == 1'b1)
                    state <= ST_RD_DELAY;
                else if (wr_error == 1'b1)
                    state <= ST_DONE;
                else
                    state <= ST_WR_WAIT;
            end

            ST_RD_DELAY: begin
                if (rd_start_delay_cnt >= RD_START_DELAY_CYCLES)
                    state <= ST_RD_PLS;
                else
                    state <= ST_RD_DELAY;
            end

            ST_RD_PLS: begin
                state <= ST_RD_WAIT;
            end

            ST_RD_WAIT: begin
                if (rd_done == 1'b1 || rd_error == 1'b1)
                    state <= ST_DONE;
                else
                    state <= ST_RD_WAIT;
            end

            ST_DONE: begin
                state <= ST_DONE;
            end

            default: begin
                state <= ST_IDLE;
            end
        endcase
    end
end

always @(posedge user_clk) begin
    if (user_rst_n == 1'b0) begin
        rd_start_delay_cnt <= 32'd0;
    end
    else if (state == ST_WR_WAIT && wr_done == 1'b1) begin
        rd_start_delay_cnt <= 32'd0;
    end
    else if (state == ST_RD_DELAY) begin
        rd_start_delay_cnt <= rd_start_delay_cnt + 1'b1;
    end
    else begin
        rd_start_delay_cnt <= 32'd0;
    end
end

always @(posedge user_clk) begin
    if (user_rst_n == 1'b0) begin
        wr_start <= 1'b0;
        rd_start <= 1'b0;
    end
    else begin
        wr_start <= (state == ST_WR_PLS);
        rd_start <= (state == ST_RD_PLS);
    end
end

always @(posedge user_clk) begin
    if (user_rst_n == 1'b0) begin
        admin_done <= 1'b0;
    end
    else begin
        admin_done <= admin_done_w;
    end
end

always @(posedge user_clk) begin
    if (user_rst_n == 1'b0) begin
        wr_measure_active      <= 1'b0;
        wr_measure_cycle_count <= 64'd0;
    end
    else if (wr_start == 1'b1) begin
        wr_measure_active      <= 1'b1;
        wr_measure_cycle_count <= 64'd0;
    end
    else if (wr_measure_active == 1'b1 && (wr_done == 1'b1 || wr_error == 1'b1)) begin
        wr_measure_active <= 1'b0;
    end
    else if (wr_measure_active == 1'b1) begin
        wr_measure_cycle_count <= wr_measure_cycle_count + 1'b1;
    end
end

always @(posedge user_clk) begin
    if (user_rst_n == 1'b0) begin
        rd_measure_active      <= 1'b0;
        rd_measure_cycle_count <= 64'd0;
    end
    else if (rd_start == 1'b1) begin
        rd_measure_active      <= 1'b1;
        rd_measure_cycle_count <= 64'd0;
    end
    else if (rd_measure_active == 1'b1 && (rd_done == 1'b1 || rd_error == 1'b1)) begin
        rd_measure_active <= 1'b0;
    end
    else if (rd_measure_active == 1'b1) begin
        rd_measure_cycle_count <= rd_measure_cycle_count + 1'b1;
    end
end

always @(posedge user_clk) begin
    if (user_rst_n == 1'b0) begin
        tx_data_cnt   <= 256'd0;
        tx_byte_count <= 64'd0;
    end
    else if (wr_start == 1'b1) begin
        tx_data_cnt   <= 256'd0;
        tx_byte_count <= 64'd0;
    end
    else if (tx_axis_fire == 1'b1) begin
        tx_data_cnt   <= tx_data_cnt + 1'b1;
        tx_byte_count <= tx_byte_count + 64'd32;
    end
end

always @(posedge user_clk) begin
    if (user_rst_n == 1'b0) begin
        rx_data_cnt   <= 256'd0;
        rx_byte_count <= 64'd0;
        rx_data_error <= 1'b0;
    end
    else if (rd_start == 1'b1) begin
        rx_data_cnt   <= 256'd0;
        rx_byte_count <= 64'd0;
        rx_data_error <= 1'b0;
    end
    else if (rx_axis_fire == 1'b1) begin
        rx_data_cnt   <= rx_data_cnt + 1'b1;
        rx_byte_count <= rx_byte_count + 64'd32;

        if ( rx_data_error_w == 1'b1 )
            rx_data_error <= 1'b1;
    end
end

always @(posedge user_clk) begin
    if (user_rst_n == 1'b0) begin
        test_done  <= 1'b0;
        test_error <= 1'b0;
    end
    else begin
        if (wr_error == 1'b1 || rd_error == 1'b1 || rx_data_error == 1'b1)
            test_error <= 1'b1;

        if (state == ST_DONE) begin
            test_done <= 1'b1;

            if (wr_error == 1'b0 && rx_byte_count != {32'd0, TEST_BYTE_LEN})
                test_error <= 1'b1;
        end
    end
end

wire [138:0] probe0;
ila_1 ila_tx (
    .clk   (user_clk),
    .probe0(probe0)
);

assign probe0 = {
    wr_start,
    rd_start,
    admin_done,
    rd_measure_cycle_count,
    wr_measure_cycle_count,
    rx_data_error,
    rd_done,
    rd_error,
    wr_done,
    wr_error,
    test_done,
    test_error
};

`endif
endmodule
