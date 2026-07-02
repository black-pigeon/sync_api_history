#include "embedded_iqtaxi/axi_dma_channel.hpp"
#include "embedded_iqtaxi/control_client.hpp"

#include <algorithm>
#include <csignal>
#include <cstdint>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>

#include "e100_manager.h"

namespace {

constexpr std::uint32_t kStreamMode = 1u;
constexpr std::uint32_t kDefaultDmaMode = 1u;
constexpr std::uint32_t kDefaultChannelEnable = 1u;
constexpr std::uint32_t kDefaultRxGainDb = 20u;
constexpr std::uint32_t kDefaultSampleRateHz = 15360000u;
constexpr std::uint64_t kDefaultRxLoHz = 2400000000ull;
constexpr std::size_t kDefaultCaptureBytes = 16u * 1024u * 1024u;
constexpr std::size_t kIqtaxiHeaderBytes = 16u;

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
        << "  --bytes BYTES          total capture bytes, default 16777216\n"
        << "  --block BYTES          DMA block bytes, default 4194304, max 4194304\n"
        << "  --out FILE             write raw IQTAXI DMA blocks including headers\n"
        << "  --cs16-out FILE        write payload-only interleaved CS16 IQ samples\n"
        << "  --sample-rate HZ       AD9361 sample rate, default 15360000\n"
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

struct CaptureConfig {
    std::string ctrl_host = embedded_iqtaxi::kDefaultControlHost;
    std::uint16_t ctrl_port = embedded_iqtaxi::kDefaultControlPort;
    embedded_iqtaxi::AxiDmaConfig dma;
    std::string out_file;
    std::string cs16_out_file;
    std::size_t capture_bytes = kDefaultCaptureBytes;
    std::uint32_t sample_rate_hz = kDefaultSampleRateHz;
    std::uint64_t rx_lo_hz = kDefaultRxLoHz;
    std::uint32_t rx_gain_db = kDefaultRxGainDb;
    std::uint32_t agc_mode = 0u;
    std::uint32_t channel_enable = kDefaultChannelEnable;
    std::uint32_t dma_mode = kDefaultDmaMode;
    std::uint32_t rx_mode = kStreamMode;
    double ctrl_timeout_sec = 25.0;
    double hold_on_error_sec = 0.0;
    bool keep_dma_mode = false;
    bool config_rf = true;
    bool dump_regs = false;
};

CaptureConfig parse_args(int argc, char** argv)
{
    CaptureConfig cfg;
    cfg.dma.block_bytes = embedded_iqtaxi::kMaxDmaBlockBytes;
    cfg.dma.timeout_sec = 5.0;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        auto need_value = [&](const char* opt) -> const char* {
            if (i + 1 >= argc)
                throw std::runtime_error(std::string(opt) + " requires a value");
            return argv[++i];
        };

        if (arg == "--ctrl-host") {
            cfg.ctrl_host = need_value("--ctrl-host");
        } else if (arg == "--ctrl-port") {
            cfg.ctrl_port = static_cast<std::uint16_t>(
                checked_u32(parse_u64(need_value("--ctrl-port")), "--ctrl-port"));
        } else if (arg == "--device") {
            cfg.dma.device = need_value("--device");
        } else if (arg == "--bytes") {
            cfg.capture_bytes = static_cast<std::size_t>(parse_u64(need_value("--bytes")));
        } else if (arg == "--block") {
            cfg.dma.block_bytes = static_cast<std::size_t>(parse_u64(need_value("--block")));
        } else if (arg == "--sample-rate") {
            cfg.sample_rate_hz = checked_u32(parse_u64(need_value("--sample-rate")), "--sample-rate");
        } else if (arg == "--freq") {
            cfg.rx_lo_hz = parse_u64(need_value("--freq"));
        } else if (arg == "--gain") {
            cfg.rx_gain_db = checked_u32(parse_u64(need_value("--gain")), "--gain");
        } else if (arg == "--agc") {
            cfg.agc_mode = checked_u32(parse_u64(need_value("--agc")), "--agc");
        } else if (arg == "--channel-enable") {
            cfg.channel_enable = checked_u32(parse_u64(need_value("--channel-enable")), "--channel-enable");
        } else if (arg == "--dma-mode") {
            cfg.dma_mode = checked_u32(parse_u64(need_value("--dma-mode")), "--dma-mode");
        } else if (arg == "--rx-mode") {
            cfg.rx_mode = checked_u32(parse_u64(need_value("--rx-mode")), "--rx-mode");
        } else if (arg == "--ctrl-timeout") {
            cfg.ctrl_timeout_sec = parse_double(need_value("--ctrl-timeout"));
        } else if (arg == "--dma-timeout") {
            cfg.dma.timeout_sec = parse_double(need_value("--dma-timeout"));
        } else if (arg == "--hold-on-error") {
            cfg.hold_on_error_sec = parse_double(need_value("--hold-on-error"));
        } else if (arg == "--out") {
            cfg.out_file = need_value("--out");
        } else if (arg == "--cs16-out") {
            cfg.cs16_out_file = need_value("--cs16-out");
        } else if (arg == "--keep-dma-mode") {
            cfg.keep_dma_mode = true;
        } else if (arg == "--no-config-rf") {
            cfg.config_rf = false;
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
        throw std::runtime_error("--bytes must be non-zero");
    if (cfg.dma.block_bytes == 0 || cfg.dma.block_bytes > embedded_iqtaxi::kMaxDmaBlockBytes)
        throw std::runtime_error("--block must be 1..4194304");
    if (cfg.dma.block_bytes <= kIqtaxiHeaderBytes ||
        ((cfg.dma.block_bytes - kIqtaxiHeaderBytes) % 8) != 0)
        throw std::runtime_error("--block must be larger than 16 and make block-16 8-byte aligned");
    if ((cfg.capture_bytes % cfg.dma.block_bytes) != 0)
        throw std::runtime_error("--bytes must be a multiple of --block for stream-mode DMA capture");

    return cfg;
}

void configure_rx_path(embedded_iqtaxi::ControlClient& ctrl, const CaptureConfig& cfg)
{
    const std::uint32_t dma_payload_bytes =
        checked_u32(static_cast<std::uint64_t>(cfg.dma.block_bytes - kIqtaxiHeaderBytes),
                    "--block payload");
    const std::uint32_t dma_payload_samples = dma_payload_bytes / 4u;

    ctrl.poke32(CUSTOM_SET_STOP_RX, 1u);
    ctrl.poke32(CUSTOM_SET_RX_MODE_EXIT, 1u);
    ctrl.poke32(CUSTOM_SET_DMA_MODE, cfg.dma_mode);
    ctrl.poke32(CUSTOM_SET_CHANNEL_ENABLE_ADDR, cfg.channel_enable);
    ctrl.poke32(CUSTOM_SET_RX_SAMPLE_NUMS_ADDR, dma_payload_samples);
    ctrl.poke32(CUSTOM_SET_RX_MAX_PACKET_BYTES, dma_payload_bytes);

    if (cfg.config_rf) {
        ctrl.poke32(CUSTOM_SET_SAMPLE_RATE_DY, cfg.sample_rate_hz);
        ctrl.poke64(CUSTOM_SET_RX_CH1_LO_FREQ_ADDR, cfg.rx_lo_hz);
        if (cfg.agc_mode != 0u)
            ctrl.poke32(CUSTOM_SET_RX_CH1_AGC_MODE_ADDR, cfg.agc_mode);
        else
            ctrl.poke32(CUSTOM_SET_RX_CH1_GAIN_ADDR, cfg.rx_gain_db);
    }

    ctrl.poke32(CUSTOM_SET_RX_MODE, cfg.rx_mode);
}

void stop_rx_path(embedded_iqtaxi::ControlClient& ctrl, const CaptureConfig& cfg) noexcept
{
    try {
        ctrl.poke32(CUSTOM_SET_STOP_RX, 1u);
        ctrl.poke32(CUSTOM_SET_RX_MODE_EXIT, 1u);
        if (!cfg.keep_dma_mode)
            ctrl.poke32(CUSTOM_SET_DMA_MODE, 0u);
    } catch (...) {
    }
}

void quiesce_rx_path_before_dma_reset(embedded_iqtaxi::ControlClient& ctrl,
                                      const CaptureConfig& cfg) noexcept
{
    try {
        ctrl.poke32(CUSTOM_SET_STOP_RX, 1u);
        ctrl.poke32(CUSTOM_SET_RX_MODE_EXIT, 1u);
        ctrl.poke32(CUSTOM_SET_DMA_MODE, cfg.dma_mode);
    } catch (...) {
    }
}

} // namespace

int main(int argc, char** argv)
{
    try {
        const CaptureConfig cfg = parse_args(argc, argv);

        std::signal(SIGINT, on_signal);
        std::signal(SIGTERM, on_signal);

        embedded_iqtaxi::ControlClient ctrl(cfg.ctrl_host, cfg.ctrl_port, cfg.ctrl_timeout_sec);
        ctrl.open();
        quiesce_rx_path_before_dma_reset(ctrl, cfg);

        embedded_iqtaxi::AxiDmaChannel dma(cfg.dma);
        dma.open();
        if (cfg.dump_regs)
            dma.dump_regs();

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

        bool rx_path_started = false;
        try {
            configure_rx_path(ctrl, cfg);
            rx_path_started = true;
            ctrl.poke32(CUSTOM_SET_START_RX, 1u);

            while (captured < cfg.capture_bytes && !g_stop) {
                const std::size_t chunk =
                    std::min(cfg.dma.block_bytes, cfg.capture_bytes - captured);
                dma.receive(chunk);
                const std::uint8_t* data = dma.rx_buffer();
                if (out) {
                    out.write(reinterpret_cast<const char*>(data), static_cast<std::streamsize>(chunk));
                    if (!out)
                        throw std::runtime_error("failed while writing output file");
                }
                if (cs16_out) {
                    const std::size_t payload_bytes = chunk - kIqtaxiHeaderBytes;
                    cs16_out.write(reinterpret_cast<const char*>(data + kIqtaxiHeaderBytes),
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
            if (rx_path_started)
                stop_rx_path(ctrl, cfg);
            throw;
        }
        std::cout << "\n";

        stop_rx_path(ctrl, cfg);

        std::cout << "RX capture complete: " << captured << " DMA bytes";
        if (!cfg.out_file.empty())
            std::cout << " -> " << cfg.out_file;
        if (!cfg.cs16_out_file.empty()) {
            const std::size_t blocks = captured / cfg.dma.block_bytes;
            const std::size_t cs16_bytes = captured - blocks * kIqtaxiHeaderBytes;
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
