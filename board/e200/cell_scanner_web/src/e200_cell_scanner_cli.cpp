#include <embedded_iqtaxi/device.hpp>

#include "bsd_scanner/cellular_backend_api.h"

#include <algorithm>
#include <chrono>
#include <csignal>
#include <cmath>
#include <cstdint>
#include <ctime>
#include <dlfcn.h>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace {

constexpr std::uint16_t kRxMagic = 0x5503u;
constexpr std::uint8_t kRxSid = 0xA0u;
constexpr std::size_t kHeaderBytes = embedded_iqtaxi::kIqtaxiDmaHeaderBytes;
constexpr std::size_t kMaxDmaBytes = embedded_iqtaxi::kMaxDmaBlockBytes;
constexpr std::size_t kMaxCaptureBytes = 32u * 1024u * 1024u;
constexpr float kCs16Scale = 1.0F / 32768.0F;

volatile std::sig_atomic_t g_stop = 0;

void on_signal(int)
{
    g_stop = 1;
}

enum class Rat { nr, lte };

struct Config {
    Rat rat = Rat::nr;
    std::uint32_t sample_rate_hz = 30720000u;
    std::uint64_t rx_lo_hz = 2400000000ull;
    std::uint32_t rx_gain_db = 20u;
    std::uint32_t agc_mode = 0u;
    std::string backend_path = "/usr/lib/bsd_cellular_backend.so";
    std::string ctrl_host = "127.0.0.1";
    std::uint16_t ctrl_port = 49208u;
    std::string dma_device = "/dev/my-axi-dma-driver_10";
    std::size_t block_bytes = 0u;
    std::uint32_t capture_blocks = 4u;
    std::uint32_t attempts = 3u;
    double ctrl_timeout_sec = 25.0;
    double dma_timeout_sec = 10.0;
    std::uint64_t settle_ms = 0u;
    bool config_rf = true;
    bool dump_regs = false;
};

struct PacketHeader {
    std::uint16_t magic = 0;
    std::uint16_t seq = 0;
    std::uint8_t sid = 0;
    std::uint32_t packet_len = 0;
    std::uint64_t timestamp = 0;
};

struct CaptureStats {
    std::uint64_t blocks = 0;
    std::uint64_t header_errors = 0;
    std::uint64_t sequence_errors = 0;
    std::uint64_t timestamp_errors = 0;
    std::uint64_t first_tick = 0;
    std::uint16_t first_seq = 0;
    std::uint16_t last_seq = 0;
    long double power_sum = 0.0L;
    std::uint64_t power_components = 0;
    std::int32_t peak_abs = 0;
    bool have_first = false;
};

std::uint64_t parse_u64(const char* value, const char* name)
{
    std::size_t pos = 0;
    const std::string text(value);
    const auto parsed = std::stoull(text, &pos, 0);
    if (pos != text.size())
        throw std::runtime_error(std::string("invalid ") + name + ": " + text);
    return parsed;
}

double parse_positive_double(const char* value, const char* name)
{
    std::size_t pos = 0;
    const std::string text(value);
    const double parsed = std::stod(text, &pos);
    if (pos != text.size() || parsed <= 0.0)
        throw std::runtime_error(std::string("invalid positive ") + name + ": " + text);
    return parsed;
}

std::uint32_t checked_u32(std::uint64_t value, const char* name)
{
    if (value > 0xffffffffull)
        throw std::runtime_error(std::string(name) + " is too large");
    return static_cast<std::uint32_t>(value);
}

std::uint32_t parse_msps(const char* value)
{
    const double msps = parse_positive_double(value, "sample-rate-msps");
    const double hz = msps * 1000000.0;
    if (hz > 4294967295.0)
        throw std::runtime_error("sample-rate-msps is too large");
    return static_cast<std::uint32_t>(hz + 0.5);
}

std::size_t parse_size(const char* value, const char* name)
{
    const auto parsed = parse_u64(value, name);
    if (parsed > static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max()))
        throw std::runtime_error(std::string(name) + " is too large");
    return static_cast<std::size_t>(parsed);
}

void usage(const char* argv0)
{
    std::cerr
        << "Usage: " << argv0 << " --rat nr|lte [options]\n\n"
        << "Capture several IQTAXI DMA blocks, then try bounded 20 ms MIB windows.\n"
        << "Output is JSON Lines: one event per line, followed by a metrics result.\n\n"
        << "Options:\n"
        << "  --rat nr|lte           RAT, default nr\n"
        << "  --backend PATH         decoder .so, default /usr/lib/bsd_cellular_backend.so\n"
        << "  --sample-rate HZ       default NR 30720000, LTE 1920000\n"
        << "  --sample-rate-msps V   sample rate in MSPS, e.g. 30.72\n"
        << "  --freq HZ              RX LO, default 2400000000\n"
        << "  --gain DB              manual RX gain, default 20\n"
        << "  --agc MODE             0 manual, 1 slow, 2 fast\n"
        << "  --block-bytes BYTES    DMA packet size; auto 1 MiB or 4 MiB\n"
        << "  --capture-blocks N     packets captured before decoding, default 4, max 8\n"
        << "  --attempts N           evenly spaced 20 ms decode windows, default 3\n"
        << "  --ctrl-host HOST       control server, default 127.0.0.1\n"
        << "  --ctrl-port PORT       control UDP port, default 49208\n"
        << "  --device PATH          DMA node, default /dev/my-axi-dma-driver_10\n"
        << "  --ctrl-timeout SEC     control timeout, default 25\n"
        << "  --dma-timeout SEC      per-block DMA timeout, default 10\n"
        << "  --settle-ms MS         wait after RX start, default 0\n"
        << "  --no-config-rf         leave AD9361 settings unchanged\n"
        << "  --dump-regs            dump AXI DMA registers before capture\n"
        << "  -h, --help             show this help\n";
}

Config parse_args(int argc, char** argv)
{
    Config cfg;
    bool sample_rate_explicit = false;
    for (int i = 1; i < argc; ++i) {
        const std::string arg(argv[i]);
        auto need_value = [&](const char* option) -> const char* {
            if (i + 1 >= argc)
                throw std::runtime_error(std::string(option) + " requires a value");
            return argv[++i];
        };

        if (arg == "--rat") {
            const std::string rat(need_value("--rat"));
            if (rat == "nr") cfg.rat = Rat::nr;
            else if (rat == "lte") cfg.rat = Rat::lte;
            else throw std::runtime_error("--rat must be nr or lte");
        } else if (arg == "--backend") {
            cfg.backend_path = need_value("--backend");
        } else if (arg == "--sample-rate") {
            cfg.sample_rate_hz = checked_u32(parse_u64(need_value("--sample-rate"), "sample-rate"), "sample-rate");
            sample_rate_explicit = true;
        } else if (arg == "--sample-rate-msps") {
            cfg.sample_rate_hz = parse_msps(need_value("--sample-rate-msps"));
            sample_rate_explicit = true;
        } else if (arg == "--freq") {
            cfg.rx_lo_hz = parse_u64(need_value("--freq"), "freq");
        } else if (arg == "--gain") {
            cfg.rx_gain_db = checked_u32(parse_u64(need_value("--gain"), "gain"), "gain");
        } else if (arg == "--agc") {
            cfg.agc_mode = checked_u32(parse_u64(need_value("--agc"), "agc"), "agc");
        } else if (arg == "--block-bytes") {
            cfg.block_bytes = parse_size(need_value("--block-bytes"), "block-bytes");
        } else if (arg == "--capture-blocks") {
            cfg.capture_blocks = checked_u32(
                parse_u64(need_value("--capture-blocks"), "capture-blocks"), "capture-blocks");
        } else if (arg == "--attempts") {
            cfg.attempts = checked_u32(parse_u64(need_value("--attempts"), "attempts"), "attempts");
        } else if (arg == "--ctrl-host") {
            cfg.ctrl_host = need_value("--ctrl-host");
        } else if (arg == "--ctrl-port") {
            cfg.ctrl_port = static_cast<std::uint16_t>(checked_u32(
                parse_u64(need_value("--ctrl-port"), "ctrl-port"), "ctrl-port"));
        } else if (arg == "--device") {
            cfg.dma_device = need_value("--device");
        } else if (arg == "--ctrl-timeout") {
            cfg.ctrl_timeout_sec = parse_positive_double(need_value("--ctrl-timeout"), "ctrl-timeout");
        } else if (arg == "--dma-timeout") {
            cfg.dma_timeout_sec = parse_positive_double(need_value("--dma-timeout"), "dma-timeout");
        } else if (arg == "--settle-ms") {
            cfg.settle_ms = parse_u64(need_value("--settle-ms"), "settle-ms");
        } else if (arg == "--no-config-rf") {
            cfg.config_rf = false;
        } else if (arg == "--dump-regs") {
            cfg.dump_regs = true;
        } else if (arg == "-h" || arg == "--help") {
            usage(argv[0]);
            std::exit(0);
        } else {
            usage(argv[0]);
            throw std::runtime_error("unknown option: " + arg);
        }
    }

    if (!sample_rate_explicit && cfg.rat == Rat::lte)
        cfg.sample_rate_hz = 1920000u;
    if (cfg.rx_lo_hz == 0u)
        throw std::runtime_error("--freq must be positive");
    if (cfg.agc_mode > 2u)
        throw std::runtime_error("--agc must be 0, 1 or 2");
    if (cfg.capture_blocks == 0u || cfg.capture_blocks > 8u)
        throw std::runtime_error("--capture-blocks must be in 1..8");
    if (cfg.attempts == 0u || cfg.attempts > 16u)
        throw std::runtime_error("--attempts must be in 1..16");
    if (cfg.rat == Rat::nr && cfg.sample_rate_hz != 7680000u &&
        cfg.sample_rate_hz != 30720000u && cfg.sample_rate_hz != 61440000u)
        throw std::runtime_error("NR sample rate must be 7.68, 30.72 or 61.44 MSPS");
    if (cfg.rat == Rat::lte && cfg.sample_rate_hz != 1920000u && cfg.sample_rate_hz != 61440000u)
        throw std::runtime_error("LTE sample rate must be 1.92 or 61.44 MSPS");
    return cfg;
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
    const auto value = static_cast<std::uint16_t>(data[0]) |
                       (static_cast<std::uint16_t>(data[1]) << 8);
    return static_cast<std::int16_t>(value);
}

PacketHeader parse_header(const std::uint8_t* data)
{
    const std::uint32_t word0 = read_le32(data);
    const std::uint32_t word1 = read_le32(data + 4);
    PacketHeader header;
    header.sid = static_cast<std::uint8_t>(word0 >> 24);
    header.packet_len = word0 & 0x00ffffffu;
    header.magic = static_cast<std::uint16_t>(word1 >> 16);
    header.seq = static_cast<std::uint16_t>(word1 & 0xffffu);
    header.timestamp = read_le64(data + 8);
    return header;
}

std::string json_escape(const std::string& value)
{
    std::string escaped;
    escaped.reserve(value.size() + 8u);
    for (const unsigned char character : value) {
        switch (character) {
        case '"': escaped += "\\\""; break;
        case '\\': escaped += "\\\\"; break;
        case '\n': escaped += "\\n"; break;
        case '\r': escaped += "\\r"; break;
        case '\t': escaped += "\\t"; break;
        default:
            if (character < 0x20u) escaped += '?';
            else escaped += static_cast<char>(character);
        }
    }
    return escaped;
}

const char* event_type_name(bsd_cellular_event_type_v1 type)
{
    switch (type) {
    case BSD_CELLULAR_EVENT_PROGRESS: return "PROGRESS";
    case BSD_CELLULAR_EVENT_MIB: return "MIB";
    case BSD_CELLULAR_EVENT_SIB: return "SIB";
    case BSD_CELLULAR_EVENT_NEIGHBOR: return "NEIGHBOR";
    case BSD_CELLULAR_EVENT_TRANSPORT: return "TRANSPORT";
    case BSD_CELLULAR_EVENT_COMPLETE: return "COMPLETE";
    case BSD_CELLULAR_EVENT_ERROR: return "ERROR";
    }
    return "UNKNOWN";
}

void print_event(const bsd_cellular_backend_api_v1* api,
                 bsd_cellular_event_handle_v1 event,
                 bsd_cellular_event_type_v1 type,
                 std::uint32_t attempt,
                 std::size_t window_offset_samples)
{
    std::map<std::string, std::string> fields;
    for (std::uint32_t index = 0; index < api->event_field_count(event); ++index) {
        const char* name = nullptr;
        const char* value = nullptr;
        if (api->event_field(event, index, &name, &value) == BSD_CELLULAR_OK && name != nullptr)
            fields[name] = value == nullptr ? "" : value;
    }

    std::cout << "{\"event\":\"" << event_type_name(type)
              << "\",\"attempt\":" << attempt
              << ",\"window_offset_samples\":" << window_offset_samples;
    for (const auto& field : fields)
        std::cout << ",\"" << json_escape(field.first) << "\":\""
                  << json_escape(field.second) << "\"";
    std::cout << "}\n";
}

std::uint64_t read_peak_rss_kb()
{
    std::ifstream status("/proc/self/status");
    std::string line;
    while (std::getline(status, line)) {
        if (line.compare(0, 6, "VmHWM:") == 0) {
            std::istringstream value_stream(line.substr(6));
            std::uint64_t value = 0;
            value_stream >> value;
            return value;
        }
    }
    return 0;
}

double process_cpu_seconds()
{
    timespec value {};
    if (clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &value) != 0) return 0.0;
    return static_cast<double>(value.tv_sec) + static_cast<double>(value.tv_nsec) / 1e9;
}

struct BackendLibrary {
    void* handle = nullptr;
    const bsd_cellular_backend_api_v1* api = nullptr;

    BackendLibrary() = default;
    BackendLibrary(const BackendLibrary&) = delete;
    BackendLibrary& operator=(const BackendLibrary&) = delete;
    BackendLibrary(BackendLibrary&& other) noexcept
        : handle(other.handle), api(other.api)
    {
        other.handle = nullptr;
        other.api = nullptr;
    }
    BackendLibrary& operator=(BackendLibrary&& other) noexcept
    {
        if (this != &other) {
            if (handle != nullptr) dlclose(handle);
            handle = other.handle;
            api = other.api;
            other.handle = nullptr;
            other.api = nullptr;
        }
        return *this;
    }

    ~BackendLibrary()
    {
        if (handle != nullptr) dlclose(handle);
    }
};

BackendLibrary load_backend(const std::string& path)
{
    BackendLibrary library;
    library.handle = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (library.handle == nullptr)
        throw std::runtime_error(std::string("dlopen ") + path + ": " + dlerror());
    dlerror();
    void* symbol = dlsym(library.handle, "bsd_cellular_backend_get_api");
    const char* error = dlerror();
    if (error != nullptr || symbol == nullptr)
        throw std::runtime_error(std::string("dlsym bsd_cellular_backend_get_api: ") +
                                 (error == nullptr ? "symbol not found" : error));
    const auto get_api = reinterpret_cast<bsd_cellular_backend_get_api_fn>(symbol);
    library.api = get_api(BSD_CELLULAR_BACKEND_ABI_V1);
    if (library.api == nullptr)
        throw std::runtime_error("decoder backend rejected ABI v1");
    if (library.api->abi_version != BSD_CELLULAR_BACKEND_ABI_V1)
        throw std::runtime_error("decoder backend ABI version mismatch");
    return library;
}

const char* rat_name(Rat rat)
{
    return rat == Rat::nr ? "NR" : "LTE";
}

} // namespace

int main(int argc, char** argv)
{
    try {
        const Config cfg = parse_args(argc, argv);
        std::signal(SIGINT, on_signal);
        std::signal(SIGTERM, on_signal);

        const double wall_start = std::chrono::duration<double>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
        const double cpu_start = process_cpu_seconds();
        BackendLibrary library = load_backend(cfg.backend_path);

        bsd_cellular_backend_config_v1 backend_config{};
        backend_config.struct_size = sizeof(backend_config);
        backend_config.rat = cfg.rat == Rat::nr ? BSD_CELLULAR_NR : BSD_CELLULAR_LTE;
        backend_config.sample_rate_hz = static_cast<double>(cfg.sample_rate_hz);
        backend_config.initial_center_frequency_hz = static_cast<double>(cfg.rx_lo_hz);

        struct BackendGuard {
            const bsd_cellular_backend_api_v1* api;
            bsd_cellular_backend_handle_v1 handle;
            ~BackendGuard() { if (handle != nullptr) api->destroy(handle); }
        };

        auto create_backend = [&]() -> bsd_cellular_backend_handle_v1 {
            bsd_cellular_backend_handle_v1 backend = nullptr;
            const auto status = library.api->create(&backend_config, &backend);
            if (status != BSD_CELLULAR_OK || backend == nullptr)
                throw std::runtime_error("decoder create failed or configuration is unsupported");
            return backend;
        };

        bsd_cellular_capture_request_v1 request{};
        std::string capture_purpose;
        {
            BackendGuard probe{library.api, create_backend()};
            request.struct_size = sizeof(request);
            if (library.api->next_capture(probe.handle, &request) != BSD_CELLULAR_OK)
                throw std::runtime_error("decoder next_capture failed");
            capture_purpose = request.purpose_utf8 == nullptr ? "" : request.purpose_utf8;
        }
        const std::size_t sample_count = request.sample_count;
        if (sample_count == 0u)
            throw std::runtime_error("decoder requested an empty capture");

        const std::size_t one_mib = 1024u * 1024u;
        const std::uint64_t one_window_bytes =
            static_cast<std::uint64_t>(kHeaderBytes) + static_cast<std::uint64_t>(sample_count) * 4u;
        const std::size_t block_bytes = cfg.block_bytes == 0u
            ? (one_window_bytes <= one_mib ? one_mib : kMaxDmaBytes)
            : cfg.block_bytes;
        if (block_bytes <= kHeaderBytes || block_bytes > kMaxDmaBytes ||
            ((block_bytes - kHeaderBytes) % 8u) != 0u)
            throw std::runtime_error("DMA block must be >16, <=4 MiB and block-16 divisible by 8");
        const std::size_t payload_bytes = block_bytes - kHeaderBytes;
        const std::uint64_t total_capture_bytes_u64 =
            static_cast<std::uint64_t>(payload_bytes) * cfg.capture_blocks;
        if (total_capture_bytes_u64 > kMaxCaptureBytes)
            throw std::runtime_error("raw capture exceeds the 32 MiB safety limit");
        const std::size_t total_capture_bytes = static_cast<std::size_t>(total_capture_bytes_u64);
        if (total_capture_bytes / 4u < sample_count)
            throw std::runtime_error("--capture-blocks does not contain one complete 20 ms window");

        embedded_iqtaxi::DeviceConfig device_config;
        device_config.ctrl_host = cfg.ctrl_host;
        device_config.ctrl_port = cfg.ctrl_port;
        device_config.ctrl_timeout_sec = cfg.ctrl_timeout_sec;
        device_config.dma.device = cfg.dma_device;
        device_config.dma.block_bytes = block_bytes;
        device_config.dma.timeout_sec = cfg.dma_timeout_sec;

        embedded_iqtaxi::RxConfig rx_config;
        rx_config.sample_rate_hz = cfg.sample_rate_hz;
        rx_config.rx_lo_hz = cfg.rx_lo_hz;
        rx_config.rx_gain_db = cfg.rx_gain_db;
        rx_config.agc_mode = cfg.agc_mode;
        rx_config.config_rf = cfg.config_rf;

        std::vector<std::uint8_t> raw_payload;
        raw_payload.reserve(total_capture_bytes);
        std::vector<std::uint64_t> block_timestamps;
        block_timestamps.reserve(cfg.capture_blocks);
        CaptureStats capture_stats;
        bool discontinuity = false;
        std::uint64_t expected_timestamp = 0;
        std::uint16_t expected_seq = 0;

        const double capture_wall_start = std::chrono::duration<double>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
        embedded_iqtaxi::EmbeddedIqtaxiDevice device(device_config);
        device.open();
        if (cfg.dump_regs) device.dump_dma_regs();
        device.configure_rx(rx_config);
        device.start_rx();
        if (cfg.settle_ms != 0u)
            std::this_thread::sleep_for(std::chrono::milliseconds(cfg.settle_ms));
        while (capture_stats.blocks < cfg.capture_blocks && !g_stop) {
            const std::uint8_t* data = device.recv_rx_block(device.block_bytes());
            const PacketHeader header = parse_header(data);
            const std::size_t payload_samples = payload_bytes / 4u;
            if (header.magic != kRxMagic || header.sid != kRxSid ||
                header.packet_len != device.block_bytes()) {
                ++capture_stats.header_errors;
                discontinuity = true;
            }
            if (!capture_stats.have_first) {
                capture_stats.have_first = true;
                capture_stats.first_tick = header.timestamp;
                capture_stats.first_seq = header.seq;
                expected_seq = static_cast<std::uint16_t>(header.seq + 1u);
            } else {
                if (header.seq != expected_seq) {
                    ++capture_stats.sequence_errors;
                    discontinuity = true;
                }
                expected_seq = static_cast<std::uint16_t>(header.seq + 1u);
                if (header.timestamp != expected_timestamp) {
                    ++capture_stats.timestamp_errors;
                    discontinuity = true;
                }
            }
            expected_timestamp = header.timestamp + payload_samples;
            capture_stats.last_seq = header.seq;
            block_timestamps.push_back(header.timestamp);
            const std::uint8_t* payload = data + kHeaderBytes;
            raw_payload.insert(raw_payload.end(), payload, payload + payload_bytes);
            ++capture_stats.blocks;
        }
        device.stop_rx();
        const double capture_wall_end = std::chrono::duration<double>(
            std::chrono::steady_clock::now().time_since_epoch()).count();

        if (g_stop)
            return 130;
        if (raw_payload.size() != total_capture_bytes)
            throw std::runtime_error("capture stopped before all requested DMA blocks arrived");

        constexpr std::size_t power_sample_stride = 16u;
        for (std::size_t offset = 0; offset + 3u < raw_payload.size();
             offset += 4u * power_sample_stride) {
            const std::int16_t i_sample = read_le16s(raw_payload.data() + offset);
            const std::int16_t q_sample = read_le16s(raw_payload.data() + offset + 2u);
            capture_stats.power_sum += static_cast<long double>(i_sample) * i_sample;
            capture_stats.power_sum += static_cast<long double>(q_sample) * q_sample;
            capture_stats.power_components += 2u;
            capture_stats.peak_abs = std::max(capture_stats.peak_abs,
                                               std::abs(static_cast<std::int32_t>(i_sample)));
            capture_stats.peak_abs = std::max(capture_stats.peak_abs,
                                               std::abs(static_cast<std::int32_t>(q_sample)));
        }

        const std::size_t captured_samples = raw_payload.size() / 4u;
        const std::size_t max_window_offset = captured_samples - sample_count;
        struct DecodeWindow {
            std::size_t offset = 0u;
            std::uint64_t first_tick = 0u;
        };
        std::vector<DecodeWindow> decode_windows;
        const std::size_t payload_samples = payload_bytes / 4u;
        if (payload_samples >= sample_count) {
            const std::uint32_t count = std::min(cfg.attempts, cfg.capture_blocks);
            const std::size_t within_block_offset = (payload_samples - sample_count) / 2u;
            for (std::uint32_t index = 0u; index < count; ++index) {
                const std::uint32_t block_index = count == 1u ? 0u :
                    static_cast<std::uint32_t>((static_cast<std::uint64_t>(cfg.capture_blocks - 1u) * index) /
                                               (count - 1u));
                decode_windows.push_back({static_cast<std::size_t>(block_index) * payload_samples +
                                              within_block_offset,
                                          block_timestamps[block_index] + within_block_offset});
            }
        } else {
            const std::uint32_t count = static_cast<std::uint32_t>(std::min<std::uint64_t>(
                cfg.attempts, static_cast<std::uint64_t>(max_window_offset) + 1u));
            for (std::uint32_t index = 0u; index < count; ++index) {
                const std::size_t offset = count == 1u ? 0u :
                    static_cast<std::size_t>((static_cast<std::uint64_t>(max_window_offset) * index) /
                                             (count - 1u));
                decode_windows.push_back({offset, capture_stats.first_tick + offset});
            }
        }
        const std::uint32_t attempts_planned = static_cast<std::uint32_t>(decode_windows.size());
        std::vector<bsd_cellular_iq_v1> samples(sample_count);
        bool mib_seen = false;
        std::uint32_t attempts_run = 0u;
        std::uint32_t successful_attempt = 0u;
        std::string decoder_last_error;
        for (std::uint32_t attempt = 1u; attempt <= attempts_planned && !g_stop; ++attempt) {
            const DecodeWindow& decode_window = decode_windows[attempt - 1u];
            const std::size_t window_offset = decode_window.offset;
            const double convert_begin = std::chrono::duration<double>(
                std::chrono::steady_clock::now().time_since_epoch()).count();
            const std::uint8_t* window = raw_payload.data() + window_offset * 4u;
            for (std::size_t index = 0; index < sample_count; ++index) {
                samples[index].i = static_cast<float>(read_le16s(window + index * 4u)) * kCs16Scale;
                samples[index].q = static_cast<float>(read_le16s(window + index * 4u + 2u)) * kCs16Scale;
            }
            const double convert_end = std::chrono::duration<double>(
                std::chrono::steady_clock::now().time_since_epoch()).count();

            BackendGuard attempt_backend{library.api, create_backend()};
            bsd_cellular_capture_request_v1 attempt_request{};
            attempt_request.struct_size = sizeof(attempt_request);
            if (library.api->next_capture(attempt_backend.handle, &attempt_request) != BSD_CELLULAR_OK ||
                attempt_request.sample_count != sample_count)
                throw std::runtime_error("decoder capture request changed between attempts");

            bsd_cellular_sample_metadata_v1 metadata{};
            metadata.struct_size = sizeof(metadata);
            metadata.first_tick = decode_window.first_tick;
            metadata.epoch = 0u;
            metadata.discontinuity = discontinuity ? 1u : 0u;
            const double decode_wall_start = std::chrono::duration<double>(
                std::chrono::steady_clock::now().time_since_epoch()).count();
            const double decode_cpu_start = process_cpu_seconds();
            const auto consume_status = library.api->consume(attempt_backend.handle,
                                                             samples.data(),
                                                             static_cast<std::uint32_t>(samples.size()),
                                                             &metadata,
                                                             1u);
            const double decode_cpu_end = process_cpu_seconds();
            const double decode_wall_end = std::chrono::duration<double>(
                std::chrono::steady_clock::now().time_since_epoch()).count();

            bool attempt_mib_seen = false;
            bsd_cellular_event_handle_v1 event = nullptr;
            bsd_cellular_event_type_v1 event_type = BSD_CELLULAR_EVENT_PROGRESS;
            while (library.api->poll_event(attempt_backend.handle, &event, &event_type) == BSD_CELLULAR_OK) {
                if (event_type == BSD_CELLULAR_EVENT_MIB) attempt_mib_seen = true;
                print_event(library.api, event, event_type, attempt, window_offset);
                library.api->release_event(event);
                event = nullptr;
            }
            if (library.api->last_error != nullptr) {
                const char* error = library.api->last_error(attempt_backend.handle);
                if (error != nullptr) decoder_last_error = error;
            }
            ++attempts_run;
            std::cout << "{\"event\":\"ATTEMPT_RESULT\",\"attempt\":" << attempt
                      << ",\"window_offset_samples\":" << window_offset
                      << ",\"window_offset_ms\":" << std::fixed << std::setprecision(3)
                      << static_cast<double>(window_offset) * 1000.0 / cfg.sample_rate_hz
                      << ",\"conversion_ms\":" << (convert_end - convert_begin) * 1000.0
                      << ",\"decode_wall_ms\":" << (decode_wall_end - decode_wall_start) * 1000.0
                      << ",\"decode_cpu_ms\":" << (decode_cpu_end - decode_cpu_start) * 1000.0
                      << ",\"mib\":" << (attempt_mib_seen ? "true" : "false") << "}\n";
            if (consume_status == BSD_CELLULAR_OK && attempt_mib_seen) {
                mib_seen = true;
                successful_attempt = attempt;
                break;
            }
        }

        const double wall_end = std::chrono::duration<double>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
        const double cpu_end = process_cpu_seconds();
        const bool pass = mib_seen &&
                          capture_stats.header_errors == 0 &&
                          capture_stats.sequence_errors == 0 &&
                          capture_stats.timestamp_errors == 0;
        const double input_rms_dbfs = capture_stats.power_components == 0u ||
            capture_stats.power_sum <= 0.0L ? -200.0 :
            10.0 * std::log10(static_cast<double>(capture_stats.power_sum /
                (static_cast<long double>(capture_stats.power_components) * 32768.0L * 32768.0L)));
        std::cout << "{\"result\":\"" << (pass ? "PASS" : "CHECK")
                  << "\",\"rat\":\"" << rat_name(cfg.rat)
                  << "\",\"sample_rate_hz\":" << cfg.sample_rate_hz
                  << ",\"center_frequency_hz\":" << std::fixed << std::setprecision(0)
                  << request.center_frequency_hz
                  << ",\"capture_purpose\":\""
                  << json_escape(capture_purpose) << "\""
                  << ",\"requested_samples\":" << sample_count
                  << ",\"captured_samples\":" << captured_samples
                  << ",\"blocks\":" << capture_stats.blocks
                  << ",\"attempts_planned\":" << attempts_planned
                  << ",\"attempts_run\":" << attempts_run
                  << ",\"successful_attempt\":" << successful_attempt
                  << ",\"header_errors\":" << capture_stats.header_errors
                  << ",\"sequence_errors\":" << capture_stats.sequence_errors
                  << ",\"timestamp_errors\":" << capture_stats.timestamp_errors
                  << ",\"input_rms_dbfs\":" << std::fixed << std::setprecision(2)
                  << input_rms_dbfs
                  << ",\"input_peak_abs\":" << capture_stats.peak_abs
                  << ",\"power_sample_stride\":" << power_sample_stride
                  << ",\"capture_wall_ms\":" << std::fixed << std::setprecision(3)
                  << (capture_wall_end - capture_wall_start) * 1000.0
                  << ",\"wall_ms\":" << std::fixed << std::setprecision(3)
                  << (wall_end - wall_start) * 1000.0
                  << ",\"cpu_ms\":" << (cpu_end - cpu_start) * 1000.0
                  << ",\"peak_rss_kb\":" << read_peak_rss_kb() << "}\n";
        if (!pass && !decoder_last_error.empty())
            std::cerr << "decoder_last_error: " << decoder_last_error << '\n';
        return pass ? 0 : 2;
    } catch (const std::exception& error) {
        std::cerr << "e200_cell_scanner_cli: " << error.what() << '\n';
        return 1;
    }
}
