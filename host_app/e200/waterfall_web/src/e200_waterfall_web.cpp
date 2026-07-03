#include "embedded_iqtaxi/device.hpp"

#include <fftw3.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <chrono>
#include <csignal>
#include <cmath>
#include <condition_variable>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

#ifndef WATERFALL_WEB_ROOT
#define WATERFALL_WEB_ROOT "/usr/share/e200-waterfall-web/web"
#endif

#ifndef WATERFALL_WEB_BOARD_NAME
#define WATERFALL_WEB_BOARD_NAME "E200"
#endif

#ifndef WATERFALL_WEB_SOURCE_NAME
#define WATERFALL_WEB_SOURCE_NAME "e200-iqtaxi-dma"
#endif

namespace {

constexpr std::size_t kMiB = 1024u * 1024u;
constexpr std::uint16_t kRxMagic = 0x5503u;
constexpr std::uint8_t kRxSid = 0xA0u;
constexpr const char* kWsGuid = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";

std::atomic<bool> g_stop {false};

void on_signal(int)
{
    g_stop = true;
}

std::uint32_t read_le32(const std::uint8_t* data)
{
    return static_cast<std::uint32_t>(data[0]) |
           (static_cast<std::uint32_t>(data[1]) << 8) |
           (static_cast<std::uint32_t>(data[2]) << 16) |
           (static_cast<std::uint32_t>(data[3]) << 24);
}

std::uint16_t read_le16(const std::uint8_t* data)
{
    return static_cast<std::uint16_t>(data[0]) |
           (static_cast<std::uint16_t>(data[1]) << 8);
}

std::int16_t read_le16s(const std::uint8_t* data)
{
    return static_cast<std::int16_t>(read_le16(data));
}

std::string lower(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return value;
}

std::string trim(std::string value)
{
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos)
        return {};
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1u);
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

std::size_t parse_mib_bytes(const std::string& value, const char* name)
{
    const std::uint64_t mib = parse_u64(value);
    const std::uint64_t bytes = mib * static_cast<std::uint64_t>(kMiB);
    if (mib != 0u && bytes / mib != kMiB)
        throw std::runtime_error(std::string(name) + " is too large");
    return static_cast<std::size_t>(bytes);
}

std::uint32_t parse_msps_rate(const std::string& value)
{
    const double hz = parse_double(value) * 1000000.0;
    if (hz > static_cast<double>(0xFFFFFFFFu))
        throw std::runtime_error("--sample-rate-msps is too large");
    return static_cast<std::uint32_t>(std::llround(hz));
}

struct Config {
    std::string host = "0.0.0.0";
    std::uint16_t port = 8080;
    std::string web_root = WATERFALL_WEB_ROOT;
    std::size_t fft_size = 2048;
    std::size_t fft_windows_per_line = 1;
    std::size_t waterfall_lines_per_block = 8;
    double waterfall_fps = 25.0;
    embedded_iqtaxi::DeviceConfig device;
    embedded_iqtaxi::RxConfig rx;
};

void usage(const char* argv0)
{
    std::cerr
        << "Usage: " << argv0 << " [options]\n\n"
        << "Options:\n"
        << "  --host HOST            HTTP listen host, default 0.0.0.0\n"
        << "  --port PORT            HTTP listen port, default 8080\n"
        << "  --web-root DIR         static web directory\n"
        << "  --fft-size N           FFT bins, default 2048\n"
        << "  --fft-windows-per-line N\n"
        << "                         contiguous FFT windows averaged per waterfall line, default 1\n"
        << "  --waterfall-lines-per-block N\n"
        << "                         waterfall lines generated from each DMA block, default 8; 0 means all\n"
        << "  --fps FPS              waterfall WebSocket FPS, default 25\n"
        << "  --ctrl-host HOST       IQTAXI control host, default 127.0.0.1\n"
        << "  --ctrl-port PORT       IQTAXI control UDP port, default 49208\n"
        << "  --device PATH          DMA node, default /dev/my-axi-dma-driver_10\n"
        << "  --block-mb MB          DMA block size in MiB, default 4, max 4\n"
        << "  --sample-rate HZ       RX sample rate, default 61440000\n"
        << "  --sample-rate-msps V   RX sample rate in MSPS, e.g. 61.44\n"
        << "  --freq HZ              RX LO frequency, default 2400000000\n"
        << "  --gain DB              RX gain, default 20\n"
        << "  --agc MODE             AGC mode: 0 manual, 1 slow, 2 fast\n"
        << "  --no-config-rf         do not program sample rate/frequency/gain\n"
        << "  --keep-dma-mode        leave FPGA in DMA mode on exit\n";
}

Config parse_args(int argc, char** argv)
{
    Config cfg;
    cfg.device.dma.block_bytes = 4u * kMiB;
    cfg.device.dma.timeout_sec = 10.0;
    cfg.rx.sample_rate_hz = 61440000u;
    cfg.rx.rx_lo_hz = 2400000000ull;
    cfg.rx.rx_gain_db = 20u;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        auto need_value = [&](const char* opt) -> const char* {
            if (i + 1 >= argc)
                throw std::runtime_error(std::string(opt) + " requires a value");
            return argv[++i];
        };

        if (arg == "--host") {
            cfg.host = need_value("--host");
        } else if (arg == "--port") {
            cfg.port = static_cast<std::uint16_t>(checked_u32(parse_u64(need_value("--port")), "--port"));
        } else if (arg == "--web-root") {
            cfg.web_root = need_value("--web-root");
        } else if (arg == "--fft-size") {
            cfg.fft_size = static_cast<std::size_t>(parse_u64(need_value("--fft-size")));
        } else if (arg == "--fft-windows-per-line") {
            cfg.fft_windows_per_line =
                static_cast<std::size_t>(parse_u64(need_value("--fft-windows-per-line")));
        } else if (arg == "--waterfall-lines-per-block") {
            cfg.waterfall_lines_per_block =
                static_cast<std::size_t>(parse_u64(need_value("--waterfall-lines-per-block")));
        } else if (arg == "--fps") {
            cfg.waterfall_fps = parse_double(need_value("--fps"));
        } else if (arg == "--ctrl-host") {
            cfg.device.ctrl_host = need_value("--ctrl-host");
        } else if (arg == "--ctrl-port") {
            cfg.device.ctrl_port = static_cast<std::uint16_t>(
                checked_u32(parse_u64(need_value("--ctrl-port")), "--ctrl-port"));
        } else if (arg == "--device") {
            cfg.device.dma.device = need_value("--device");
        } else if (arg == "--block-mb") {
            cfg.device.dma.block_bytes = parse_mib_bytes(need_value("--block-mb"), "--block-mb");
        } else if (arg == "--sample-rate") {
            cfg.rx.sample_rate_hz = checked_u32(parse_u64(need_value("--sample-rate")), "--sample-rate");
        } else if (arg == "--sample-rate-msps") {
            cfg.rx.sample_rate_hz = parse_msps_rate(need_value("--sample-rate-msps"));
        } else if (arg == "--freq") {
            cfg.rx.rx_lo_hz = parse_u64(need_value("--freq"));
        } else if (arg == "--gain") {
            cfg.rx.rx_gain_db = checked_u32(parse_u64(need_value("--gain")), "--gain");
        } else if (arg == "--agc") {
            cfg.rx.agc_mode = checked_u32(parse_u64(need_value("--agc")), "--agc");
        } else if (arg == "--no-config-rf") {
            cfg.rx.config_rf = false;
        } else if (arg == "--keep-dma-mode") {
            cfg.device.keep_dma_mode = true;
        } else if (arg == "--help" || arg == "-h") {
            usage(argv[0]);
            std::exit(0);
        } else {
            usage(argv[0]);
            throw std::runtime_error("unknown option: " + arg);
        }
    }

    if (cfg.fft_size < 128 || cfg.fft_size > 16384 || (cfg.fft_size & (cfg.fft_size - 1u)) != 0u)
        throw std::runtime_error("--fft-size must be a power of two from 128 to 16384");
    if (cfg.fft_windows_per_line == 0u || cfg.fft_windows_per_line > 4096u)
        throw std::runtime_error("--fft-windows-per-line must be 1..4096");
    if (cfg.waterfall_lines_per_block > 4096u)
        throw std::runtime_error("--waterfall-lines-per-block must be 0..4096");
    if (cfg.device.dma.block_bytes == 0 ||
        cfg.device.dma.block_bytes > embedded_iqtaxi::kMaxDmaBlockBytes)
        throw std::runtime_error("--block-mb must be 1..4");
    if (cfg.device.dma.block_bytes <= embedded_iqtaxi::kIqtaxiDmaHeaderBytes)
        throw std::runtime_error("--block-mb is too small");
    return cfg;
}

struct Sha1 {
    std::uint32_t h[5] = {
        0x67452301u, 0xEFCDAB89u, 0x98BADCFEu, 0x10325476u, 0xC3D2E1F0u
    };
    std::uint64_t bytes = 0;
    std::uint8_t block[64] = {};
    std::size_t used = 0;

    static std::uint32_t rol(std::uint32_t value, unsigned bits)
    {
        return (value << bits) | (value >> (32u - bits));
    }

    void process(const std::uint8_t* data)
    {
        std::uint32_t w[80] = {};
        for (int i = 0; i < 16; ++i) {
            w[i] = (static_cast<std::uint32_t>(data[i * 4]) << 24) |
                   (static_cast<std::uint32_t>(data[i * 4 + 1]) << 16) |
                   (static_cast<std::uint32_t>(data[i * 4 + 2]) << 8) |
                   static_cast<std::uint32_t>(data[i * 4 + 3]);
        }
        for (int i = 16; i < 80; ++i)
            w[i] = rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);

        std::uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
        for (int i = 0; i < 80; ++i) {
            std::uint32_t f = 0;
            std::uint32_t k = 0;
            if (i < 20) {
                f = (b & c) | ((~b) & d);
                k = 0x5A827999u;
            } else if (i < 40) {
                f = b ^ c ^ d;
                k = 0x6ED9EBA1u;
            } else if (i < 60) {
                f = (b & c) | (b & d) | (c & d);
                k = 0x8F1BBCDCu;
            } else {
                f = b ^ c ^ d;
                k = 0xCA62C1D6u;
            }
            const std::uint32_t temp = rol(a, 5) + f + e + k + w[i];
            e = d;
            d = c;
            c = rol(b, 30);
            b = a;
            a = temp;
        }
        h[0] += a;
        h[1] += b;
        h[2] += c;
        h[3] += d;
        h[4] += e;
    }

    void update(const std::string& text)
    {
        for (unsigned char ch : text) {
            block[used++] = ch;
            bytes++;
            if (used == sizeof(block)) {
                process(block);
                used = 0;
            }
        }
    }

    std::vector<std::uint8_t> final()
    {
        const std::uint64_t bit_count = bytes * 8u;
        block[used++] = 0x80u;
        if (used > 56u) {
            while (used < 64u)
                block[used++] = 0u;
            process(block);
            used = 0;
        }
        while (used < 56u)
            block[used++] = 0u;
        for (int i = 7; i >= 0; --i)
            block[used++] = static_cast<std::uint8_t>((bit_count >> (i * 8)) & 0xFFu);
        process(block);

        std::vector<std::uint8_t> digest(20);
        for (int i = 0; i < 5; ++i) {
            digest[i * 4] = static_cast<std::uint8_t>(h[i] >> 24);
            digest[i * 4 + 1] = static_cast<std::uint8_t>(h[i] >> 16);
            digest[i * 4 + 2] = static_cast<std::uint8_t>(h[i] >> 8);
            digest[i * 4 + 3] = static_cast<std::uint8_t>(h[i]);
        }
        return digest;
    }
};

std::string base64_encode(const std::vector<std::uint8_t>& data)
{
    static constexpr char kTable[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    for (std::size_t i = 0; i < data.size(); i += 3) {
        const std::uint32_t a = data[i];
        const std::uint32_t b = (i + 1u < data.size()) ? data[i + 1u] : 0u;
        const std::uint32_t c = (i + 2u < data.size()) ? data[i + 2u] : 0u;
        const std::uint32_t triple = (a << 16) | (b << 8) | c;
        out.push_back(kTable[(triple >> 18) & 0x3Fu]);
        out.push_back(kTable[(triple >> 12) & 0x3Fu]);
        out.push_back(i + 1u < data.size() ? kTable[(triple >> 6) & 0x3Fu] : '=');
        out.push_back(i + 2u < data.size() ? kTable[triple & 0x3Fu] : '=');
    }
    return out;
}

std::string websocket_accept(const std::string& key)
{
    Sha1 sha;
    sha.update(key + kWsGuid);
    return base64_encode(sha.final());
}

bool send_all(int fd, const void* data, std::size_t bytes)
{
    const auto* ptr = static_cast<const std::uint8_t*>(data);
    while (bytes != 0u) {
        const ssize_t sent = ::send(fd, ptr, bytes, MSG_NOSIGNAL);
        if (sent <= 0)
            return false;
        ptr += sent;
        bytes -= static_cast<std::size_t>(sent);
    }
    return true;
}

bool send_text(int fd, const std::string& text)
{
    return send_all(fd, text.data(), text.size());
}

std::vector<std::uint8_t> websocket_binary_frame(const std::vector<float>& values)
{
    const std::size_t payload_bytes = values.size() * sizeof(float);
    std::vector<std::uint8_t> frame;
    frame.reserve(payload_bytes + 10u);
    frame.push_back(0x82u);
    if (payload_bytes < 126u) {
        frame.push_back(static_cast<std::uint8_t>(payload_bytes));
    } else if (payload_bytes <= 0xFFFFu) {
        frame.push_back(126u);
        frame.push_back(static_cast<std::uint8_t>(payload_bytes >> 8));
        frame.push_back(static_cast<std::uint8_t>(payload_bytes));
    } else {
        frame.push_back(127u);
        for (int i = 7; i >= 0; --i)
            frame.push_back(static_cast<std::uint8_t>((payload_bytes >> (i * 8)) & 0xFFu));
    }
    const auto* payload = reinterpret_cast<const std::uint8_t*>(values.data());
    frame.insert(frame.end(), payload, payload + payload_bytes);
    return frame;
}

std::string mime_type(const std::string& path)
{
    if (path.size() >= 5u && path.substr(path.size() - 5u) == ".html")
        return "text/html; charset=utf-8";
    if (path.size() >= 3u && path.substr(path.size() - 3u) == ".js")
        return "text/javascript; charset=utf-8";
    if (path.size() >= 4u && path.substr(path.size() - 4u) == ".css")
        return "text/css; charset=utf-8";
    return "application/octet-stream";
}

std::string read_file(const std::string& path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file)
        throw std::runtime_error("not found");
    std::ostringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

struct SharedState {
    std::mutex mutex;
    std::condition_variable cv;
    std::mutex config_mutex;
    Config config;
    std::uint64_t config_generation = 0;
    bool desired_running = false;
    std::vector<float> spectrum;
    std::deque<std::vector<float>> spectrum_queue;
    std::uint64_t serial = 0;
    std::uint64_t blocks = 0;
    std::uint64_t lines = 0;
    std::uint64_t fft_windows = 0;
    std::uint64_t dropped_lines = 0;
    std::uint64_t header_errors = 0;
    std::uint64_t seq_errors = 0;
    std::uint16_t last_seq = 0;
    std::uint16_t last_magic = 0;
    std::uint8_t last_sid = 0;
    std::uint32_t last_packet_len = 0;
    std::uint32_t expected_packet_len = 0;
    std::uint64_t websocket_clients = 0;
    bool have_seq = false;
    bool streaming = false;
    std::string error;
    std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
};

class SpectrumProcessor {
public:
    explicit SpectrumProcessor(std::size_t fft_size)
        : fft_size_(fft_size)
        , in_(static_cast<fftwf_complex*>(fftwf_malloc(sizeof(fftwf_complex) * fft_size_)))
        , out_(static_cast<fftwf_complex*>(fftwf_malloc(sizeof(fftwf_complex) * fft_size_)))
        , window_(fft_size_)
    {
        if (!in_ || !out_)
            throw std::runtime_error("fftwf_malloc failed");
        for (std::size_t i = 0; i < fft_size_; ++i) {
            window_[i] = 0.5f - 0.5f * std::cos((2.0f * static_cast<float>(M_PI) * i) /
                                                static_cast<float>(fft_size_ - 1u));
        }
        plan_ = fftwf_plan_dft_1d(static_cast<int>(fft_size_), in_, out_, FFTW_FORWARD, FFTW_ESTIMATE);
        if (!plan_)
            throw std::runtime_error("fftwf_plan_dft_1d failed");
    }

    ~SpectrumProcessor()
    {
        if (plan_)
            fftwf_destroy_plan(plan_);
        if (in_)
            fftwf_free(in_);
        if (out_)
            fftwf_free(out_);
    }

    std::vector<float> compute_average(const std::uint8_t* payload, std::size_t payload_bytes,
                                       std::size_t start_window, std::size_t windows_to_process,
                                       std::uint64_t& windows_used)
    {
        const std::size_t samples = payload_bytes / 4u;
        if (samples < fft_size_)
            throw std::runtime_error("DMA payload is smaller than FFT size");

        const std::size_t available_windows = samples / fft_size_;
        if (start_window >= available_windows || windows_to_process == 0u) {
            windows_used = 0;
            return {};
        }
        const std::size_t end_window = std::min(available_windows, start_window + windows_to_process);

        std::vector<float> power_sum(fft_size_, 0.0f);
        std::uint64_t windows = 0;
        for (std::size_t window = start_window; window < end_window; ++window) {
            const std::size_t offset = window * fft_size_;
            const auto* window_payload = payload + offset * 4u;
            for (std::size_t i = 0; i < fft_size_; ++i) {
                const auto* sample = window_payload + i * 4u;
                in_[i][0] = static_cast<float>(read_le16s(sample)) * window_[i];
                in_[i][1] = static_cast<float>(read_le16s(sample + 2u)) * window_[i];
            }
            fftwf_execute(plan_);

            const float scale = 1.0f / (32768.0f * static_cast<float>(fft_size_));
            for (std::size_t i = 0; i < fft_size_; ++i) {
                const std::size_t src = (i + fft_size_ / 2u) % fft_size_;
                const float re = out_[src][0] * scale;
                const float im = out_[src][1] * scale;
                power_sum[i] += re * re + im * im;
            }
            windows++;
        }

        std::vector<float> spectrum(fft_size_);
        const float inv_windows = 1.0f / static_cast<float>(std::max<std::uint64_t>(1u, windows));
        for (std::size_t i = 0; i < fft_size_; ++i) {
            const float power = power_sum[i] * inv_windows + 1.0e-20f;
            spectrum[i] = 10.0f * std::log10(power);
        }
        windows_used = windows;
        return spectrum;
    }

private:
    std::size_t fft_size_;
    fftwf_complex* in_ = nullptr;
    fftwf_complex* out_ = nullptr;
    fftwf_plan plan_ = nullptr;
    std::vector<float> window_;
};

void publish_error(SharedState& state, const std::string& error)
{
    {
        std::lock_guard<std::mutex> lock(state.mutex);
        state.streaming = false;
        state.error = error;
    }
    state.cv.notify_all();
}

void run_rx_once(Config cfg, SharedState& state, std::uint64_t generation)
{
    SpectrumProcessor processor(cfg.fft_size);
    embedded_iqtaxi::EmbeddedIqtaxiDevice device(cfg.device);
    device.open();
    device.configure_rx(cfg.rx);
    device.start_rx();

    {
        std::lock_guard<std::mutex> lock(state.mutex);
        state.streaming = true;
        state.error.clear();
        state.expected_packet_len = static_cast<std::uint32_t>(device.block_bytes());
    }
    state.cv.notify_all();

    while (!g_stop) {
        {
            std::lock_guard<std::mutex> lock(state.config_mutex);
            if (!state.desired_running || state.config_generation != generation)
                break;
        }

        const std::uint8_t* block = device.recv_rx_block(device.block_bytes());
        const std::uint32_t word0 = read_le32(block);
        const std::uint32_t word1 = read_le32(block + 4u);
        const std::uint32_t packet_len = word0 & 0x00FFFFFFu;
        const auto sid = static_cast<std::uint8_t>(word0 >> 24);
        const auto magic = static_cast<std::uint16_t>(word1 >> 16);
        const auto seq = static_cast<std::uint16_t>(word1 & 0xFFFFu);
        const std::size_t payload_bytes =
            device.block_bytes() - embedded_iqtaxi::kIqtaxiDmaHeaderBytes;

        const std::size_t available_windows = (payload_bytes / 4u) / cfg.fft_size;
        const std::size_t max_possible_lines =
            (available_windows + cfg.fft_windows_per_line - 1u) / cfg.fft_windows_per_line;
        const std::size_t lines_to_emit = cfg.waterfall_lines_per_block == 0u
            ? max_possible_lines
            : std::min(cfg.waterfall_lines_per_block, max_possible_lines);

        std::vector<std::vector<float>> spectra;
        spectra.reserve(lines_to_emit);
        std::uint64_t fft_windows = 0;
        for (std::size_t line = 0; line < lines_to_emit; ++line) {
            std::uint64_t line_windows = 0;
            std::vector<float> spectrum = processor.compute_average(
                block + embedded_iqtaxi::kIqtaxiDmaHeaderBytes, payload_bytes,
                line * cfg.fft_windows_per_line, cfg.fft_windows_per_line, line_windows);
            if (line_windows == 0u || spectrum.empty())
                break;
            fft_windows += line_windows;
            spectra.emplace_back(std::move(spectrum));
        }

        {
            std::lock_guard<std::mutex> lock(state.mutex);
            state.last_magic = magic;
            state.last_sid = sid;
            state.last_packet_len = packet_len;
            state.expected_packet_len = static_cast<std::uint32_t>(device.block_bytes());
            if (magic != kRxMagic || sid != kRxSid || packet_len != device.block_bytes())
                state.header_errors++;
            if (state.have_seq &&
                seq != static_cast<std::uint16_t>(state.last_seq + 1u))
                state.seq_errors++;
            state.have_seq = true;
            state.last_seq = seq;
            state.blocks++;
            state.lines += spectra.size();
            state.fft_windows += fft_windows;
            for (auto& spectrum : spectra) {
                state.spectrum_queue.emplace_back(std::move(spectrum));
                state.spectrum = state.spectrum_queue.back();
            }
            const std::size_t queue_limit =
                std::max<std::size_t>(64u, static_cast<std::size_t>(cfg.waterfall_fps * 4.0));
            while (state.spectrum_queue.size() > queue_limit) {
                state.spectrum_queue.pop_front();
                state.dropped_lines++;
            }
            state.serial += spectra.size();
        }
        state.cv.notify_all();
    }

    device.stop_rx();
    {
        std::lock_guard<std::mutex> lock(state.mutex);
        state.streaming = false;
    }
    state.cv.notify_all();
}

void rx_worker(SharedState& state)
{
    unsigned retry = 0;
    while (!g_stop) {
        Config cfg;
        std::uint64_t generation = 0;
        bool should_run = false;
        {
            std::lock_guard<std::mutex> lock(state.config_mutex);
            should_run = state.desired_running;
            cfg = state.config;
            generation = state.config_generation;
        }
        if (!should_run) {
            {
                std::lock_guard<std::mutex> state_lock(state.mutex);
                state.streaming = false;
                if (state.error == "applying new RX configuration" || state.error == "starting RX")
                    state.error.clear();
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            continue;
        }

        try {
            run_rx_once(cfg, state, generation);
            retry = 0;
        } catch (const std::exception& ex) {
            retry++;
            {
                std::ostringstream ss;
                ss << ex.what() << "; retry " << retry << " in 2 seconds";
                publish_error(state, ss.str());
            }
            for (int i = 0; i < 20 && !g_stop; ++i)
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    }

    if (!g_stop) {
        {
            std::lock_guard<std::mutex> lock(state.mutex);
            state.streaming = false;
        }
        state.cv.notify_all();
    }
}

std::string status_json(SharedState& state)
{
    Config cfg;
    bool desired_running = false;
    {
        std::lock_guard<std::mutex> config_lock(state.config_mutex);
        cfg = state.config;
        desired_running = state.desired_running;
    }
    std::lock_guard<std::mutex> lock(state.mutex);
    const double uptime =
        std::chrono::duration<double>(std::chrono::steady_clock::now() - state.start).count();
    std::ostringstream ss;
    ss << "{"
       << "\"connected\":" << (state.error.empty() ? "true" : "false") << ","
       << "\"running\":" << (desired_running ? "true" : "false") << ","
       << "\"streaming\":" << (state.streaming ? "true" : "false") << ","
       << "\"board\":\"" << WATERFALL_WEB_BOARD_NAME << "\","
       << "\"source\":\"" << WATERFALL_WEB_SOURCE_NAME << "\","
       << "\"fft_size\":" << cfg.fft_size << ","
       << "\"fft_windows_per_line\":" << cfg.fft_windows_per_line << ","
       << "\"waterfall_lines_per_block\":" << cfg.waterfall_lines_per_block << ","
       << "\"sample_rate_hz\":" << cfg.rx.sample_rate_hz << ","
       << "\"center_freq_hz\":" << cfg.rx.rx_lo_hz << ","
       << "\"rx_gain\":" << cfg.rx.rx_gain_db << ","
       << "\"waterfall_fps\":" << std::fixed << std::setprecision(2) << cfg.waterfall_fps << ","
       << "\"blocks\":" << state.blocks << ","
       << "\"lines\":" << state.lines << ","
       << "\"fft_windows\":" << state.fft_windows << ","
       << "\"queued_lines\":" << state.spectrum_queue.size() << ","
       << "\"dropped_lines\":" << state.dropped_lines << ","
       << "\"header_errors\":" << state.header_errors << ","
       << "\"seq_errors\":" << state.seq_errors << ","
       << "\"last_seq\":" << state.last_seq << ","
       << "\"last_magic\":" << state.last_magic << ","
       << "\"expected_magic\":" << kRxMagic << ","
       << "\"last_sid\":" << static_cast<unsigned>(state.last_sid) << ","
       << "\"expected_sid\":" << static_cast<unsigned>(kRxSid) << ","
       << "\"last_packet_len\":" << state.last_packet_len << ","
       << "\"expected_packet_len\":" << state.expected_packet_len << ","
       << "\"websocket_clients\":" << state.websocket_clients << ","
       << "\"uptime_sec\":" << std::fixed << std::setprecision(3) << uptime << ","
       << "\"error\":\"";
    for (char ch : state.error) {
        if (ch == '"' || ch == '\\')
            ss << '\\';
        if (static_cast<unsigned char>(ch) >= 0x20u)
            ss << ch;
    }
    ss << "\"}";
    return ss.str();
}

void validate_runtime_config(const Config& cfg)
{
    if (cfg.fft_size < 128 || cfg.fft_size > 16384 || (cfg.fft_size & (cfg.fft_size - 1u)) != 0u)
        throw std::runtime_error("fft_size must be a power of two from 128 to 16384");
    if (cfg.fft_windows_per_line == 0u || cfg.fft_windows_per_line > 4096u)
        throw std::runtime_error("fft_windows_per_line must be 1..4096");
    if (cfg.waterfall_lines_per_block > 4096u)
        throw std::runtime_error("waterfall_lines_per_block must be 0..4096");
    if (cfg.rx.sample_rate_hz == 0u)
        throw std::runtime_error("sample_rate_hz must be positive");
    if (cfg.rx.rx_lo_hz == 0u)
        throw std::runtime_error("center_freq_hz must be positive");
    if (cfg.rx.rx_gain_db > 90u)
        throw std::runtime_error("rx_gain must be 0..90");
}

std::string apply_config_query(SharedState& state, const std::map<std::string, std::string>& params)
{
    Config next;
    {
        std::lock_guard<std::mutex> config_lock(state.config_mutex);
        next = state.config;
    }

    const auto set_u32 = [&](const char* key, std::uint32_t& target) {
        const auto it = params.find(key);
        if (it != params.end())
            target = checked_u32(parse_u64(it->second), key);
    };
    const auto set_u64 = [&](const char* key, std::uint64_t& target) {
        const auto it = params.find(key);
        if (it != params.end())
            target = parse_u64(it->second);
    };

    set_u64("center_freq_hz", next.rx.rx_lo_hz);
    set_u32("sample_rate_hz", next.rx.sample_rate_hz);
    set_u32("rx_gain", next.rx.rx_gain_db);
    const auto fft_it = params.find("fft_size");
    if (fft_it != params.end())
        next.fft_size = static_cast<std::size_t>(parse_u64(fft_it->second));

    validate_runtime_config(next);

    {
        std::lock_guard<std::mutex> config_lock(state.config_mutex);
        state.config = next;
        state.config_generation++;
    }
    bool desired_running = false;
    {
        std::lock_guard<std::mutex> config_lock(state.config_mutex);
        desired_running = state.desired_running;
    }
    {
        std::lock_guard<std::mutex> lock(state.mutex);
        state.streaming = false;
        if (desired_running)
            state.error = "applying new RX configuration";
        else
        state.error.clear();
        state.have_seq = false;
        state.spectrum.assign(next.fft_size, -120.0f);
        state.spectrum_queue.clear();
        state.serial++;
    }
    state.cv.notify_all();
    return status_json(state);
}

std::string apply_run_query(SharedState& state, const std::map<std::string, std::string>& params)
{
    const auto it = params.find("running");
    if (it == params.end())
        throw std::runtime_error("missing running");

    const bool running = parse_u64(it->second) != 0u;
    {
        std::lock_guard<std::mutex> config_lock(state.config_mutex);
        if (state.desired_running != running) {
            state.desired_running = running;
            state.config_generation++;
        }
    }
    {
        std::lock_guard<std::mutex> lock(state.mutex);
        if (running) {
            state.error = "starting RX";
            state.have_seq = false;
            state.spectrum_queue.clear();
        } else {
            state.error.clear();
            state.streaming = false;
            state.spectrum_queue.clear();
        }
        state.serial++;
    }
    state.cv.notify_all();
    return status_json(state);
}

std::string receive_http_request(int fd)
{
    std::string request;
    char buf[1024];
    while (request.find("\r\n\r\n") == std::string::npos && request.size() < 16384u) {
        const ssize_t got = ::recv(fd, buf, sizeof(buf), 0);
        if (got <= 0)
            break;
        request.append(buf, buf + got);
    }
    return request;
}

std::map<std::string, std::string> parse_headers(const std::string& request)
{
    std::map<std::string, std::string> headers;
    std::istringstream stream(request);
    std::string line;
    std::getline(stream, line);
    while (std::getline(stream, line)) {
        if (line == "\r" || line.empty())
            break;
        const auto colon = line.find(':');
        if (colon == std::string::npos)
            continue;
        headers[lower(trim(line.substr(0, colon)))] = trim(line.substr(colon + 1u));
    }
    return headers;
}

std::string request_path(const std::string& request)
{
    std::istringstream stream(request);
    std::string method;
    std::string path;
    stream >> method >> path;
    if (path.empty())
        path = "/";
    const auto query = path.find('?');
    if (query != std::string::npos)
        path.resize(query);
    return path;
}

std::string request_method(const std::string& request)
{
    std::istringstream stream(request);
    std::string method;
    stream >> method;
    return method;
}

std::string request_target(const std::string& request)
{
    std::istringstream stream(request);
    std::string method;
    std::string target;
    stream >> method >> target;
    return target.empty() ? "/" : target;
}

std::string url_decode(const std::string& value)
{
    std::string out;
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (value[i] == '%' && i + 2u < value.size()) {
            const auto hex = value.substr(i + 1u, 2u);
            char* end = nullptr;
            const long ch = std::strtol(hex.c_str(), &end, 16);
            if (end && *end == '\0') {
                out.push_back(static_cast<char>(ch));
                i += 2u;
                continue;
            }
        }
        out.push_back(value[i] == '+' ? ' ' : value[i]);
    }
    return out;
}

std::map<std::string, std::string> parse_query_params(const std::string& target)
{
    std::map<std::string, std::string> params;
    const auto query_pos = target.find('?');
    if (query_pos == std::string::npos)
        return params;

    std::size_t pos = query_pos + 1u;
    while (pos <= target.size()) {
        const auto amp = target.find('&', pos);
        const auto end = amp == std::string::npos ? target.size() : amp;
        const auto eq = target.find('=', pos);
        if (eq != std::string::npos && eq < end) {
            params[url_decode(target.substr(pos, eq - pos))] =
                url_decode(target.substr(eq + 1u, end - eq - 1u));
        }
        if (amp == std::string::npos)
            break;
        pos = amp + 1u;
    }
    return params;
}

void send_response(int fd, int code, const std::string& reason,
                   const std::string& content_type, const std::string& body)
{
    std::ostringstream header;
    header << "HTTP/1.1 " << code << ' ' << reason << "\r\n"
           << "Connection: close\r\n"
           << "Content-Type: " << content_type << "\r\n"
           << "Content-Length: " << body.size() << "\r\n\r\n";
    send_text(fd, header.str());
    send_all(fd, body.data(), body.size());
}

void handle_websocket(int fd, const std::map<std::string, std::string>& headers,
                      SharedState& state)
{
    const auto key_it = headers.find("sec-websocket-key");
    if (key_it == headers.end()) {
        send_response(fd, 400, "Bad Request", "text/plain", "missing Sec-WebSocket-Key\n");
        return;
    }

    std::ostringstream response;
    response << "HTTP/1.1 101 Switching Protocols\r\n"
             << "Upgrade: websocket\r\n"
             << "Connection: Upgrade\r\n"
             << "Sec-WebSocket-Accept: " << websocket_accept(key_it->second) << "\r\n\r\n";
    if (!send_text(fd, response.str()))
        return;

    {
        std::lock_guard<std::mutex> lock(state.mutex);
        state.websocket_clients++;
    }

    auto next_send = std::chrono::steady_clock::now();

    while (!g_stop) {
        std::vector<float> spectrum;
        {
            std::unique_lock<std::mutex> lock(state.mutex);
            state.cv.wait_for(lock, std::chrono::milliseconds(100), [&] {
                return g_stop || !state.spectrum_queue.empty();
            });
            if (g_stop)
                break;
            if (state.spectrum_queue.empty())
                continue;
            spectrum = std::move(state.spectrum_queue.front());
            state.spectrum_queue.pop_front();
        }

        Config cfg;
        {
            std::lock_guard<std::mutex> config_lock(state.config_mutex);
            cfg = state.config;
        }
        const auto min_interval =
            std::chrono::duration_cast<std::chrono::steady_clock::duration>(
                std::chrono::duration<double>(1.0 / std::max(1.0, cfg.waterfall_fps)));
        const auto now = std::chrono::steady_clock::now();
        if (now < next_send)
            std::this_thread::sleep_until(next_send);
        next_send = std::chrono::steady_clock::now() + min_interval;

        const auto frame = websocket_binary_frame(spectrum);
        if (!send_all(fd, frame.data(), frame.size()))
            break;
    }

    bool no_clients = false;
    {
        std::lock_guard<std::mutex> lock(state.mutex);
        if (state.websocket_clients != 0u)
            state.websocket_clients--;
        no_clients = state.websocket_clients == 0u;
    }
    if (no_clients) {
        bool stopped = false;
        {
            std::lock_guard<std::mutex> config_lock(state.config_mutex);
            if (state.desired_running) {
                state.desired_running = false;
                state.config_generation++;
                stopped = true;
            }
        }
        if (stopped) {
            std::lock_guard<std::mutex> lock(state.mutex);
            state.streaming = false;
            state.error.clear();
            state.serial++;
        }
    }
    state.cv.notify_all();
}

void handle_http_client(int fd, const Config& cfg, SharedState& state)
{
    const std::string request = receive_http_request(fd);
    if (request.empty())
        return;

    const std::string method = request_method(request);
    const std::string path = request_path(request);
    const std::string target = request_target(request);
    const auto headers = parse_headers(request);

    if (path == "/waterfall") {
        handle_websocket(fd, headers, state);
        return;
    }
    if (path == "/api/status") {
        send_response(fd, 200, "OK", "application/json", status_json(state));
        return;
    }
    if (path == "/api/config") {
        if (method != "POST") {
            send_response(fd, 405, "Method Not Allowed", "text/plain", "use POST\n");
            return;
        }
        try {
            send_response(fd, 200, "OK", "application/json",
                          apply_config_query(state, parse_query_params(target)));
        } catch (const std::exception& ex) {
            send_response(fd, 400, "Bad Request", "text/plain", std::string(ex.what()) + "\n");
        }
        return;
    }
    if (path == "/api/run") {
        if (method != "POST") {
            send_response(fd, 405, "Method Not Allowed", "text/plain", "use POST\n");
            return;
        }
        try {
            send_response(fd, 200, "OK", "application/json",
                          apply_run_query(state, parse_query_params(target)));
        } catch (const std::exception& ex) {
            send_response(fd, 400, "Bad Request", "text/plain", std::string(ex.what()) + "\n");
        }
        return;
    }

    std::string rel = path == "/" ? "index.html" : path.substr(1u);
    if (rel.find("..") != std::string::npos || rel.find('\\') != std::string::npos) {
        send_response(fd, 403, "Forbidden", "text/plain", "forbidden\n");
        return;
    }

    const std::string full_path = cfg.web_root + "/" + rel;
    try {
        const std::string body = read_file(full_path);
        send_response(fd, 200, "OK", mime_type(full_path), body);
    } catch (...) {
        send_response(fd, 404, "Not Found", "text/plain", "not found\n");
    }
}

int create_listen_socket(const Config& cfg)
{
    const int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0)
        throw std::runtime_error("socket failed");

    int yes = 1;
    ::setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    sockaddr_in addr {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(cfg.port);
    if (::inet_pton(AF_INET, cfg.host.c_str(), &addr.sin_addr) != 1) {
        ::close(fd);
        throw std::runtime_error("invalid --host address: " + cfg.host);
    }
    if (::bind(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        ::close(fd);
        throw std::runtime_error("bind failed");
    }
    if (::listen(fd, 8) < 0) {
        ::close(fd);
        throw std::runtime_error("listen failed");
    }
    return fd;
}

void server_loop(const Config& cfg, SharedState& state)
{
    const int listen_fd = create_listen_socket(cfg);
    std::cout << WATERFALL_WEB_BOARD_NAME << " waterfall web: http://" << cfg.host << ':' << cfg.port << "/\n"
              << "web root: " << cfg.web_root << "\n"
              << "websocket: /waterfall\n";

    while (!g_stop) {
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(listen_fd, &readfds);
        timeval timeout {1, 0};
        const int ready = ::select(listen_fd + 1, &readfds, nullptr, nullptr, &timeout);
        if (ready <= 0)
            continue;

        sockaddr_in peer {};
        socklen_t peer_len = sizeof(peer);
        const int client_fd = ::accept(listen_fd, reinterpret_cast<sockaddr*>(&peer), &peer_len);
        if (client_fd < 0)
            continue;
        std::thread([client_fd, &cfg, &state] {
            handle_http_client(client_fd, cfg, state);
            ::close(client_fd);
        }).detach();
    }

    ::close(listen_fd);
}

} // namespace

int main(int argc, char** argv)
{
    try {
        std::signal(SIGINT, on_signal);
        std::signal(SIGTERM, on_signal);

        const Config cfg = parse_args(argc, argv);
        SharedState state;
        state.config = cfg;
        state.spectrum.assign(cfg.fft_size, -120.0f);

        std::thread rx([&] { rx_worker(state); });
        server_loop(cfg, state);

        g_stop = true;
        state.cv.notify_all();
        if (rx.joinable())
            rx.join();
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << WATERFALL_WEB_BOARD_NAME << "_waterfall_web: " << ex.what() << "\n";
        return 1;
    }
}
