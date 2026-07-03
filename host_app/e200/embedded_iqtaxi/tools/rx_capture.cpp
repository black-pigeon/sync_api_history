#include "embedded_iqtaxi/device.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <thread>

namespace {

constexpr std::size_t kMiB = 1024u * 1024u;
constexpr std::size_t kCaptureGranularityBytes = 4u * kMiB;
constexpr std::size_t kDefaultCaptureBytes = 16u * kMiB;

volatile std::sig_atomic_t g_stop = 0;

void on_signal(int)
{
    g_stop = 1;
}

void usage(const char* argv0)
{
    std::cerr
        << "Usage: " << argv0 << " (--out FILE | --cs16-out FILE) [options]\n"
        << "\n"
        << "Options:\n"
        << "  --ctrl-host HOST       control host, default 127.0.0.1\n"
        << "  --ctrl-port PORT       control UDP port, default 49208\n"
        << "  --device PATH          DMA node, default /dev/my-axi-dma-driver_10\n"
        << "  --mb MB                total capture size in MiB, default 16, must be multiple of 4\n"
        << "  --block-mb MB          DMA block size in MiB, default 4, max 4\n"
        << "  --bytes BYTES          total capture bytes, legacy form, must be 4 MiB aligned\n"
        << "  --block BYTES          DMA block bytes, legacy form, default 4194304, max 4194304\n"
        << "  --out FILE             write raw IQTAXI DMA blocks including headers\n"
        << "  --cs16-out FILE        write payload-only interleaved CS16 IQ samples\n"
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
        << "  --hold-on-error SEC    keep RX/DMA state before cleanup after an error\n"
        << "  --keep-dma-mode        leave FPGA in DMA mode on exit\n"
        << "  --no-config-rf         do not set sample rate/frequency/gain\n"
        << "  --dump-regs           dump AXI DMA regs before capture\n";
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

struct CaptureConfig {
    embedded_iqtaxi::DeviceConfig device;
    embedded_iqtaxi::RxConfig rx;
    std::string out_file;
    std::string cs16_out_file;
    std::size_t capture_bytes = kDefaultCaptureBytes;
    double hold_on_error_sec = 0.0;
    bool dump_regs = false;
};

CaptureConfig parse_args(int argc, char** argv)
{
    CaptureConfig cfg;
    cfg.device.dma.block_bytes = embedded_iqtaxi::kMaxDmaBlockBytes;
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
        } else if (arg == "--mb") {
            cfg.capture_bytes = parse_mib_bytes(need_value("--mb"), "--mb");
        } else if (arg == "--bytes") {
            cfg.capture_bytes = static_cast<std::size_t>(parse_u64(need_value("--bytes")));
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
        } else if (arg == "--hold-on-error") {
            cfg.hold_on_error_sec = parse_double(need_value("--hold-on-error"));
        } else if (arg == "--out") {
            cfg.out_file = need_value("--out");
        } else if (arg == "--cs16-out") {
            cfg.cs16_out_file = need_value("--cs16-out");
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

    if (cfg.out_file.empty() && cfg.cs16_out_file.empty())
        throw std::runtime_error("--out or --cs16-out is required");
    if (cfg.capture_bytes == 0)
        throw std::runtime_error("--mb/--bytes must be non-zero");
    if ((cfg.capture_bytes % kCaptureGranularityBytes) != 0)
        throw std::runtime_error("--mb/--bytes must be a multiple of 4 MiB");
    if (cfg.device.dma.block_bytes == 0 ||
        cfg.device.dma.block_bytes > embedded_iqtaxi::kMaxDmaBlockBytes)
        throw std::runtime_error("--block-mb/--block must be 1..4 MiB");
    if (cfg.device.dma.block_bytes <= embedded_iqtaxi::kIqtaxiDmaHeaderBytes ||
        ((cfg.device.dma.block_bytes - embedded_iqtaxi::kIqtaxiDmaHeaderBytes) % 8) != 0)
        throw std::runtime_error("--block-mb/--block must be larger than 16 and make block-16 8-byte aligned");
    if ((cfg.capture_bytes % cfg.device.dma.block_bytes) != 0)
        throw std::runtime_error("--mb/--bytes must be a multiple of --block-mb/--block for stream-mode DMA capture");

    return cfg;
}

} // namespace

int main(int argc, char** argv)
{
    try {
        const CaptureConfig cfg = parse_args(argc, argv);

        std::signal(SIGINT, on_signal);
        std::signal(SIGTERM, on_signal);

        embedded_iqtaxi::EmbeddedIqtaxiDevice device(cfg.device);
        device.open();
        if (cfg.dump_regs)
            device.dump_dma_regs();

        std::ofstream out;
        if (!cfg.out_file.empty()) {
            out.open(cfg.out_file, std::ios::binary);
            if (!out)
                throw std::runtime_error("failed to open output file: " + cfg.out_file);
        }

        std::ofstream cs16_out;
        if (!cfg.cs16_out_file.empty()) {
            cs16_out.open(cfg.cs16_out_file, std::ios::binary);
            if (!cs16_out)
                throw std::runtime_error("failed to open CS16 output file: " + cfg.cs16_out_file);
        }

        std::size_t captured = 0;
        std::uint64_t nonzero_bytes = 0;
        std::uint64_t byte_sum = 0;

        try {
            device.configure_rx(cfg.rx);
            device.start_rx();

            while (captured < cfg.capture_bytes && !g_stop) {
                const std::size_t chunk =
                    std::min(device.block_bytes(), cfg.capture_bytes - captured);
                const std::uint8_t* data = device.recv_rx_block(chunk);
                if (!cfg.out_file.empty()) {
                    out.write(reinterpret_cast<const char*>(data), static_cast<std::streamsize>(chunk));
                    if (!out)
                        throw std::runtime_error("failed while writing output file");
                }
                if (!cfg.cs16_out_file.empty()) {
                    const std::size_t payload_bytes = chunk - embedded_iqtaxi::kIqtaxiDmaHeaderBytes;
                    cs16_out.write(reinterpret_cast<const char*>(data + embedded_iqtaxi::kIqtaxiDmaHeaderBytes),
                                   static_cast<std::streamsize>(payload_bytes));
                    if (!cs16_out)
                        throw std::runtime_error("failed while writing CS16 output file");
                }

                for (std::size_t i = 0; i < chunk; ++i) {
                    nonzero_bytes += data[i] != 0u ? 1u : 0u;
                    byte_sum += data[i];
                }

                captured += chunk;
                std::cout << "\rRX " << captured << "/" << cfg.capture_bytes
                          << " bytes" << std::flush;
            }
        } catch (...) {
            if (cfg.hold_on_error_sec > 0.0) {
                std::cerr << "\nRX capture error, holding live RX/DMA state for "
                          << cfg.hold_on_error_sec << " seconds before cleanup\n";
                std::this_thread::sleep_for(std::chrono::duration<double>(cfg.hold_on_error_sec));
            }
            device.stop_rx();
            throw;
        }
        std::cout << "\n";

        device.stop_rx();

        std::cout << "RX capture complete: " << captured << " DMA bytes";
        if (!cfg.out_file.empty())
            std::cout << " -> " << cfg.out_file;
        if (!cfg.cs16_out_file.empty()) {
            const std::size_t blocks = captured / device.block_bytes();
            const std::size_t cs16_bytes = captured - blocks * embedded_iqtaxi::kIqtaxiDmaHeaderBytes;
            std::cout << ", cs16 " << cs16_bytes << " bytes -> " << cfg.cs16_out_file;
        }
        std::cout << "\n";
        std::cout << "sanity: nonzero_bytes=" << nonzero_bytes
                  << ", byte_sum=" << byte_sum << "\n";
        return g_stop ? 130 : 0;
    } catch (const std::exception& ex) {
        std::cerr << "embedded_iqtaxi_rx_capture: " << ex.what() << "\n";
        return 1;
    }
}
