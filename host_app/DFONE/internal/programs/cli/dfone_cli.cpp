#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>

#include "dfone/internal/dfone_host.hpp"

namespace {

void print_usage(const char *prog)
{
    std::cout
        << "Usage:\n"
        << "  " << prog << " status [options]\n"
        << "  " << prog << " calibrate-once [options]\n"
        << "  " << prog << " capture-once [options]\n\n"
        << "  " << prog << " record-iq [options]\n\n"
        << "Options:\n"
        << "  --device-ip <ip>\n"
        << "  --cmd-port <port>\n"
        << "  --data-port <port>\n"
        << "  --sample-rate <hz>\n"
        << "  --ref-clock-source <0-3>  0=default, 1=external\n"
        << "  --rx-gain <db>\n"
        << "  --rx-lo <hz>\n"
        << "  --tx-lo <hz>\n"
        << "  --tx-atten <db>\n"
        << "  --tx-cal-source <0|1>  0=ZC sequence, 1=tone\n"
        << "  --output <path>  explicitly save captured IQ to .cs16\n"
        << "  --samples <count>\n"
        << "  --record-channels <1|2|4>\n"
        << "  --record-mb <mb>  multiple of 4; max depends on FPGA SSD status\n";
}

bool parse_u16(const std::string &text, std::uint16_t &value)
{
    char *end = nullptr;
    const unsigned long parsed = std::strtoul(text.c_str(), &end, 10);
    if (end == nullptr || *end != '\0' || parsed > 0xffffUL) {
        return false;
    }

    value = static_cast<std::uint16_t>(parsed);
    return true;
}

bool parse_u32(const std::string &text, std::uint32_t &value)
{
    char *end = nullptr;
    const unsigned long parsed = std::strtoul(text.c_str(), &end, 10);
    if (end == nullptr || *end != '\0' || parsed > 0xffffffffUL) {
        return false;
    }

    value = static_cast<std::uint32_t>(parsed);
    return true;
}

bool parse_u64(const std::string &text, std::uint64_t &value)
{
    char *end = nullptr;
    value = std::strtoull(text.c_str(), &end, 10);
    return end != nullptr && *end == '\0';
}

bool parse_size(const std::string &text, std::size_t &value)
{
    char *end = nullptr;
    const unsigned long long parsed = std::strtoull(text.c_str(), &end, 10);
    if (end == nullptr || *end != '\0') {
        return false;
    }

    value = static_cast<std::size_t>(parsed);
    return true;
}

std::string phase_array_to_string(const std::array<std::int16_t, dfone::kPhaseCompCount> &phase)
{
    std::ostringstream oss;
    for (std::size_t i = 0; i < phase.size(); ++i) {
        if (i != 0) {
            oss << ',';
        }
        oss << phase[i];
    }
    return oss.str();
}

}  // namespace

int main(int argc, char **argv)
{
    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }

    const std::string command = argv[1];
    dfone::DeviceEndpoint endpoint;
    dfone::StreamConfig stream_config;
    dfone::CaptureRequest capture_request;
    dfone::RecordRequest record_request;

    for (int i = 2; i < argc; ++i) {
        const std::string arg = argv[i];
        if (i + 1 >= argc) {
            std::cerr << "missing value for " << arg << '\n';
            return 1;
        }

        const std::string value = argv[++i];
        if (arg == "--device-ip") {
            endpoint.device_ip = value.c_str();
        } else if (arg == "--cmd-port") {
            if (!parse_u16(value, endpoint.command_port)) {
                std::cerr << "invalid cmd port: " << value << '\n';
                return 1;
            }
        } else if (arg == "--data-port") {
            if (!parse_u16(value, endpoint.data_port)) {
                std::cerr << "invalid data port: " << value << '\n';
                return 1;
            }
        } else if (arg == "--sample-rate") {
            if (!parse_u32(value, stream_config.sample_rate_hz)) {
                std::cerr << "invalid sample rate: " << value << '\n';
                return 1;
            }
        } else if (arg == "--ref-clock-source") {
            if (!parse_u32(value, stream_config.ref_clock_source) ||
                stream_config.ref_clock_source > 3U) {
                std::cerr << "invalid reference clock source: " << value << '\n';
                return 1;
            }
        } else if (arg == "--rx-gain") {
            if (!parse_u32(value, stream_config.rx_gain_db)) {
                std::cerr << "invalid rx gain: " << value << '\n';
                return 1;
            }
        } else if (arg == "--rx-lo") {
            if (!parse_u64(value, stream_config.rx_lo_hz)) {
                std::cerr << "invalid rx lo: " << value << '\n';
                return 1;
            }
        } else if (arg == "--tx-lo") {
            if (!parse_u64(value, stream_config.tx_lo_hz)) {
                std::cerr << "invalid tx lo: " << value << '\n';
                return 1;
            }
        } else if (arg == "--tx-atten") {
            if (!parse_u32(value, stream_config.tx_atten_db)) {
                std::cerr << "invalid tx attenuation: " << value << '\n';
                return 1;
            }
        } else if (arg == "--tx-cal-source") {
            if (!parse_u32(value, stream_config.tx_cal_source) ||
                stream_config.tx_cal_source > 1U) {
                std::cerr << "invalid tx calibration source: " << value << '\n';
                return 1;
            }
        } else if (arg == "--output") {
            capture_request.output_path = value.c_str();
            capture_request.save_to_file = true;
        } else if (arg == "--samples") {
            if (!parse_size(value, capture_request.sample_count)) {
                std::cerr << "invalid sample count: " << value << '\n';
                return 1;
            }
        } else if (arg == "--record-channels") {
            std::uint32_t channels = 0;
            if (!parse_u32(value, channels) ||
                (channels != 1U && channels != 2U && channels != 4U)) {
                std::cerr << "invalid record channel count: " << value << '\n';
                return 1;
            }
            record_request.channel_mask =
                channels == 1U ? 0x1U : (channels == 2U ? 0x3U : 0xFU);
        } else if (arg == "--record-mb") {
            if (!parse_u32(value, record_request.length_mb)) {
                std::cerr << "invalid record length MB: " << value << '\n';
                return 1;
            }
        } else {
            std::cerr << "unknown option: " << arg << '\n';
            return 1;
        }
    }

    if (capture_request.save_to_file) {
        record_request.output_path = capture_request.output_path;
    }

    dfone::DfOneHost host(endpoint);
    if (!host.initialize()) {
        return 2;
    }

    if (!host.apply_stream_config(stream_config)) {
        host.shutdown();
        return 3;
    }

    if (command == "status") {
        std::cout << host.describe_state() << '\n';
        host.shutdown();
        return 0;
    }

    if (command == "capture-once") {
        const bool ok = host.capture_once(capture_request);
        host.shutdown();
        return ok ? 0 : 4;
    }

    if (command == "record-iq") {
        const bool ok = host.record_iq(record_request);
        host.shutdown();
        return ok ? 0 : 7;
    }

    if (command == "calibrate-once") {
        const bool ok = host.run_calibration_once(capture_request);
        if (ok) {
            const auto &cal = host.last_calibration();
            std::cout << "internal_phase=" << phase_array_to_string(cal.internal_phase) << '\n';
            std::cout << "external_phase=" << phase_array_to_string(cal.external_phase) << '\n';
            std::cout << "switch_phase_delta=" << phase_array_to_string(cal.switch_phase_delta)
                      << '\n';
        }
        host.shutdown();
        return ok ? 0 : 5;
    }

    print_usage(argv[0]);
    host.shutdown();
    return 1;
}
