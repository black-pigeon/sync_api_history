`timescale 1ns / 1ps

module fnic_ctrl_regs #(
    parameter integer BUS_CLK_HZ = 125000000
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
    input  wire [7:0]   cmd_flags,
    input  wire [7:0]   cmd_target,
    input  wire [31:0]  cmd_arg0,
    input  wire [31:0]  cmd_arg1,
    input  wire [31:0]  cmd_arg2,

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

    output reg          rx_enable,
    output reg          rx_restart,
    output reg  [23:0]  rx_packet_bytes,
    output reg  [7:0]   rx_sid,
    output reg  [1:0]   rx_source_sel,
    output reg  [63:0]  timestamp_counter,
    output reg  [31:0]  gpio_out,
    output reg  [31:0]  gpio_oe,
    input  wire [31:0]  gpio_in,

    output reg          multiboot_start,
    output reg  [31:0]  multiboot_addr,
    input  wire         multiboot_busy,

    output reg          flash_update_mode,
    output reg  [31:0]  flash_erase_addr,
    output reg  [31:0]  flash_erase_count,
    output reg          flash_erase_start,
    output reg  [31:0]  flash_program_addr,
    output reg          flash_program_start,
    output reg          flash_program_stop,
    output reg          flash_update_4k_ack,
    output reg  [31:0]  flash_read_addr,
    output reg  [31:0]  flash_read_bytes,
    output reg          flash_read_start,
    input  wire         flash_busy,
    input  wire         flash_erase_done,
    input  wire         flash_update_4k_done,
    input  wire         flash_read_done,
    input  wire         flash_read_overflow,
    input  wire [13:0]  flash_fifo_level,
    input  wire [15:0]  flash_debug_status,

    input  wire [31:0]  aurora_status,
    input  wire [31:0]  xdma_status,
    input  wire [15:0]  rx_fifo_wr_level,
    input  wire [15:0]  rx_fifo_rd_level,
    input  wire [31:0]  aurora_rx_frames,
    input  wire [31:0]  aurora_rx_drops,
    input  wire [31:0]  aurora_rx_overflows,
    input  wire [31:0]  aurora_rx_seq_jumps,
    input  wire [31:0]  xdma_rx_frames,
    input  wire [31:0]  xdma_rx_backpressure
    );

    localparam STATUS_OK      = 16'h0000;
    localparam STATUS_BAD_CMD = 16'h0003;
    localparam STATUS_BAD_SID = 16'h0004;

    localparam CMD_NOP            = 16'h0000;
    localparam CMD_GET_VERSION    = 16'h0001;
    localparam CMD_WRITE_REG      = 16'h0002;
    localparam CMD_READ_REG       = 16'h0003;
    localparam CMD_DISCOVER       = 16'h0004;
    localparam CMD_GET_STATUS     = 16'h0010;
    localparam CMD_CLEAR_COUNTERS = 16'h0040;
    localparam CMD_GET_COUNTER    = 16'h0041;

    localparam TARGET_FNIC_GLOBAL = 8'h00;
    localparam TARGET_FNIC_RX     = 8'h01;
    localparam TARGET_FNIC_TX     = 8'h02;
    localparam TARGET_FNIC_AURORA = 8'h03;

    localparam REG_VERSION         = 32'h0001_0000;
    localparam REG_BUILD_ID        = 32'h0001_0008;
    localparam REG_TIMESTAMP       = 32'h0001_0010;
    localparam REG_RX_PACKET_BYTES = 32'h0001_0018;
    localparam REG_TX_PACKET_BYTES = 32'h0001_0020;
    localparam REG_STREAM_ENABLE   = 32'h0001_0028;
    localparam REG_GPIO_OUT        = 32'h0001_0040;
    localparam REG_GPIO_OE         = 32'h0001_0048;
    localparam REG_GPIO_IN         = 32'h0001_0050;
    localparam REG_RX_SOURCE_SEL   = 32'h0001_0060;
    localparam REG_DEVICE_MAGIC    = 32'h0001_0068;
    localparam REG_PRODUCT_ID      = 32'h0001_0070;
    localparam REG_DISCOVERY_PROTOCOL = 32'h0001_0078;
    localparam REG_CAPABILITIES    = 32'h0001_0080;
    localparam REG_MULTIBOOT_ADDR  = 32'h0001_0088;
    localparam REG_MULTIBOOT_CTRL  = 32'h0001_0090;
    localparam REG_MULTIBOOT_STATUS = 32'h0001_0098;
    localparam REG_FLASH_MODE      = 32'h0001_00a0;
    localparam REG_FLASH_ERASE_ADDR = 32'h0001_00a8;
    localparam REG_FLASH_ERASE_COUNT = 32'h0001_00b0;
    localparam REG_FLASH_PROGRAM_ADDR = 32'h0001_00b8;
    localparam REG_FLASH_COMMAND   = 32'h0001_00c0;
    localparam REG_FLASH_STATUS    = 32'h0001_00c8;
    localparam REG_FLASH_FIFO_LEVEL = 32'h0001_00d0;
    localparam REG_FLASH_READ_ADDR = 32'h0001_00d8;
    localparam REG_FLASH_READ_BYTES = 32'h0001_00e0;
    localparam REG_AURORA_STATUS   = 32'h0002_0000;
    localparam REG_AURORA_RX_FRAMES = 32'h0002_0010;
    localparam REG_AURORA_RX_DROPS  = 32'h0002_0018;
    localparam REG_AURORA_RX_OVERFLOWS = 32'h0002_0020;
    localparam REG_AURORA_RX_SEQ_JUMPS = 32'h0002_0028;
    localparam REG_RX_FIFO_LEVELS   = 32'h0002_0030;
    localparam REG_XDMA_STATUS     = 32'h0003_0000;
    localparam REG_XDMA_RX_FRAMES  = 32'h0003_0010;
    localparam REG_XDMA_RX_BACKPRESSURE = 32'h0003_0018;

    localparam VERSION_VALUE = 32'h0001_0000;
    localparam BUILD_ID_VALUE = 32'h2026_0519;
    localparam DEVICE_MAGIC_VALUE = 32'h4951_5458; // "IQTX"
    localparam PRODUCT_ID_VALUE = 32'h4d33_3030; // "M300"
    localparam DISCOVERY_PROTOCOL_VALUE = 32'h0000_0001;
    localparam CAPABILITIES_VALUE = 32'h0000_007f;
    localparam DISCOVERY_INFO_VALUE = 32'h0001_007f;
    localparam MULTIBOOT_UNLOCK = 32'h4d42_4f54; // "MBOT"
    localparam FLASH_MODE_ENABLE = 32'h4655_5044; // "FUPD"
    localparam FLASH_CMD_ERASE   = 32'h4552_4153; // "ERAS"
    localparam FLASH_CMD_PROGRAM = 32'h5052_4f47; // "PROG"
    localparam FLASH_CMD_STOP    = 32'h5354_4f50; // "STOP"
    localparam FLASH_CMD_ACK4K   = 32'h4143_4b34; // "ACK4"
    localparam FLASH_CMD_READ    = 32'h5245_4144; // "READ"
    // The MX25L25645G is 32 MiB, but the verified HXL command path uses
    // three-byte addresses.  Restrict online access to the lower 16 MiB so
    // an out-of-range request can never wrap around into the boot image.
    localparam [32:0] FLASH_ONLINE_BYTES = 33'h0100_0000;
    localparam [31:0] FLASH_IMAGE_BASE = 32'h0000_0000;
    // The single image is loaded directly from address zero.
    localparam DEFAULT_MULTIBOOT_ADDR = 32'h0000_0000;
    localparam DISCOVERY_COOKIE = 32'h4453_4356; // "DSCV"
    localparam [63:0] DISCOVERY_NONCE_XOR = 64'h4951_5458_4d33_3030;
    localparam [7:0] DISCOVERY_FLAGS = 8'ha5;
    localparam DEFAULT_RX_PACKET_BYTES = 24'd17024;
    localparam DEFAULT_GPIO_OUT = 32'h0000_0001;
    localparam DEFAULT_GPIO_OE  = 32'h0000_01ff;

    reg [23:0] tx_packet_bytes;
    reg [63:0] command_count;
    reg [63:0] error_count;
    reg [63:0] bad_target_count;
    reg [15:0] rx_restart_countdown;
    reg        multiboot_pending;
    reg [31:0] multiboot_delay_count;

    localparam [15:0] RX_RESTART_CYCLES = 16'd4096;
    localparam [31:0] MULTIBOOT_DELAY_CYCLES = BUS_CLK_HZ;

    wire cmd_fire;
    wire target_ok;
    wire [63:0] write_value64;

    assign cmd_ready = ~resp_valid | resp_ready;
    assign cmd_fire = cmd_valid & cmd_ready;
    assign write_value64 = {cmd_arg2, cmd_arg1};
    assign target_ok = (cmd_target == TARGET_FNIC_GLOBAL) ||
                       (cmd_target == TARGET_FNIC_RX) ||
                       (cmd_target == TARGET_FNIC_TX) ||
                       (cmd_target == TARGET_FNIC_AURORA);

    function [63:0] read_reg64;
        input [31:0] addr;
        begin
            case (addr)
            REG_VERSION:         read_reg64 = {32'd0, VERSION_VALUE};
            REG_BUILD_ID:        read_reg64 = {32'd0, BUILD_ID_VALUE};
            REG_TIMESTAMP:       read_reg64 = timestamp_counter;
            REG_RX_PACKET_BYTES: read_reg64 = {40'd0, rx_packet_bytes};
            REG_TX_PACKET_BYTES: read_reg64 = {40'd0, tx_packet_bytes};
            REG_STREAM_ENABLE:   read_reg64 = {62'd0, 1'b0, rx_enable};
            REG_GPIO_OUT:        read_reg64 = {32'd0, gpio_out};
            REG_GPIO_OE:         read_reg64 = {32'd0, gpio_oe};
            REG_GPIO_IN:         read_reg64 = {32'd0, gpio_in};
            REG_RX_SOURCE_SEL:    read_reg64 = {62'd0, rx_source_sel};
            REG_DEVICE_MAGIC:     read_reg64 = {32'd0, DEVICE_MAGIC_VALUE};
            REG_PRODUCT_ID:       read_reg64 = {32'd0, PRODUCT_ID_VALUE};
            REG_DISCOVERY_PROTOCOL: read_reg64 = {32'd0, DISCOVERY_PROTOCOL_VALUE};
            REG_CAPABILITIES:     read_reg64 = {32'd0, CAPABILITIES_VALUE};
            REG_MULTIBOOT_ADDR:   read_reg64 = {32'd0, multiboot_addr};
            REG_MULTIBOOT_CTRL:   read_reg64 = 64'd0;
            REG_MULTIBOOT_STATUS: read_reg64 = {62'd0, multiboot_pending,
                                                 multiboot_busy};
            REG_FLASH_MODE:      read_reg64 = {63'd0, flash_update_mode};
            REG_FLASH_ERASE_ADDR: read_reg64 = {32'd0, flash_erase_addr};
            REG_FLASH_ERASE_COUNT: read_reg64 = {32'd0, flash_erase_count};
            REG_FLASH_PROGRAM_ADDR: read_reg64 = {32'd0, flash_program_addr};
            REG_FLASH_COMMAND:   read_reg64 = 64'd0;
            REG_FLASH_STATUS:    read_reg64 = {32'd0, flash_debug_status,
                                                10'd0, flash_read_overflow,
                                                flash_read_done, flash_update_4k_done,
                                                flash_erase_done, flash_busy,
                                                flash_update_mode};
            REG_FLASH_FIFO_LEVEL: read_reg64 = {50'd0, flash_fifo_level};
            REG_FLASH_READ_ADDR: read_reg64 = {32'd0, flash_read_addr};
            REG_FLASH_READ_BYTES: read_reg64 = {32'd0, flash_read_bytes};
            REG_AURORA_STATUS:   read_reg64 = {32'd0, aurora_status};
            REG_AURORA_RX_FRAMES: read_reg64 = {32'd0, aurora_rx_frames};
            REG_AURORA_RX_DROPS: read_reg64 = {32'd0, aurora_rx_drops};
            REG_AURORA_RX_OVERFLOWS: read_reg64 = {32'd0, aurora_rx_overflows};
            REG_AURORA_RX_SEQ_JUMPS: read_reg64 = {32'd0, aurora_rx_seq_jumps};
            REG_RX_FIFO_LEVELS:   read_reg64 = {32'd0, rx_fifo_wr_level, rx_fifo_rd_level};
            REG_XDMA_STATUS:     read_reg64 = {32'd0, xdma_status};
            REG_XDMA_RX_FRAMES:  read_reg64 = {32'd0, xdma_rx_frames};
            REG_XDMA_RX_BACKPRESSURE: read_reg64 = {32'd0, xdma_rx_backpressure};
            default:             read_reg64 = 64'd0;
            endcase
        end
    endfunction

    function [31:0] read_reg_low32;
        input [31:0] addr;
        begin
            case (addr)
            REG_VERSION:         read_reg_low32 = VERSION_VALUE;
            REG_BUILD_ID:        read_reg_low32 = BUILD_ID_VALUE;
            REG_TIMESTAMP:       read_reg_low32 = timestamp_counter[31:0];
            REG_RX_PACKET_BYTES: read_reg_low32 = {8'd0, rx_packet_bytes};
            REG_TX_PACKET_BYTES: read_reg_low32 = {8'd0, tx_packet_bytes};
            REG_STREAM_ENABLE:   read_reg_low32 = {30'd0, 1'b0, rx_enable};
            REG_GPIO_OUT:        read_reg_low32 = gpio_out;
            REG_GPIO_OE:         read_reg_low32 = gpio_oe;
            REG_GPIO_IN:         read_reg_low32 = gpio_in;
            REG_RX_SOURCE_SEL:    read_reg_low32 = {30'd0, rx_source_sel};
            REG_DEVICE_MAGIC:     read_reg_low32 = DEVICE_MAGIC_VALUE;
            REG_PRODUCT_ID:       read_reg_low32 = PRODUCT_ID_VALUE;
            REG_DISCOVERY_PROTOCOL: read_reg_low32 = DISCOVERY_PROTOCOL_VALUE;
            REG_CAPABILITIES:     read_reg_low32 = CAPABILITIES_VALUE;
            REG_MULTIBOOT_ADDR:   read_reg_low32 = multiboot_addr;
            REG_MULTIBOOT_CTRL:   read_reg_low32 = 32'd0;
            REG_MULTIBOOT_STATUS: read_reg_low32 = {30'd0, multiboot_pending,
                                                     multiboot_busy};
            REG_FLASH_MODE:      read_reg_low32 = {31'd0, flash_update_mode};
            REG_FLASH_ERASE_ADDR: read_reg_low32 = flash_erase_addr;
            REG_FLASH_ERASE_COUNT: read_reg_low32 = flash_erase_count;
            REG_FLASH_PROGRAM_ADDR: read_reg_low32 = flash_program_addr;
            REG_FLASH_COMMAND:   read_reg_low32 = 32'd0;
            REG_FLASH_STATUS:    read_reg_low32 = {flash_debug_status, 10'd0,
                                                    flash_read_overflow,
                                                    flash_read_done,
                                                    flash_update_4k_done,
                                                    flash_erase_done, flash_busy,
                                                    flash_update_mode};
            REG_FLASH_FIFO_LEVEL: read_reg_low32 = {18'd0, flash_fifo_level};
            REG_FLASH_READ_ADDR: read_reg_low32 = flash_read_addr;
            REG_FLASH_READ_BYTES: read_reg_low32 = flash_read_bytes;
            REG_AURORA_STATUS:   read_reg_low32 = aurora_status;
            REG_AURORA_RX_FRAMES: read_reg_low32 = aurora_rx_frames;
            REG_AURORA_RX_DROPS: read_reg_low32 = aurora_rx_drops;
            REG_AURORA_RX_OVERFLOWS: read_reg_low32 = aurora_rx_overflows;
            REG_AURORA_RX_SEQ_JUMPS: read_reg_low32 = aurora_rx_seq_jumps;
            REG_RX_FIFO_LEVELS:   read_reg_low32 = {rx_fifo_wr_level, rx_fifo_rd_level};
            REG_XDMA_STATUS:     read_reg_low32 = xdma_status;
            REG_XDMA_RX_FRAMES:  read_reg_low32 = xdma_rx_frames;
            REG_XDMA_RX_BACKPRESSURE: read_reg_low32 = xdma_rx_backpressure;
            default:             read_reg_low32 = 32'd0;
            endcase
        end
    endfunction

    function [31:0] read_reg_high32;
        input [31:0] addr;
        begin
            case (addr)
            REG_TIMESTAMP: read_reg_high32 = timestamp_counter[63:32];
            default:       read_reg_high32 = 32'd0;
            endcase
        end
    endfunction

    task write_reg64;
        input [31:0] addr;
        input [63:0] value;
        begin
            case (addr)
            REG_TIMESTAMP: begin
                timestamp_counter <= value;
            end
            REG_RX_PACKET_BYTES: begin
                if (value[23:0] >= 24'd16) begin
                    rx_packet_bytes <= value[23:0];
                    rx_restart_countdown <= RX_RESTART_CYCLES;
                end
            end
            REG_TX_PACKET_BYTES: begin
                if (value[23:0] >= 24'd16)
                    tx_packet_bytes <= value[23:0];
            end
            REG_STREAM_ENABLE: begin
                rx_enable <= value[0];
                rx_restart_countdown <= RX_RESTART_CYCLES;
            end
            REG_GPIO_OUT: begin
                gpio_out <= value[31:0];
            end
            REG_GPIO_OE: begin
                gpio_oe <= value[31:0];
            end
            REG_RX_SOURCE_SEL: begin
                rx_source_sel <= value[1:0];
                rx_restart_countdown <= RX_RESTART_CYCLES;
            end
            REG_MULTIBOOT_ADDR: begin
                // M300 uses a 32 MiB configuration flash.  WBSTAR discards
                // address[7:0], so reject non-aligned/out-of-range values.
                if (!multiboot_busy && !multiboot_pending &&
                    (value[7:0] == 8'h00) &&
                    (value[63:25] == 39'd0))
                    multiboot_addr <= value[31:0];
            end
            REG_MULTIBOOT_CTRL: begin
                // A key prevents an accidental generic register write from
                // taking PCIe down.  Address 0 selects the Golden image.
                if (!multiboot_busy && !multiboot_pending &&
                    (value[31:0] == MULTIBOOT_UNLOCK)) begin
                    multiboot_pending <= 1'b1;
                    multiboot_delay_count <= 32'd0;
                end
            end
            REG_FLASH_MODE: begin
                // Entering update mode diverts XDMA h2c_1 away from IQ TX.
                // A key prevents an ordinary register clear/set from doing so.
                if (!flash_busy) begin
                    if (value[31:0] == FLASH_MODE_ENABLE)
                        flash_update_mode <= 1'b1;
                    else if (value[31:0] == 32'd0)
                        flash_update_mode <= 1'b0;
                end
            end
            REG_FLASH_ERASE_ADDR: begin
                if (!flash_busy && value[15:0] == 16'd0 &&
                    value[31:0] >= FLASH_IMAGE_BASE &&
                    {32'd0, value[31:0]} < FLASH_ONLINE_BYTES)
                    flash_erase_addr <= value[31:0];
            end
            REG_FLASH_ERASE_COUNT: begin
                if (!flash_busy && value[31:0] != 0 &&
                    value[63:32] == 0)
                    flash_erase_count <= value[31:0];
            end
            REG_FLASH_PROGRAM_ADDR: begin
                if (!flash_busy && value[7:0] == 8'd0 &&
                    value[31:0] >= FLASH_IMAGE_BASE &&
                    ({32'd0, value[31:0]} + 33'd256) <= FLASH_ONLINE_BYTES)
                    flash_program_addr <= value[31:0];
            end
            REG_FLASH_READ_ADDR: begin
                if (!flash_busy &&
                    {32'd0, value[31:0]} < FLASH_ONLINE_BYTES)
                    flash_read_addr <= value[31:0];
            end
            REG_FLASH_READ_BYTES: begin
                if (!flash_busy && value[31:0] != 0 && value[63:32] == 0)
                    flash_read_bytes <= value[31:0];
            end
            REG_FLASH_COMMAND: begin
                if (flash_update_mode) begin
                    case (value[31:0])
                    FLASH_CMD_ERASE: begin
                        if (!flash_busy && flash_erase_count != 0 &&
                            ({32'd0, flash_erase_addr} +
                             ({32'd0, flash_erase_count} << 16)) <= FLASH_ONLINE_BYTES)
                            flash_erase_start <= 1'b1;
                    end
                    FLASH_CMD_PROGRAM: begin
                        if (!flash_busy)
                            flash_program_start <= 1'b1;
                    end
                    FLASH_CMD_STOP: begin
                        if (flash_busy)
                            flash_program_stop <= 1'b1;
                    end
                    FLASH_CMD_ACK4K: begin
                        flash_update_4k_ack <= 1'b1;
                    end
                    FLASH_CMD_READ: begin
                        if (!flash_busy && flash_read_bytes != 0 &&
                            ({32'd0, flash_read_addr} +
                             {32'd0, flash_read_bytes}) <= FLASH_ONLINE_BYTES)
                            flash_read_start <= 1'b1;
                    end
                    default: begin
                    end
                    endcase
                end
            end
            default: begin
            end
            endcase
        end
    endtask

    always @(posedge clk) begin
        if (rst) begin
            resp_valid <= 1'b0;
            resp_seq <= 16'd0;
            resp_sid <= 8'd0;
            resp_timestamp <= 64'd0;
            resp_cmd_id <= 16'd0;
            resp_status <= STATUS_OK;
            resp_value0 <= 32'd0;
            resp_value1 <= 32'd0;
            resp_value2 <= 32'd0;
            rx_enable <= 1'b0;
            rx_restart <= 1'b0;
            rx_restart_countdown <= 16'd0;
            rx_packet_bytes <= DEFAULT_RX_PACKET_BYTES;
            rx_sid <= 8'd0;
            rx_source_sel <= 2'd0;
            timestamp_counter <= 64'd0;
            gpio_out <= DEFAULT_GPIO_OUT;
            gpio_oe <= DEFAULT_GPIO_OE;
            multiboot_start <= 1'b0;
            multiboot_addr <= DEFAULT_MULTIBOOT_ADDR;
            multiboot_pending <= 1'b0;
            multiboot_delay_count <= 32'd0;
            flash_update_mode <= 1'b0;
            flash_erase_addr <= 32'h0000_0000;
            flash_erase_count <= 32'd1;
            flash_erase_start <= 1'b0;
            flash_program_addr <= 32'h0000_0000;
            flash_program_start <= 1'b0;
            flash_program_stop <= 1'b0;
            flash_update_4k_ack <= 1'b0;
            flash_read_addr <= 32'h0000_0000;
            flash_read_bytes <= 32'd0;
            flash_read_start <= 1'b0;
            tx_packet_bytes <= DEFAULT_RX_PACKET_BYTES;
            command_count <= 64'd0;
            error_count <= 64'd0;
            bad_target_count <= 64'd0;
        end else begin
            multiboot_start <= 1'b0;
            flash_erase_start <= 1'b0;
            flash_program_start <= 1'b0;
            flash_program_stop <= 1'b0;
            flash_update_4k_ack <= 1'b0;
            flash_read_start <= 1'b0;
            if (multiboot_pending) begin
                if (multiboot_delay_count == MULTIBOOT_DELAY_CYCLES - 1'b1) begin
                    multiboot_pending <= 1'b0;
                    multiboot_delay_count <= 32'd0;
                    multiboot_start <= 1'b1;
                end else begin
                    multiboot_delay_count <= multiboot_delay_count + 1'b1;
                end
            end
            timestamp_counter <= timestamp_counter + 1'b1;
            if (rx_restart_countdown != 16'd0)
                rx_restart_countdown <= rx_restart_countdown - 1'b1;
            rx_restart <= (rx_restart_countdown != 16'd0);

            if (cmd_fire) begin
                resp_valid <= 1'b1;
                resp_seq <= cmd_seq;
                resp_sid <= cmd_sid;
                resp_timestamp <= timestamp_counter;
                resp_cmd_id <= cmd_id;
                resp_status <= cmd_status;
                resp_value0 <= 32'd0;
                resp_value1 <= 32'd0;
                resp_value2 <= 32'd0;
                command_count <= command_count + 1'b1;

                if (cmd_status != STATUS_OK) begin
                    error_count <= error_count + 1'b1;
                end else if (!target_ok) begin
                    resp_status <= STATUS_BAD_SID;
                    error_count <= error_count + 1'b1;
                    bad_target_count <= bad_target_count + 1'b1;
                end else begin
                    case (cmd_id)
                    CMD_NOP: begin
                        resp_status <= STATUS_OK;
                    end

                    CMD_GET_VERSION: begin
                        resp_value0 <= VERSION_VALUE;
                        resp_value1 <= BUILD_ID_VALUE;
                    end

                    CMD_DISCOVER: begin
                        if ((cmd_flags != DISCOVERY_FLAGS) ||
                            (cmd_arg2 != DISCOVERY_COOKIE) ||
                            ({cmd_arg1, cmd_arg0} != cmd_timestamp)) begin
                            resp_status <= STATUS_BAD_CMD;
                            error_count <= error_count + 1'b1;
                        end else begin
                            resp_timestamp <= cmd_timestamp ^ DISCOVERY_NONCE_XOR;
                            resp_value0 <= DEVICE_MAGIC_VALUE;
                            resp_value1 <= PRODUCT_ID_VALUE;
                            resp_value2 <= DISCOVERY_INFO_VALUE;
                        end
                    end

                    CMD_WRITE_REG: begin
                        write_reg64(cmd_arg0, write_value64);
                    end

                    CMD_READ_REG: begin
                        case (cmd_arg0)
                        REG_VERSION: begin
                            resp_value0 <= VERSION_VALUE;
                            resp_value1 <= 32'd0;
                        end
                        REG_BUILD_ID: begin
                            resp_value0 <= BUILD_ID_VALUE;
                            resp_value1 <= 32'd0;
                        end
                        REG_TIMESTAMP: begin
                            resp_value0 <= timestamp_counter[31:0];
                            resp_value1 <= timestamp_counter[63:32];
                        end
                        REG_RX_PACKET_BYTES: begin
                            resp_value0 <= {8'd0, rx_packet_bytes};
                            resp_value1 <= 32'd0;
                        end
                        REG_TX_PACKET_BYTES: begin
                            resp_value0 <= {8'd0, tx_packet_bytes};
                            resp_value1 <= 32'd0;
                        end
                        REG_STREAM_ENABLE: begin
                            resp_value0 <= {30'd0, 1'b0, rx_enable};
                            resp_value1 <= 32'd0;
                        end
                        REG_GPIO_OUT: begin
                            resp_value0 <= gpio_out;
                            resp_value1 <= 32'd0;
                        end
                        REG_GPIO_OE: begin
                            resp_value0 <= gpio_oe;
                            resp_value1 <= 32'd0;
                        end
                        REG_GPIO_IN: begin
                            resp_value0 <= gpio_in;
                            resp_value1 <= 32'd0;
                        end
                        REG_RX_SOURCE_SEL: begin
                            resp_value0 <= {30'd0, rx_source_sel};
                            resp_value1 <= 32'd0;
                        end
                        REG_DEVICE_MAGIC: begin
                            resp_value0 <= DEVICE_MAGIC_VALUE;
                            resp_value1 <= 32'd0;
                        end
                        REG_PRODUCT_ID: begin
                            resp_value0 <= PRODUCT_ID_VALUE;
                            resp_value1 <= 32'd0;
                        end
                        REG_DISCOVERY_PROTOCOL: begin
                            resp_value0 <= DISCOVERY_PROTOCOL_VALUE;
                            resp_value1 <= 32'd0;
                        end
                        REG_CAPABILITIES: begin
                            resp_value0 <= CAPABILITIES_VALUE;
                            resp_value1 <= 32'd0;
                        end
                        REG_MULTIBOOT_ADDR: begin
                            resp_value0 <= multiboot_addr;
                            resp_value1 <= 32'd0;
                        end
                        REG_MULTIBOOT_CTRL: begin
                            resp_value0 <= 32'd0;
                            resp_value1 <= 32'd0;
                        end
                        REG_MULTIBOOT_STATUS: begin
                            resp_value0 <= {30'd0, multiboot_pending,
                                            multiboot_busy};
                            resp_value1 <= 32'd0;
                        end
                        REG_FLASH_MODE: begin
                            resp_value0 <= {31'd0, flash_update_mode};
                            resp_value1 <= 32'd0;
                        end
                        REG_FLASH_ERASE_ADDR: begin
                            resp_value0 <= flash_erase_addr;
                            resp_value1 <= 32'd0;
                        end
                        REG_FLASH_ERASE_COUNT: begin
                            resp_value0 <= flash_erase_count;
                            resp_value1 <= 32'd0;
                        end
                        REG_FLASH_PROGRAM_ADDR: begin
                            resp_value0 <= flash_program_addr;
                            resp_value1 <= 32'd0;
                        end
                        REG_FLASH_COMMAND: begin
                            resp_value0 <= 32'd0;
                            resp_value1 <= 32'd0;
                        end
                        REG_FLASH_STATUS: begin
                            resp_value0 <= {26'd0, flash_read_overflow,
                                            flash_read_done,
                                            flash_update_4k_done,
                                            flash_erase_done, flash_busy,
                                            flash_update_mode};
                            resp_value1 <= 32'd0;
                        end
                        REG_FLASH_FIFO_LEVEL: begin
                            resp_value0 <= {18'd0, flash_fifo_level};
                            resp_value1 <= 32'd0;
                        end
                        REG_FLASH_READ_ADDR: begin
                            resp_value0 <= flash_read_addr;
                            resp_value1 <= 32'd0;
                        end
                        REG_FLASH_READ_BYTES: begin
                            resp_value0 <= flash_read_bytes;
                            resp_value1 <= 32'd0;
                        end
                        REG_AURORA_STATUS: begin
                            resp_value0 <= aurora_status;
                            resp_value1 <= 32'd0;
                        end
                        REG_AURORA_RX_FRAMES: begin
                            resp_value0 <= aurora_rx_frames;
                            resp_value1 <= 32'd0;
                        end
                        REG_AURORA_RX_DROPS: begin
                            resp_value0 <= aurora_rx_drops;
                            resp_value1 <= 32'd0;
                        end
                        REG_AURORA_RX_OVERFLOWS: begin
                            resp_value0 <= aurora_rx_overflows;
                            resp_value1 <= 32'd0;
                        end
                        REG_AURORA_RX_SEQ_JUMPS: begin
                            resp_value0 <= aurora_rx_seq_jumps;
                            resp_value1 <= 32'd0;
                        end
                        REG_RX_FIFO_LEVELS: begin
                            resp_value0 <= {rx_fifo_wr_level, rx_fifo_rd_level};
                            resp_value1 <= 32'd0;
                        end
                        REG_XDMA_STATUS: begin
                            resp_value0 <= xdma_status;
                            resp_value1 <= 32'd0;
                        end
                        REG_XDMA_RX_FRAMES: begin
                            resp_value0 <= xdma_rx_frames;
                            resp_value1 <= 32'd0;
                        end
                        REG_XDMA_RX_BACKPRESSURE: begin
                            resp_value0 <= xdma_rx_backpressure;
                            resp_value1 <= 32'd0;
                        end
                        default: begin
                            resp_value0 <= 32'd0;
                            resp_value1 <= 32'd0;
                        end
                        endcase
                    end

                    CMD_GET_STATUS: begin
                        resp_value0 <= {21'd0, rx_source_sel, rx_sid, rx_enable};
                        resp_value1 <= {8'd0, rx_packet_bytes};
                        resp_value2 <= cmd_timestamp[63:32] ^ cmd_timestamp[31:0] ^
                                       {16'd0, cmd_flags, cmd_target};
                    end

                    CMD_CLEAR_COUNTERS: begin
                        command_count <= 64'd0;
                        error_count <= 64'd0;
                        bad_target_count <= 64'd0;
                    end

                    CMD_GET_COUNTER: begin
                        case (cmd_arg0)
                        32'd0: begin
                            resp_value0 <= command_count[31:0];
                            resp_value1 <= command_count[63:32];
                        end
                        32'd1: begin
                            resp_value0 <= error_count[31:0];
                            resp_value1 <= error_count[63:32];
                        end
                        32'd2: begin
                            resp_value0 <= bad_target_count[31:0];
                            resp_value1 <= bad_target_count[63:32];
                        end
                        32'd16: begin
                            resp_value0 <= aurora_rx_frames;
                            resp_value1 <= 32'd0;
                        end
                        32'd17: begin
                            resp_value0 <= aurora_rx_drops;
                            resp_value1 <= 32'd0;
                        end
                        32'd18: begin
                            resp_value0 <= aurora_rx_overflows;
                            resp_value1 <= 32'd0;
                        end
                        32'd19: begin
                            resp_value0 <= aurora_rx_seq_jumps;
                            resp_value1 <= 32'd0;
                        end
                        32'd20: begin
                            resp_value0 <= {rx_fifo_wr_level, rx_fifo_rd_level};
                            resp_value1 <= 32'd0;
                        end
                        32'd32: begin
                            resp_value0 <= xdma_rx_frames;
                            resp_value1 <= 32'd0;
                        end
                        32'd33: begin
                            resp_value0 <= xdma_rx_backpressure;
                            resp_value1 <= 32'd0;
                        end
                        default: begin
                            resp_status <= STATUS_BAD_CMD;
                            error_count <= error_count + 1'b1;
                        end
                        endcase
                    end

                    default: begin
                        resp_status <= STATUS_BAD_CMD;
                        error_count <= error_count + 1'b1;
                    end
                    endcase
                end
            end else if (resp_valid && resp_ready) begin
                resp_valid <= 1'b0;
            end
        end
    end

endmodule
