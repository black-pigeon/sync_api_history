#include "embedded_iqtaxi/device.hpp"

#include <algorithm>
#include <chrono>
#include <csignal>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <thread>

namespace {

constexpr std::size_t kMiB = 1024u * 1024u;
constexpr std::size_t kDefaultBlockBytes = 4u * kMiB;
constexpr std::uint16_t kRxMagic = 0x5503u;
constexpr std::uint8_t kRxSid = 0xA0u;

volatile std::sig_atomic_t g_stop = 0;

void on_signal(int)
{
    g_stop = 1;
}

void usage(const char* argv0)
{
    std::cerr
        << "Usage: " << argv0 << " [options]\n"
        << "\n"
        << "RX stream check only receives DMA blocks and prints continuity/statistics.\n"
        << "It does not write any capture files.\n"
        << "\n"
        << "Options:\n"
        << "  --ctrl-host HOST       control host, default 127.0.0.1\n"
        << "  --ctrl-port PORT       control UDP port, default 49208\n"
        << "  --device PATH          DMA node, default /dev/my-axi-dma-driver_10\n"
        << "  --sec SEC              run duration in seconds, default 5\n"
        << "  --blocks N             stop after N DMA blocks instead of duration\n"
        << "  --block-mb MB          DMA block size in MiB, default 4, max 4\n"
        << "  --block BYTES          DMA block bytes, legacy form, max 4194304\n"
        << "  --sample-rate HZ       AD9361 sample rate, default 15360000\n"
        << "  --sample-rate-msps V   AD9361 sample rate in MSPS, e.g. 61.44\n"
        << "  --freq HZ              RX LO frequency, default 2400000000\n"
        << "  --gain DB              RX gain, default 20\n"
        << "  --agc MODE             AGC mode: 0 manual, 1 slow, 2 fast\n"
        << "  --channel-enable MASK  RX channel mask, default 1\n"
        << "  --dma-mode MODE        FPGA DMA mode value, default 1\n"
        << "  --rx-mode MODE         RX framer mode, default 1\n"
        << "  --ctrl-timeout SEC     control command timeout, default 25\n"
        << "  --dma-timeout SEC      per-block DMA timeout, default 5\n"
        << "  --progress N           print one progress line every N blocks, default 16\n"
        << "  --no-payload-stats     skip payload scan; only check IQTAXI headers/seq/timestamps\n"
        << "  --reset-dma-each-block reset AXI DMA before every S2MM receive, debug only\n"
        << "  --dump-regs-on-error   dump AXI DMA regs before cleanup after an error\n"
        << "  --hold-on-error SEC    keep RX/DMA state before cleanup after an error\n"
        << "  --keep-dma-mode        leave FPGA in DMA mode on exit\n"
        << "  --no-config-rf         do not set sample rate/frequency/gain\n"
        << "  --dump-regs            dump AXI DMA regs before receiving\n";
}

std::uint64_t parse_u64(const std::string& text)
{
    std::size_t pos = 0;
    const auto value = std::stoull(text, &pos, 0);
    if (pos != text.size())
        throw std::runtime_error("invalid integer: " + text);
    return value;
}

double parse_double(const std::string& text)
{
    std::size_t pos = 0;
    const double value = std::stod(text, &pos);
    if (pos != text.size() || value <= 0.0)
        throw std::runtime_error("invalid positive number: " + text);
    return value;
}

std::uint32_t checked_u32(std::uint64_t value, const char* name)
{
    if (value > 0xFFFFFFFFull)
        throw std::runtime_error(std::string(name) + " is too large");
    return static_cast<std::uint32_t>(value);
}

std::uint32_t parse_msps_rate(const char* value, const char* name)
{
    const double msps = parse_double(value);
    const double hz = msps * 1000000.0;
    if (hz > static_cast<double>(std::numeric_limits<std::uint32_t>::max()))
        throw std::runtime_error(std::string(name) + " is too large");
    return static_cast<std::uint32_t>(std::llround(hz));
}

std::size_t parse_mib_bytes(const char* value, const char* name)
{
    const std::uint64_t mib = parse_u64(value);
    const std::uint64_t bytes = mib * static_cast<std::uint64_t>(kMiB);
    if (mib != 0u && bytes / mib != kMiB)
        throw std::runtime_error(std::string(name) + " is too large");
    if (bytes > static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max()))
        throw std::runtime_error(std::string(name) + " is too large");
    return static_cast<std::size_t>(bytes);
}

std::uint32_t read_le32(const std::uint8_t* data)
{
    return static_cast<std::uint32_t>(data[0]) |
           (static_cast<std::uint32_t>(data[1]) << 8) |
           (static_cast<std::uint32_t>(data[2]) << 16) |
           (static_cast<std::uint32_t>(data[3]) << 24);
}

std::uint64_t read_le64(const std::uint8_t* data)
{
    return static_cast<std::uint64_t>(read_le32(data)) |
           (static_cast<std::uint64_t>(read_le32(data + 4)) << 32);
}

std::int16_t read_le16s(const std::uint8_t* data)
{
    const std::uint16_t value = static_cast<std::uint16_t>(data[0]) |
                                (static_cast<std::uint16_t>(data[1]) << 8);
    return static_cast<std::int16_t>(value);
}

std::size_t count_enabled_channels(std::uint32_t channel_mask)
{
    std::size_t count = 0;
    while (channel_mask != 0u) {
        count += channel_mask & 1u;
        channel_mask >>= 1;
    }
    return std::max<std::size_t>(count, 1u);
}

std::uint64_t timestamp_step_for_items(std::uint64_t cs16_items, std::uint32_t channel_mask)
{
    const std::size_t channels = count_enabled_channels(channel_mask);
    return (cs16_items + channels - 1u) / channels;
}

std::uint64_t packet_timestamp_step(std::uint32_t packet_cs16_items, std::uint32_t channel_mask)
{
    return timestamp_step_for_items(packet_cs16_items, channel_mask);
}

struct Config {
    embedded_iqtaxi::DeviceConfig device;
    embedded_iqtaxi::RxConfig rx;
    double run_sec = 5.0;
    std::uint64_t max_blocks = 0;
    std::uint64_t progress_interval = 16;
    double hold_on_error_sec = 0.0;
    bool dump_regs = false;
    bool dump_regs_on_error = false;
    bool payload_stats = true;
};

struct PacketHeader {
    std::uint16_t magic = 0;
    std::uint16_t seq = 0;
    std::uint8_t sid = 0;
    std::uint32_t packet_len = 0;
    std::uint64_t timestamp = 0;
};

struct StreamStats {
    std::uint64_t blocks = 0;
    std::uint64_t dma_bytes = 0;
    std::uint64_t payload_bytes = 0;
    std::uint64_t cs16_items = 0;
    std::uint64_t header_errors = 0;
    std::uint64_t seq_errors = 0;
    std::uint64_t timestamp_errors = 0;
    std::uint64_t timestamp_backwards = 0;
    std::uint64_t nonzero_bytes = 0;
    long double power_sum = 0.0;
    std::int32_t peak_abs = 0;
    std::uint16_t first_seq = 0;
    std::uint16_t last_seq = 0;
    std::uint64_t first_timestamp = 0;
    std::uint64_t last_timestamp = 0;
    std::uint64_t expected_timestamp = 0;
    std::int64_t last_timestamp_delta = 0;
    bool have_last = false;
};

Config parse_args(int argc, char** argv)
{
    Config cfg;
    cfg.device.dma.block_bytes = kDefaultBlockBytes;
    cfg.device.dma.timeout_sec = 5.0;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        auto need_value = [&](const char* opt) -> const char* {
            if (i + 1 >= argc)
                throw std::runtime_error(std::string(opt) + " requires a value");
            return argv[++i];
        };

        if (arg == "--ctrl-host") {
            cfg.device.ctrl_host = need_value("--ctrl-host");
        } else if (arg == "--ctrl-port") {
            cfg.device.ctrl_port = static_cast<std::uint16_t>(
                checked_u32(parse_u64(need_value("--ctrl-port")), "--ctrl-port"));
        } else if (arg == "--device") {
            cfg.device.dma.device = need_value("--device");
        } else if (arg == "--sec") {
            cfg.run_sec = parse_double(need_value("--sec"));
        } else if (arg == "--blocks") {
            cfg.max_blocks = parse_u64(need_value("--blocks"));
        } else if (arg == "--block-mb") {
            cfg.device.dma.block_bytes = parse_mib_bytes(need_value("--block-mb"), "--block-mb");
        } else if (arg == "--block") {
            cfg.device.dma.block_bytes = static_cast<std::size_t>(parse_u64(need_value("--block")));
        } else if (arg == "--sample-rate") {
            cfg.rx.sample_rate_hz = checked_u32(parse_u64(need_value("--sample-rate")), "--sample-rate");
        } else if (arg == "--sample-rate-msps") {
            cfg.rx.sample_rate_hz = parse_msps_rate(need_value("--sample-rate-msps"), "--sample-rate-msps");
        } else if (arg == "--freq") {
            cfg.rx.rx_lo_hz = parse_u64(need_value("--freq"));
        } else if (arg == "--gain") {
            cfg.rx.rx_gain_db = checked_u32(parse_u64(need_value("--gain")), "--gain");
        } else if (arg == "--agc") {
            cfg.rx.agc_mode = checked_u32(parse_u64(need_value("--agc")), "--agc");
        } else if (arg == "--channel-enable") {
            cfg.rx.channel_enable = checked_u32(parse_u64(need_value("--channel-enable")), "--channel-enable");
        } else if (arg == "--dma-mode") {
            cfg.rx.dma_mode = checked_u32(parse_u64(need_value("--dma-mode")), "--dma-mode");
        } else if (arg == "--rx-mode") {
            cfg.rx.rx_mode = checked_u32(parse_u64(need_value("--rx-mode")), "--rx-mode");
        } else if (arg == "--ctrl-timeout") {
            cfg.device.ctrl_timeout_sec = parse_double(need_value("--ctrl-timeout"));
        } else if (arg == "--dma-timeout") {
            cfg.device.dma.timeout_sec = parse_double(need_value("--dma-timeout"));
        } else if (arg == "--progress") {
            cfg.progress_interval = parse_u64(need_value("--progress"));
        } else if (arg == "--no-payload-stats") {
            cfg.payload_stats = false;
        } else if (arg == "--reset-dma-each-block") {
            cfg.device.dma.reset_before_receive = true;
        } else if (arg == "--dump-regs-on-error") {
            cfg.dump_regs_on_error = true;
        } else if (arg == "--hold-on-error") {
            cfg.hold_on_error_sec = parse_double(need_value("--hold-on-error"));
        } else if (arg == "--keep-dma-mode") {
            cfg.device.keep_dma_mode = true;
        } else if (arg == "--no-config-rf") {
            cfg.rx.config_rf = false;
        } else if (arg == "--dump-regs") {
            cfg.dump_regs = true;
        } else if (arg == "--help" || arg == "-h") {
            usage(argv[0]);
            std::exit(0);
        } else {
            usage(argv[0]);
            throw std::runtime_error("unknown option: " + arg);
        }
    }

    if (cfg.device.dma.block_bytes == 0 ||
        cfg.device.dma.block_bytes > embedded_iqtaxi::kMaxDmaBlockBytes)
        throw std::runtime_error("--block-mb/--block must be 1..4 MiB");
    if (cfg.device.dma.block_bytes <= embedded_iqtaxi::kIqtaxiDmaHeaderBytes ||
        ((cfg.device.dma.block_bytes - embedded_iqtaxi::kIqtaxiDmaHeaderBytes) % 8) != 0)
        throw std::runtime_error("--block-mb/--block must be larger than 16 and make block-16 8-byte aligned");
    if (cfg.max_blocks == 0 && cfg.run_sec <= 0.0)
        throw std::runtime_error("--sec must be positive when --blocks is not used");

    return cfg;
}

PacketHeader parse_header(const std::uint8_t* data)
{
    const std::uint32_t word0 = read_le32(data);
    const std::uint32_t word1 = read_le32(data + 4);
    PacketHeader hdr;
    hdr.sid = static_cast<std::uint8_t>(word0 >> 24);
    hdr.packet_len = word0 & 0x00FFFFFFu;
    hdr.magic = static_cast<std::uint16_t>(word1 >> 16);
    hdr.seq = static_cast<std::uint16_t>(word1 & 0xFFFFu);
    hdr.timestamp = read_le64(data + 8);
    return hdr;
}

void update_payload_stats(StreamStats& stats, const std::uint8_t* payload, std::size_t payload_bytes)
{
    for (std::size_t i = 0; i < payload_bytes; ++i)
        stats.nonzero_bytes += payload[i] != 0u ? 1u : 0u;

    for (std::size_t i = 0; i + 1 < payload_bytes; i += 2) {
        const std::int16_t sample = read_le16s(payload + i);
        const std::int32_t abs_sample = std::abs(static_cast<std::int32_t>(sample));
        stats.peak_abs = std::max(stats.peak_abs, abs_sample);
        stats.power_sum += static_cast<long double>(sample) * static_cast<long double>(sample);
    }
}

void update_continuity(StreamStats& stats,
                       const PacketHeader& hdr,
                       std::uint32_t packet_cs16_items,
                       std::uint32_t channel_enable)
{
    if (!stats.have_last) {
        stats.have_last = true;
        stats.first_seq = hdr.seq;
        stats.first_timestamp = hdr.timestamp;
        stats.expected_timestamp =
            hdr.timestamp + packet_timestamp_step(packet_cs16_items, channel_enable);
    } else {
        const std::uint16_t expected_seq = static_cast<std::uint16_t>(stats.last_seq + 1u);
        if (hdr.seq != expected_seq)
            stats.seq_errors++;

        if (hdr.timestamp != stats.expected_timestamp) {
            stats.timestamp_errors++;
            if (hdr.timestamp < stats.expected_timestamp) {
                stats.timestamp_backwards++;
                stats.last_timestamp_delta =
                    -static_cast<std::int64_t>(stats.expected_timestamp - hdr.timestamp);
            } else {
                stats.last_timestamp_delta =
                    static_cast<std::int64_t>(hdr.timestamp - stats.expected_timestamp);
            }
        } else {
            stats.last_timestamp_delta = 0;
        }

        stats.expected_timestamp =
            hdr.timestamp + packet_timestamp_step(packet_cs16_items, channel_enable);
    }

    stats.last_seq = hdr.seq;
    stats.last_timestamp = hdr.timestamp;
}

void print_progress(const StreamStats& stats, double elapsed_sec)
{
    const double mib = static_cast<double>(stats.dma_bytes) / static_cast<double>(kMiB);
    const double mibps = elapsed_sec > 0.0 ? mib / elapsed_sec : 0.0;
    const double sample_rate = elapsed_sec > 0.0 ?
        static_cast<double>(stats.cs16_items) / elapsed_sec : 0.0;

    std::cout << "RX blocks=" << stats.blocks
              << " dma=" << std::fixed << std::setprecision(1) << mib << " MiB"
              << " rate=" << mibps << " MiB/s"
              << " cs16=" << std::setprecision(0) << sample_rate << " items/s"
              << " seq_err=" << stats.seq_errors
              << " ts_err=" << stats.timestamp_errors
              << " last_seq=" << stats.last_seq
              << " last_ts=" << stats.last_timestamp
              << '\n';
}

void print_summary(const StreamStats& stats,
                   double elapsed_sec,
                   bool payload_stats_enabled,
                   std::uint32_t configured_sample_rate_hz,
                   std::uint32_t channel_enable)
{
    const double dma_mib = static_cast<double>(stats.dma_bytes) / static_cast<double>(kMiB);
    const double payload_mib = static_cast<double>(stats.payload_bytes) / static_cast<double>(kMiB);
    const double dma_mibps = elapsed_sec > 0.0 ? dma_mib / elapsed_sec : 0.0;
    const double cs16_rate = elapsed_sec > 0.0 ?
        static_cast<double>(stats.cs16_items) / elapsed_sec : 0.0;
    const double avg_iq_power = stats.cs16_items > 0 ?
        static_cast<double>(stats.power_sum / static_cast<long double>(stats.cs16_items * 2u)) : 0.0;
    const std::uint64_t stream_ticks = timestamp_step_for_items(stats.cs16_items, channel_enable);
    const double stream_sec = configured_sample_rate_hz > 0 ?
        static_cast<double>(stream_ticks) / static_cast<double>(configured_sample_rate_hz) : 0.0;
    const double wall_overhead_sec = elapsed_sec - stream_sec;
    const double wall_overhead_pct = stream_sec > 0.0 ? (wall_overhead_sec / stream_sec) * 100.0 : 0.0;

    std::cout << "\nRX stream check summary\n"
              << "  elapsed          : " << std::fixed << std::setprecision(3) << elapsed_sec << " s\n"
              << "  stream time      : " << std::setprecision(3) << stream_sec << " s"
              << " @ " << configured_sample_rate_hz << " Hz\n"
              << "  wall overhead    : " << std::setprecision(3) << wall_overhead_sec
              << " s (" << std::setprecision(2) << wall_overhead_pct << "%)\n"
              << "  blocks           : " << stats.blocks << '\n'
              << "  dma bytes        : " << stats.dma_bytes
              << " (" << std::setprecision(2) << dma_mib << " MiB)\n"
              << "  payload bytes    : " << stats.payload_bytes
              << " (" << std::setprecision(2) << payload_mib << " MiB)\n"
              << "  dma throughput   : " << std::setprecision(2) << dma_mibps << " MiB/s\n"
              << "  cs16 items       : " << stats.cs16_items << '\n'
              << "  cs16 item rate   : " << std::setprecision(0) << cs16_rate << " items/s\n"
              << "  header errors    : " << stats.header_errors << '\n'
              << "  seq errors       : " << stats.seq_errors << '\n'
              << "  timestamp errors : " << stats.timestamp_errors << '\n'
              << "  ts backwards     : " << stats.timestamp_backwards << '\n'
              << "  first seq        : " << stats.first_seq << '\n'
              << "  last seq         : " << stats.last_seq << '\n'
              << "  first timestamp  : " << stats.first_timestamp << '\n'
              << "  last timestamp   : " << stats.last_timestamp << '\n'
              << "  last ts delta    : " << stats.last_timestamp_delta << '\n';
    if (payload_stats_enabled) {
        std::cout << "  nonzero bytes    : " << stats.nonzero_bytes << '\n'
                  << "  avg IQ power     : " << std::setprecision(2) << avg_iq_power << '\n'
                  << "  peak abs         : " << stats.peak_abs << '\n';
    } else {
        std::cout << "  payload stats    : disabled\n";
    }
}

void interruptible_hold(double seconds)
{
    const auto deadline = std::chrono::steady_clock::now() +
                          std::chrono::duration_cast<std::chrono::steady_clock::duration>(
                              std::chrono::duration<double>(seconds));
    while (!g_stop && std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
}

} // namespace

int main(int argc, char** argv)
{
    try {
        const Config cfg = parse_args(argc, argv);

        std::signal(SIGINT, on_signal);
        std::signal(SIGTERM, on_signal);

        embedded_iqtaxi::EmbeddedIqtaxiDevice device(cfg.device);
        device.open();
        if (cfg.dump_regs)
            device.dump_dma_regs();

        StreamStats stats;
        const auto start = std::chrono::steady_clock::now();
        const auto deadline = start + std::chrono::duration_cast<std::chrono::steady_clock::duration>(
                                      std::chrono::duration<double>(cfg.run_sec));

        try {
            device.configure_rx(cfg.rx);
            device.start_rx();

            while (!g_stop) {
                if (cfg.max_blocks != 0 && stats.blocks >= cfg.max_blocks)
                    break;
                if (cfg.max_blocks == 0 && std::chrono::steady_clock::now() >= deadline)
                    break;

                const std::uint8_t* data = device.recv_rx_block(device.block_bytes());
                const PacketHeader hdr = parse_header(data);
                const std::size_t payload_bytes =
                    device.block_bytes() - embedded_iqtaxi::kIqtaxiDmaHeaderBytes;
                const std::uint32_t packet_cs16_items =
                    static_cast<std::uint32_t>(payload_bytes / 4u);

                if (hdr.magic != kRxMagic || hdr.sid != kRxSid ||
                    hdr.packet_len != device.block_bytes()) {
                    stats.header_errors++;
                    if (stats.header_errors <= 8) {
                        std::cerr << "RX header mismatch:"
                                  << " magic=0x" << std::hex << hdr.magic
                                  << " sid=0x" << static_cast<unsigned>(hdr.sid)
                                  << std::dec << " len=" << hdr.packet_len
                                  << " expected_len=" << device.block_bytes()
                                  << " seq=" << hdr.seq
                                  << " ts=" << hdr.timestamp << '\n';
                    }
                }

                update_continuity(stats, hdr, packet_cs16_items, cfg.rx.channel_enable);
                if (cfg.payload_stats) {
                    update_payload_stats(stats,
                                         data + embedded_iqtaxi::kIqtaxiDmaHeaderBytes,
                                         payload_bytes);
                }

                stats.blocks++;
                stats.dma_bytes += device.block_bytes();
                stats.payload_bytes += payload_bytes;
                stats.cs16_items += packet_cs16_items;

                if (cfg.progress_interval != 0 &&
                    (stats.blocks == 1 || (stats.blocks % cfg.progress_interval) == 0)) {
                    const double elapsed =
                        std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
                    print_progress(stats, elapsed);
                }
            }
        } catch (...) {
            if (cfg.dump_regs_on_error) {
                try {
                    device.dump_dma_regs();
                } catch (...) {
                }
            }
            if (cfg.hold_on_error_sec > 0.0) {
                std::cerr << "\nRX stream check error, holding live RX/DMA state for "
                          << cfg.hold_on_error_sec
                          << " seconds before cleanup; press Ctrl+C to stop holding\n";
                interruptible_hold(cfg.hold_on_error_sec);
            }
            device.stop_rx();
            throw;
        }

        const double elapsed =
            std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        device.stop_rx();
        print_summary(stats, elapsed, cfg.payload_stats, cfg.rx.sample_rate_hz, cfg.rx.channel_enable);

        const bool ok = (stats.blocks > 0) &&
                        (stats.header_errors == 0) &&
                        (stats.seq_errors == 0) &&
                        (stats.timestamp_errors == 0);
        std::cout << "result: " << (ok ? "PASS" : "CHECK") << '\n';
        return ok ? (g_stop ? 130 : 0) : 2;
    } catch (const std::exception& ex) {
        std::cerr << "embedded_iqtaxi_rx_stream_check: " << ex.what() << "\n";
        return 1;
    }
}
