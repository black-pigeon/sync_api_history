#define GLFW_INCLUDE_NONE
#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include "imgui.h"

#include "../driver/FNIC/fnic_xdma_ctrl.hpp"
#include "../driver/FNIC/fnic_xdma_protocol.hpp"
#include "include/sdr/core/xdma_zero_copy.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <memory>
#include <mutex>
#include <poll.h>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <unistd.h>
#include <vector>

using namespace sdr::driver;

namespace {

constexpr uint32_t FNIC_REG_BUILD_ID = 0x00010008u;
constexpr uint32_t FNIC_REG_RX_PACKET_BYTES = 0x00010018u;
constexpr uint32_t FNIC_REG_STREAM_ENABLE = 0x00010028u;
constexpr uint32_t FNIC_REG_AURORA_STATUS = 0x00020000u;
constexpr uint32_t FNIC_REG_AURORA_RX_FRAMES = 0x00020010u;
constexpr uint32_t FNIC_REG_AURORA_RX_DROPS = 0x00020018u;
constexpr uint32_t FNIC_REG_AURORA_RX_OVERFLOWS = 0x00020020u;
constexpr uint32_t FNIC_REG_AURORA_RX_SEQ_JUMPS = 0x00020028u;
constexpr uint32_t FNIC_REG_RX_FIFO_LEVELS = 0x00020030u;
constexpr uint32_t FNIC_REG_XDMA_STATUS = 0x00030000u;
constexpr uint32_t FNIC_REG_XDMA_RX_FRAMES = 0x00030010u;
constexpr uint32_t FNIC_REG_XDMA_RX_BACKPRESSURE = 0x00030018u;

constexpr uint8_t FNIC_TARGET_GLOBAL = 0x00u;
constexpr uint8_t FNIC_TARGET_RX = 0x01u;
constexpr uint8_t FNIC_TARGET_T510 = 0x10u;
constexpr uint8_t FNIC_T510_SID = 0x01u;
constexpr uint16_t FNIC_CMD_SET_RX_FREQ = 0x0100u;
constexpr uint16_t FNIC_CMD_GET_RX_FREQ = 0x0101u;
constexpr size_t FNIC_RX_HEADER_BYTES = 16u;
constexpr size_t FNIC_XDMA_ALIGNMENT = 4096u;
constexpr size_t FNIC_XDMA_CHAR_XFER_BYTES_MAX = 255u * 4096u;
constexpr size_t WAVEFORM_SAMPLES = 4096u;
constexpr size_t SPECTRUM_SAMPLES = 2048u;
constexpr size_t WATERFALL_ROWS = 160u;
constexpr size_t WATERFALL_BINS = 256u;
constexpr double PI = 3.14159265358979323846;

struct FnicCounters {
    uint64_t aurora_status = 0;
    uint64_t aurora_frames = 0;
    uint64_t aurora_drops = 0;
    uint64_t aurora_overflows = 0;
    uint64_t aurora_seq_jumps = 0;
    uint64_t fifo_levels = 0;
    uint64_t xdma_status = 0;
    uint64_t xdma_frames = 0;
    uint64_t xdma_backpressure = 0;
};

struct AppMetrics {
    uint64_t packets = 0;
    uint64_t bytes = 0;
    uint64_t samples = 0;
    uint64_t seq_jumps = 0;
    uint64_t lost_packets = 0;
    uint64_t bad_magic = 0;
    uint64_t length_mismatch = 0;
    uint64_t short_reads = 0;
    uint64_t partial_reads = 0;
    uint16_t last_seq = 0;
    uint8_t last_sid = 0;
    bool have_seq = false;
    double mib_s = 0.0;
    double msps = 0.0;
    float display_i_peak = 0.0f;
    float display_q_peak = 0.0f;
    float display_rms = 0.0f;
};

struct SharedState {
    std::mutex mutex;
    std::mutex ctrl_mutex;
    std::shared_ptr<fnic_xdma_ctrl> active_ctrl;
    std::string active_ctrl_base;
    std::vector<float> wave_i;
    std::vector<float> wave_q;
    std::vector<std::complex<float>> spectrum_samples;
    AppMetrics metrics;
    FnicCounters counters;
    std::string status = "Idle";
    std::string error;
    bool running = false;
    bool connected = false;
};

struct WaterfallHistory {
    std::vector<std::vector<float>> rows;

    void push(const std::vector<float>& spectrum)
    {
        if (spectrum.empty())
            return;

        std::vector<float> row(WATERFALL_BINS);
        for (size_t n = 0; n < WATERFALL_BINS; ++n) {
            const size_t src = n * (spectrum.size() - 1u) / (WATERFALL_BINS - 1u);
            row[n] = spectrum[src];
        }
        rows.insert(rows.begin(), std::move(row));
        if (rows.size() > WATERFALL_ROWS)
            rows.resize(WATERFALL_ROWS);
    }
};

class FdGuard {
public:
    explicit FdGuard(int fd = -1) : fd_(fd) {}

    ~FdGuard()
    {
        if (fd_ >= 0)
            ::close(fd_);
    }

    int get() const { return fd_; }

    void reset(int fd = -1)
    {
        if (fd_ >= 0)
            ::close(fd_);
        fd_ = fd;
    }

private:
    int fd_ = -1;
};

class AlignedBuffer {
public:
    explicit AlignedBuffer(size_t bytes)
    {
        if (::posix_memalign(&ptr_, FNIC_XDMA_ALIGNMENT, bytes) != 0)
            throw std::runtime_error("failed to allocate aligned RX buffer");
    }

    ~AlignedBuffer() { std::free(ptr_); }

    void* data() { return ptr_; }

private:
    void* ptr_ = nullptr;
};

size_t align_up(size_t value, size_t align)
{
    return ((value + align - 1u) / align) * align;
}

std::string default_base(const std::string& base)
{
    return base.empty() ? std::string("/dev/xdma0") : base;
}

std::string resolve_named_path(const std::string& base,
                               const std::string& key,
                               const std::string& fallback)
{
    if (base.find('=') == std::string::npos)
        return base + fallback;

    size_t begin = 0;
    while (begin < base.size()) {
        const size_t end = base.find(',', begin);
        const std::string item =
            base.substr(begin, end == std::string::npos ? std::string::npos : end - begin);
        const size_t eq = item.find('=');
        if (eq != std::string::npos && item.substr(0, eq) == key)
            return item.substr(eq + 1);
        if (end == std::string::npos)
            break;
        begin = end + 1;
    }
    return std::string("/dev/xdma0") + fallback;
}

std::string resolve_rx_c2h_path(const std::string& base)
{
    return resolve_named_path(base, "rx", "_c2h_1");
}

std::string resolve_ctrl_h2c_path(const std::string& base)
{
    return resolve_named_path(base, "ctrl", "_h2c_0");
}

std::string resolve_resp_c2h_path(const std::string& base)
{
    return resolve_named_path(base, "resp", "_c2h_0");
}

sdr::core::zero_copy_xport_params make_xport_params(size_t recv_frames,
                                                    size_t send_frames,
                                                    size_t recv_size,
                                                    size_t send_size)
{
    sdr::core::zero_copy_xport_params params;
    params.num_recv_frames = recv_frames;
    params.num_send_frames = send_frames;
    params.recv_frame_size = recv_size;
    params.send_frame_size = send_size;
    params.recv_buff_size = recv_frames * recv_size;
    params.send_buff_size = send_frames * send_size;
    return params;
}

std::shared_ptr<fnic_xdma_ctrl> make_ctrl_only(const std::string& base)
{
    const auto ctrl_params = make_xport_params(16u, 16u, 32u, 32u);
    const auto ctrl_path = resolve_ctrl_h2c_path(base);
    const auto resp_path = resolve_resp_c2h_path(base);

    const auto ctrl_xport = sdr::core::xdma_zero_copy::make(
        sdr::core::xdma_zero_copy_params{
            ctrl_path, std::string(), ctrl_path, 32u, 0u, false, false},
        ctrl_params);
    const auto resp_xport = sdr::core::xdma_zero_copy::make(
        sdr::core::xdma_zero_copy_params{
            resp_path, resp_path, std::string(), 32u, 0u, false, false},
        ctrl_params);
    return std::make_shared<fnic_xdma_ctrl>(ctrl_xport, resp_xport);
}

uint64_t read_reg64(const std::shared_ptr<fnic_xdma_ctrl>& ctrl,
                    uint8_t target,
                    uint32_t addr,
                    double timeout_sec = 1.0)
{
    const auto resp = ctrl->send_command(FNIC_XDMA_CMD_READ_REG, 0x01, target, addr,
                                         0, 0, 0, 0, timeout_sec);
    return (static_cast<uint64_t>(resp.pkt.value1) << 32) | resp.pkt.value0;
}

void write_reg64(const std::shared_ptr<fnic_xdma_ctrl>& ctrl,
                 uint8_t target,
                 uint32_t addr,
                 uint64_t value,
                 double timeout_sec = 1.0)
{
    (void)ctrl->send_command(FNIC_XDMA_CMD_WRITE_REG, 0x02, target, addr,
                             static_cast<uint32_t>(value),
                             static_cast<uint32_t>(value >> 32),
                             0, 0, timeout_sec);
}

void set_stream_enable(const std::shared_ptr<fnic_xdma_ctrl>& ctrl, bool enable)
{
    write_reg64(ctrl, FNIC_TARGET_GLOBAL, FNIC_REG_STREAM_ENABLE, enable ? 1u : 0u);
    std::this_thread::sleep_for(enable ? std::chrono::milliseconds(10) :
                                         std::chrono::milliseconds(300));
}

uint64_t get_t510_rx_freq_hz(const std::shared_ptr<fnic_xdma_ctrl>& ctrl,
                             uint8_t target,
                             double timeout_sec = 3.0)
{
    const auto resp = ctrl->send_command(FNIC_CMD_GET_RX_FREQ, 0x01, target, 0,
                                         0, 0, 0, FNIC_T510_SID, timeout_sec);
    return (static_cast<uint64_t>(resp.pkt.value1) << 32) | resp.pkt.value0;
}

uint64_t set_t510_rx_freq_hz(const std::shared_ptr<fnic_xdma_ctrl>& ctrl,
                             uint8_t target,
                             uint64_t freq_hz,
                             double timeout_sec = 3.0)
{
    const auto resp = ctrl->send_command(FNIC_CMD_SET_RX_FREQ, 0x02, target, 0,
                                         static_cast<uint32_t>(freq_hz),
                                         static_cast<uint32_t>(freq_hz >> 32),
                                         0, FNIC_T510_SID, timeout_sec);
    return (static_cast<uint64_t>(resp.pkt.value1) << 32) | resp.pkt.value0;
}

FnicCounters read_counters(const std::shared_ptr<fnic_xdma_ctrl>& ctrl)
{
    FnicCounters c;
    c.aurora_status = read_reg64(ctrl, FNIC_TARGET_GLOBAL, FNIC_REG_AURORA_STATUS);
    c.aurora_frames = read_reg64(ctrl, FNIC_TARGET_GLOBAL, FNIC_REG_AURORA_RX_FRAMES);
    c.aurora_drops = read_reg64(ctrl, FNIC_TARGET_GLOBAL, FNIC_REG_AURORA_RX_DROPS);
    c.aurora_overflows = read_reg64(ctrl, FNIC_TARGET_GLOBAL, FNIC_REG_AURORA_RX_OVERFLOWS);
    c.aurora_seq_jumps = read_reg64(ctrl, FNIC_TARGET_GLOBAL, FNIC_REG_AURORA_RX_SEQ_JUMPS);
    c.fifo_levels = read_reg64(ctrl, FNIC_TARGET_GLOBAL, FNIC_REG_RX_FIFO_LEVELS);
    c.xdma_status = read_reg64(ctrl, FNIC_TARGET_GLOBAL, FNIC_REG_XDMA_STATUS);
    c.xdma_frames = read_reg64(ctrl, FNIC_TARGET_GLOBAL, FNIC_REG_XDMA_RX_FRAMES);
    c.xdma_backpressure = read_reg64(ctrl, FNIC_TARGET_GLOBAL, FNIC_REG_XDMA_RX_BACKPRESSURE);
    return c;
}

bool wait_fd_readable(int fd, int timeout_ms)
{
    pollfd pfd {};
    pfd.fd = fd;
    pfd.events = POLLIN;
    for (;;) {
        const int rc = ::poll(&pfd, 1, timeout_ms);
        if (rc > 0)
            return true;
        if (rc == 0)
            return false;
        if (errno != EINTR)
            return false;
    }
}

ssize_t read_retry(int fd, void* buf, size_t len)
{
    ssize_t rc;
    do {
        rc = ::read(fd, buf, len);
    } while (rc < 0 && errno == EINTR);
    return rc;
}

struct IqDisplayConfig {
    bool swap_iq = false;
    bool invert_i = false;
    bool invert_q = false;
};

void load_cs16_sample(const uint8_t* p, const IqDisplayConfig& cfg, float& i_out, float& q_out)
{
    int16_t i = static_cast<int16_t>(
        static_cast<uint16_t>(p[0]) |
        (static_cast<uint16_t>(p[1]) << 8));
    int16_t q = static_cast<int16_t>(
        static_cast<uint16_t>(p[2]) |
        (static_cast<uint16_t>(p[3]) << 8));
    if (cfg.swap_iq)
        std::swap(i, q);

    i_out = static_cast<float>(i) / 32768.0f;
    q_out = static_cast<float>(q) / 32768.0f;
    if (cfg.invert_i)
        i_out = -i_out;
    if (cfg.invert_q)
        q_out = -q_out;
}

void capture_display_segment(SharedState& state,
                             const uint8_t* payload,
                             size_t bytes,
                             const IqDisplayConfig& cfg)
{
    const size_t sample_count = bytes / 4u;
    if (sample_count == 0)
        return;

    const size_t display_count = std::min(sample_count, WAVEFORM_SAMPLES);
    const size_t spectrum_count = std::min(display_count, SPECTRUM_SAMPLES);
    state.wave_i.clear();
    state.wave_q.clear();
    state.spectrum_samples.clear();
    state.wave_i.reserve(display_count);
    state.wave_q.reserve(display_count);
    state.spectrum_samples.reserve(spectrum_count);

    float i_peak = 0.0f;
    float q_peak = 0.0f;
    double power_sum = 0.0;
    for (size_t n = 0; n < display_count; ++n) {
        const size_t off = n * 4u;
        float i = 0.0f;
        float q = 0.0f;
        load_cs16_sample(payload + off, cfg, i, q);
        state.wave_i.push_back(i);
        state.wave_q.push_back(q);
        i_peak = std::max(i_peak, std::abs(i));
        q_peak = std::max(q_peak, std::abs(q));
        power_sum += static_cast<double>(i) * i + static_cast<double>(q) * q;
        if (n < spectrum_count)
            state.spectrum_samples.emplace_back(i, q);
    }

    state.metrics.display_i_peak = i_peak;
    state.metrics.display_q_peak = q_peak;
    state.metrics.display_rms =
        display_count != 0 ? static_cast<float>(std::sqrt(power_sum / display_count)) : 0.0f;
}

void process_packet(SharedState& state,
                    const uint8_t* packet,
                    uint32_t packet_bytes,
                    bool capture_display,
                    const IqDisplayConfig& display_cfg)
{
    AppMetrics& m = state.metrics;
    const fnic_header hdr = fnic_parse_header(packet);
    if (hdr.magic_type != FNIC_XDMA_MAGIC_RX) {
        m.bad_magic++;
        return;
    }
    if (hdr.length != packet_bytes || hdr.length < FNIC_RX_HEADER_BYTES) {
        m.length_mismatch++;
        return;
    }

    if (!m.have_seq) {
        m.have_seq = true;
    } else {
        const uint16_t expected = static_cast<uint16_t>(m.last_seq + 1u);
        const uint16_t lost = static_cast<uint16_t>(hdr.seq - expected);
        if (lost != 0) {
            m.seq_jumps++;
            m.lost_packets += lost;
        }
    }

    m.last_seq = hdr.seq;
    m.last_sid = hdr.sid;
    m.packets++;
    m.bytes += hdr.length;
    m.samples += (hdr.length - FNIC_RX_HEADER_BYTES) / 4u;
    if (capture_display) {
        capture_display_segment(state,
                                packet + FNIC_RX_HEADER_BYTES,
                                hdr.length - FNIC_RX_HEADER_BYTES,
                                display_cfg);
    }
}

struct ReaderConfig {
    std::string base = "/dev/xdma0";
    uint32_t packet_bytes = 8192u;
    uint32_t sample_rate_hz = 245760000u;
    size_t bulk_packets = 16u;
    uint32_t display_interval_ms = 33u;
    bool control_bridge = true;
    IqDisplayConfig display;
};

class FnicReader {
public:
    explicit FnicReader(SharedState& state) : state_(state) {}

    ~FnicReader()
    {
        stop();
    }

    void start(const ReaderConfig& cfg)
    {
        stop();
        stop_requested_.store(false);
        worker_ = std::thread([this, cfg]() { run(cfg); });
    }

    void stop()
    {
        stop_requested_.store(true);
        if (worker_.joinable())
            worker_.join();
    }

private:
    void set_status(const std::string& status)
    {
        std::lock_guard<std::mutex> lock(state_.mutex);
        state_.status = status;
    }

    void set_error(const std::string& error)
    {
        std::lock_guard<std::mutex> lock(state_.mutex);
        state_.error = error;
        state_.status = "Stopped";
        state_.running = false;
        state_.connected = false;
    }

    void run(const ReaderConfig& cfg)
    {
        std::shared_ptr<fnic_xdma_ctrl> ctrl;
        try {
            {
                std::lock_guard<std::mutex> lock(state_.mutex);
                state_.metrics = {};
                state_.counters = {};
                state_.wave_i.clear();
                state_.wave_q.clear();
                state_.spectrum_samples.clear();
                state_.status = "Opening FNIC XDMA";
                state_.error.clear();
                state_.running = true;
                state_.connected = false;
            }

            const std::string base = default_base(cfg.base);
            ctrl = make_ctrl_only(base);
            {
                std::lock_guard<std::mutex> lock(state_.mutex);
                state_.active_ctrl = ctrl;
                state_.active_ctrl_base = base;
            }
            uint64_t build_id = 0;
            {
                std::lock_guard<std::mutex> ctrl_lock(state_.ctrl_mutex);
                build_id = read_reg64(ctrl, FNIC_TARGET_GLOBAL, FNIC_REG_BUILD_ID);
            }
            {
                std::ostringstream oss;
                oss << "Connected, build=0x" << std::hex << build_id;
                set_status(oss.str());
            }

            if (cfg.control_bridge) {
                std::lock_guard<std::mutex> ctrl_lock(state_.ctrl_mutex);
                set_stream_enable(ctrl, false);
                write_reg64(ctrl, FNIC_TARGET_RX, FNIC_REG_RX_PACKET_BYTES, cfg.packet_bytes);
                set_stream_enable(ctrl, true);
            }

            FdGuard rx_fd(::open(resolve_rx_c2h_path(base).c_str(), O_RDONLY));
            if (rx_fd.get() < 0)
                throw std::runtime_error("failed to open RX device: " +
                                         std::string(std::strerror(errno)));

            const size_t packet_stride = align_up(cfg.packet_bytes, FNIC_XDMA_ALIGNMENT);
            size_t bulk_packets = std::max<size_t>(1u, cfg.bulk_packets);
            bulk_packets = std::min(bulk_packets,
                                    std::max<size_t>(1u, FNIC_XDMA_CHAR_XFER_BYTES_MAX /
                                                             packet_stride));
            const size_t bulk_bytes = packet_stride * bulk_packets;
            AlignedBuffer buffer(bulk_bytes);
            auto start_time = std::chrono::steady_clock::now();
            auto last_counter_time = start_time;
            auto last_display_time = start_time - std::chrono::milliseconds(cfg.display_interval_ms);

            {
                std::lock_guard<std::mutex> lock(state_.mutex);
                state_.connected = true;
                state_.status = "Streaming";
            }

            while (!stop_requested_.load()) {
                if (!wait_fd_readable(rx_fd.get(), 200)) {
                    const auto now = std::chrono::steady_clock::now();
                    if (now - last_counter_time > std::chrono::milliseconds(500)) {
                        FnicCounters counters;
                        {
                            std::lock_guard<std::mutex> ctrl_lock(state_.ctrl_mutex);
                            counters = read_counters(ctrl);
                        }
                        std::lock_guard<std::mutex> lock(state_.mutex);
                        state_.counters = counters;
                        last_counter_time = now;
                    }
                    continue;
                }

                const ssize_t rc = read_retry(rx_fd.get(), buffer.data(), bulk_bytes);
                if (rc < 0)
                    throw std::runtime_error("RX read failed: " + std::string(std::strerror(errno)));
                if (rc == 0)
                    continue;

                const auto now = std::chrono::steady_clock::now();
                const double elapsed = std::chrono::duration<double>(now - start_time).count();
                {
                    std::lock_guard<std::mutex> lock(state_.mutex);
                    const size_t got_bytes = static_cast<size_t>(rc);
                    if (got_bytes < cfg.packet_bytes) {
                        state_.metrics.short_reads++;
                    } else if ((got_bytes % packet_stride) != 0u) {
                        state_.metrics.partial_reads++;
                    } else {
                        const size_t packets = got_bytes / packet_stride;
                        const auto* ptr = static_cast<const uint8_t*>(buffer.data());
                        bool display_taken = false;
                        const bool display_due =
                            now - last_display_time >=
                            std::chrono::milliseconds(cfg.display_interval_ms);
                        for (size_t i = 0; i < packets; ++i) {
                            const bool capture_display = display_due && !display_taken;
                            process_packet(state_,
                                           ptr + i * packet_stride,
                                           cfg.packet_bytes,
                                           capture_display,
                                           cfg.display);
                            if (capture_display) {
                                display_taken = true;
                                last_display_time = now;
                            }
                        }
                    }
                    if (elapsed > 0.0) {
                        state_.metrics.mib_s =
                            static_cast<double>(state_.metrics.bytes) / (1024.0 * 1024.0) / elapsed;
                        state_.metrics.msps =
                            static_cast<double>(state_.metrics.samples) / 1000000.0 / elapsed;
                    }
                }

                if (now - last_counter_time > std::chrono::milliseconds(500)) {
                    FnicCounters counters;
                    {
                        std::lock_guard<std::mutex> ctrl_lock(state_.ctrl_mutex);
                        counters = read_counters(ctrl);
                    }
                    std::lock_guard<std::mutex> lock(state_.mutex);
                    state_.counters = counters;
                    last_counter_time = now;
                }
            }

            if (cfg.control_bridge) {
                std::lock_guard<std::mutex> ctrl_lock(state_.ctrl_mutex);
                set_stream_enable(ctrl, false);
            }
            {
                std::lock_guard<std::mutex> lock(state_.mutex);
                state_.status = "Stopped";
                state_.running = false;
                state_.connected = false;
            }
        } catch (const std::exception& ex) {
            try {
                if (ctrl && cfg.control_bridge) {
                    std::lock_guard<std::mutex> ctrl_lock(state_.ctrl_mutex);
                    set_stream_enable(ctrl, false);
                }
            } catch (...) {
            }
            set_error(ex.what());
        }
        {
            std::lock_guard<std::mutex> lock(state_.mutex);
            if (state_.active_ctrl == ctrl) {
                state_.active_ctrl.reset();
                state_.active_ctrl_base.clear();
            }
        }
    }

    SharedState& state_;
    std::atomic<bool> stop_requested_ {false};
    std::thread worker_;
};

void fft_in_place(std::vector<std::complex<float>>& a)
{
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i) {
        size_t bit = n >> 1u;
        for (; j & bit; bit >>= 1u)
            j ^= bit;
        j ^= bit;
        if (i < j)
            std::swap(a[i], a[j]);
    }

    for (size_t len = 2; len <= n; len <<= 1u) {
        const float ang = static_cast<float>(-2.0 * PI / static_cast<double>(len));
        const std::complex<float> wlen(std::cos(ang), std::sin(ang));
        for (size_t i = 0; i < n; i += len) {
            std::complex<float> w(1.0f, 0.0f);
            for (size_t j = 0; j < len / 2u; ++j) {
                const std::complex<float> u = a[i + j];
                const std::complex<float> v = a[i + j + len / 2u] * w;
                a[i + j] = u + v;
                a[i + j + len / 2u] = u - v;
                w *= wlen;
            }
        }
    }
}

std::vector<float> make_spectrum_db(const std::vector<std::complex<float>>& samples)
{
    if (samples.size() < 64u)
        return {};

    size_t n = 64u;
    while ((n << 1u) <= samples.size() && (n << 1u) <= SPECTRUM_SAMPLES)
        n <<= 1u;

    std::vector<std::complex<float>> fft(n);
    const size_t start = samples.size() - n;
    for (size_t i = 0; i < n; ++i) {
        const float win = 0.5f - 0.5f * std::cos(static_cast<float>(2.0 * PI * i / (n - 1u)));
        fft[i] = samples[start + i] * win;
    }
    fft_in_place(fft);

    std::vector<float> db(n);
    float peak = -200.0f;
    for (size_t i = 0; i < n; ++i) {
        const size_t src = (i + n / 2u) % n;
        const float mag = std::abs(fft[src]) / static_cast<float>(n);
        db[i] = 20.0f * std::log10(std::max(mag, 1e-8f));
        peak = std::max(peak, db[i]);
    }
    for (auto& v : db)
        v = std::clamp(v - peak, -100.0f, 0.0f);
    return db;
}

float curve_to_y(float value, float min_v, float max_v, float y0, float y1)
{
    if (max_v <= min_v)
        return (y0 + y1) * 0.5f;
    const float t = std::clamp((value - min_v) / (max_v - min_v), 0.0f, 1.0f);
    return y1 - t * (y1 - y0);
}

void draw_grid(ImDrawList* draw, const ImVec2& min, const ImVec2& max, int vertical, int horizontal)
{
    const ImU32 grid = IM_COL32(55, 72, 73, 105);
    for (int i = 1; i < vertical; ++i) {
        const float x = min.x + (max.x - min.x) * static_cast<float>(i) / static_cast<float>(vertical);
        draw->AddLine(ImVec2(x, min.y), ImVec2(x, max.y), grid, 1.0f);
    }
    for (int i = 1; i < horizontal; ++i) {
        const float y = min.y + (max.y - min.y) * static_cast<float>(i) / static_cast<float>(horizontal);
        draw->AddLine(ImVec2(min.x, y), ImVec2(max.x, y), grid, 1.0f);
    }
}

void draw_iq_waveform_plot(const std::vector<float>& i_data,
                           const std::vector<float>& q_data,
                           float height,
                           float y_min,
                           float y_max)
{
    ImGui::TextUnformatted("I/Q waveform");
    ImGui::SameLine();
    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(IM_COL32(98, 195, 255, 255)), "I");
    ImGui::SameLine();
    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(IM_COL32(255, 185, 96, 255)), "Q");

    const ImVec2 size(ImGui::GetContentRegionAvail().x, height);
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    ImGui::InvisibleButton("iq_waveform_canvas", size);

    const ImVec2 max(origin.x + size.x, origin.y + size.y);
    draw->AddRectFilled(origin, max, IM_COL32(16, 22, 23, 255), 6.0f);
    draw_grid(draw, origin, max, 10, 6);

    const float y0 = origin.y + 8.0f;
    const float y1 = max.y - 8.0f;
    const ImVec2 zero_a(origin.x, curve_to_y(0.0f, y_min, y_max, y0, y1));
    const ImVec2 zero_b(max.x, zero_a.y);
    if (zero_a.y >= origin.y && zero_a.y <= max.y)
        draw->AddLine(zero_a, zero_b, IM_COL32(120, 138, 138, 180), 1.0f);

    auto draw_series = [&](const std::vector<float>& data, ImU32 color) {
        if (data.size() < 2)
            return;

        const size_t visible_count = data.size();
        const size_t step = std::max<size_t>(1u, visible_count / 2400u);
        draw->PushClipRect(origin, max, true);
        size_t prev = 0;
        for (size_t n = step; n < visible_count; n += step) {
            const float x0 = origin.x + size.x * static_cast<float>(prev) /
                                            static_cast<float>(visible_count - 1u);
            const float x1 = origin.x + size.x * static_cast<float>(n) /
                                            static_cast<float>(visible_count - 1u);
            draw->AddLine(ImVec2(x0, curve_to_y(data[prev], y_min, y_max, y0, y1)),
                          ImVec2(x1, curve_to_y(data[n], y_min, y_max, y0, y1)),
                          color,
                          1.2f);
            prev = n;
        }
        const size_t last = visible_count - 1u;
        if (prev != last) {
            const float x0 = origin.x + size.x * static_cast<float>(prev) /
                                            static_cast<float>(visible_count - 1u);
            const float x1 = origin.x + size.x;
            draw->AddLine(ImVec2(x0, curve_to_y(data[prev], y_min, y_max, y0, y1)),
                          ImVec2(x1, curve_to_y(data[last], y_min, y_max, y0, y1)),
                          color,
                          1.2f);
        }
        draw->PopClipRect();
    };

    draw_series(i_data, IM_COL32(98, 195, 255, 235));
    draw_series(q_data, IM_COL32(255, 185, 96, 225));
    draw->AddRect(origin, max, IM_COL32(76, 91, 91, 190), 6.0f);

    char top_label[32];
    char bottom_label[32];
    std::snprintf(top_label, sizeof(top_label), "%.3f", y_max);
    std::snprintf(bottom_label, sizeof(bottom_label), "%.3f", y_min);
    draw->AddText(ImVec2(origin.x + 8.0f, origin.y + 6.0f), IM_COL32(165, 183, 184, 210), top_label);
    draw->AddText(ImVec2(origin.x + 8.0f, max.y - 22.0f), IM_COL32(165, 183, 184, 210), bottom_label);
}

void draw_spectrum_trace(const char* label, const std::vector<float>& spectrum, float height)
{
    ImGui::TextUnformatted(label);
    const ImVec2 size(ImGui::GetContentRegionAvail().x, height);
    ImGui::InvisibleButton(label, size);
    const ImVec2 min = ImGui::GetItemRectMin();
    const ImVec2 max = ImGui::GetItemRectMax();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(min, max, IM_COL32(16, 22, 23, 255), 6.0f);
    draw_grid(draw, min, max, 10, 6);

    if (spectrum.size() < 2) {
        draw->AddText(ImVec2(min.x + 12.0f, min.y + 12.0f), IM_COL32(145, 168, 184, 220), "Waiting for spectrum");
        return;
    }

    const float y0 = min.y + 8.0f;
    const float y1 = max.y - 28.0f;
    std::vector<ImVec2> pts;
    const size_t count = std::min<size_t>(
        spectrum.size(), static_cast<size_t>(std::max(32.0f, max.x - min.x)));
    pts.reserve(count);
    for (size_t n = 0; n < count; ++n) {
        const size_t src = n * (spectrum.size() - 1u) / (count - 1u);
        const float x = min.x + (max.x - min.x) * static_cast<float>(n) /
                                    static_cast<float>(count - 1u);
        pts.emplace_back(x, curve_to_y(spectrum[src], -100.0f, 0.0f, y0, y1));
    }

    draw->PushClipRect(min, max, true);
    draw->AddPolyline(pts.data(), static_cast<int>(pts.size()), IM_COL32(98, 195, 255, 70), 0, 2.6f);
    draw->AddPolyline(pts.data(), static_cast<int>(pts.size()), IM_COL32(198, 238, 255, 238), 0, 1.2f);
    draw->PopClipRect();
    draw->AddRect(min, max, IM_COL32(76, 91, 91, 190), 6.0f);
    draw->AddText(ImVec2(min.x + 10.0f, max.y - 22.0f), IM_COL32(150, 174, 190, 210), "-Fs/2");
    draw->AddText(ImVec2((min.x + max.x) * 0.5f - 12.0f, max.y - 22.0f), IM_COL32(150, 174, 190, 210), "0");
    draw->AddText(ImVec2(max.x - 48.0f, max.y - 22.0f), IM_COL32(150, 174, 190, 210), "+Fs/2");
}

ImU32 waterfall_color(float db)
{
    const float t = std::clamp((db + 95.0f) / 95.0f, 0.0f, 1.0f);
    const float r = std::clamp((t - 0.48f) * 2.2f, 0.0f, 1.0f);
    const float g = std::clamp(t * 1.35f, 0.0f, 1.0f);
    const float b = std::clamp(0.22f + (1.0f - std::abs(t - 0.42f) * 1.7f) * 0.72f, 0.0f, 1.0f);
    return IM_COL32(static_cast<int>(r * 255.0f),
                    static_cast<int>(g * 220.0f),
                    static_cast<int>(b * 255.0f),
                    255);
}

void draw_waterfall_trace(const char* label, const WaterfallHistory& waterfall, float height)
{
    ImGui::TextUnformatted(label);
    const ImVec2 size(ImGui::GetContentRegionAvail().x, height);
    ImGui::InvisibleButton(label, size);
    const ImVec2 min = ImGui::GetItemRectMin();
    const ImVec2 max = ImGui::GetItemRectMax();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(min, max, IM_COL32(16, 22, 23, 255), 6.0f);

    if (waterfall.rows.empty()) {
        draw->AddText(ImVec2(min.x + 12.0f, min.y + 12.0f), IM_COL32(145, 168, 184, 220), "Waiting for waterfall");
        draw->AddRect(min, max, IM_COL32(76, 91, 91, 190), 6.0f);
        return;
    }

    const float plot_bottom = max.y - 26.0f;
    const float row_h = std::max(1.0f, (plot_bottom - min.y) / static_cast<float>(WATERFALL_ROWS));
    const size_t columns = std::min<size_t>(WATERFALL_BINS, static_cast<size_t>(std::max(16.0f, max.x - min.x)));
    const float col_w = (max.x - min.x) / static_cast<float>(columns);

    draw->PushClipRect(min, ImVec2(max.x, plot_bottom), true);
    for (size_t row = 0; row < waterfall.rows.size(); ++row) {
        const auto& bins = waterfall.rows[row];
        const float y0 = min.y + static_cast<float>(row) * row_h;
        const float y1 = y0 + row_h + 0.5f;
        for (size_t col = 0; col < columns; ++col) {
            const size_t src = col * (bins.size() - 1u) / (columns - 1u);
            const float x0 = min.x + static_cast<float>(col) * col_w;
            const float x1 = (col + 1u == columns) ? max.x : x0 + col_w + 0.5f;
            draw->AddRectFilled(ImVec2(x0, y0), ImVec2(x1, y1), waterfall_color(bins[src]));
        }
    }
    draw->PopClipRect();
    draw_grid(draw, min, ImVec2(max.x, plot_bottom), 10, 4);
    draw->AddRect(min, max, IM_COL32(76, 91, 91, 190), 6.0f);
    draw->AddText(ImVec2(min.x + 10.0f, max.y - 22.0f), IM_COL32(150, 174, 190, 210), "-Fs/2");
    draw->AddText(ImVec2((min.x + max.x) * 0.5f - 12.0f, max.y - 22.0f), IM_COL32(150, 174, 190, 210), "0");
    draw->AddText(ImVec2(max.x - 48.0f, max.y - 22.0f), IM_COL32(150, 174, 190, 210), "+Fs/2");
}

void draw_metric(const char* label, const std::string& value)
{
    ImGui::TextDisabled("%s", label);
    ImGui::TextColored(ImVec4(0.80f, 0.94f, 1.0f, 1.0f), "%s", value.c_str());
}

void draw_metric(const char* label, const char* fmt, double value)
{
    char buf[64];
    std::snprintf(buf, sizeof(buf), fmt, value);
    draw_metric(label, std::string(buf));
}

void draw_labeled_input_text(const char* label, char* buffer, size_t buffer_size)
{
    ImGui::TextDisabled("%s", label);
    ImGui::PushItemWidth(-1.0f);
    ImGui::InputText((std::string("##") + label).c_str(), buffer, buffer_size);
    ImGui::PopItemWidth();
}

void draw_labeled_input_int(const char* label, int* value)
{
    ImGui::TextDisabled("%s", label);
    ImGui::PushItemWidth(-1.0f);
    ImGui::InputInt((std::string("##") + label).c_str(), value, 0, 0);
    ImGui::PopItemWidth();
}

void apply_fnic_style()
{
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 0.0f;
    style.ChildRounding = 6.0f;
    style.FrameRounding = 5.0f;
    style.PopupRounding = 5.0f;
    style.GrabRounding = 5.0f;
    style.ScrollbarRounding = 5.0f;
    style.TabRounding = 5.0f;
    style.WindowPadding = ImVec2(14.0f, 12.0f);
    style.FramePadding = ImVec2(9.0f, 6.0f);
    style.ItemSpacing = ImVec2(9.0f, 8.0f);
    style.ItemInnerSpacing = ImVec2(7.0f, 5.0f);

    ImVec4* colors = style.Colors;
    colors[ImGuiCol_WindowBg] = ImVec4(0.05f, 0.08f, 0.11f, 1.0f);
    colors[ImGuiCol_ChildBg] = ImVec4(0.07f, 0.11f, 0.15f, 1.0f);
    colors[ImGuiCol_PopupBg] = ImVec4(0.08f, 0.12f, 0.16f, 0.98f);
    colors[ImGuiCol_Border] = ImVec4(0.17f, 0.28f, 0.36f, 1.0f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.10f, 0.16f, 0.22f, 1.0f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.14f, 0.23f, 0.31f, 1.0f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.17f, 0.28f, 0.38f, 1.0f);
    colors[ImGuiCol_Button] = ImVec4(0.12f, 0.28f, 0.40f, 1.0f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.17f, 0.39f, 0.55f, 1.0f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.20f, 0.48f, 0.66f, 1.0f);
    colors[ImGuiCol_Header] = ImVec4(0.12f, 0.25f, 0.34f, 1.0f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.16f, 0.34f, 0.47f, 1.0f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.20f, 0.45f, 0.60f, 1.0f);
    colors[ImGuiCol_CheckMark] = ImVec4(0.35f, 0.86f, 1.0f, 1.0f);
    colors[ImGuiCol_SliderGrab] = ImVec4(0.38f, 0.76f, 0.95f, 1.0f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(0.55f, 0.90f, 1.0f, 1.0f);
    colors[ImGuiCol_Tab] = ImVec4(0.10f, 0.17f, 0.23f, 1.0f);
    colors[ImGuiCol_TabHovered] = ImVec4(0.17f, 0.35f, 0.48f, 1.0f);
    colors[ImGuiCol_TabActive] = ImVec4(0.14f, 0.28f, 0.39f, 1.0f);
}

std::string fmt_u64(uint64_t value)
{
    std::ostringstream oss;
    oss << value;
    return oss.str();
}

} // namespace

int main(int argc, char** argv)
{
    ReaderConfig cfg;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--base" && i + 1 < argc) {
            cfg.base = argv[++i];
        } else if (arg == "--packet-bytes" && i + 1 < argc) {
            cfg.packet_bytes = static_cast<uint32_t>(std::stoul(argv[++i]));
        } else if (arg == "--sample-rate" && i + 1 < argc) {
            ++i;
        } else if (arg == "--no-control-bridge") {
            cfg.control_bridge = false;
        }
    }

    if (!glfwInit()) {
        std::fprintf(stderr, "failed to initialize GLFW\n");
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1500, 920, "T510-FNIC IQ Console", nullptr, nullptr);
    if (!window) {
        std::fprintf(stderr, "failed to create GLFW window\n");
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    if (glewInit() != GLEW_OK) {
        std::fprintf(stderr, "failed to initialize GLEW\n");
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    (void)io;
    ImGui::StyleColorsDark();
    apply_fnic_style();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    SharedState shared;
    FnicReader reader(shared);
    char base_text[160] = "/dev/xdma0";
    int packet_bytes_ui = static_cast<int>(cfg.packet_bytes);
    int bulk_packets_ui = static_cast<int>(cfg.bulk_packets);
    int display_interval_ms_ui = static_cast<int>(cfg.display_interval_ms);
    bool control_bridge_ui = cfg.control_bridge;
    bool swap_iq_ui = cfg.display.swap_iq;
    bool invert_i_ui = cfg.display.invert_i;
    bool invert_q_ui = cfg.display.invert_q;
    bool auto_scale_ui = true;
    int t510_target_ui = FNIC_TARGET_T510;
    double rx_lo_mhz_ui = 1850.0;
    std::string rfdc_status = "Idle";
    WaterfallHistory waterfall;
    uint64_t last_waterfall_packets = 0;

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        std::vector<float> wave_i;
        std::vector<float> wave_q;
        std::vector<std::complex<float>> spectrum_samples;
        AppMetrics metrics;
        FnicCounters counters;
        std::string status;
        std::string error;
        bool running = false;
        std::shared_ptr<fnic_xdma_ctrl> active_ctrl;
        std::string active_ctrl_base;
        {
            std::lock_guard<std::mutex> lock(shared.mutex);
            wave_i = shared.wave_i;
            wave_q = shared.wave_q;
            spectrum_samples = shared.spectrum_samples;
            metrics = shared.metrics;
            counters = shared.counters;
            status = shared.status;
            error = shared.error;
            running = shared.running;
            active_ctrl = shared.active_ctrl;
            active_ctrl_base = shared.active_ctrl_base;
        }
        const auto get_rfdc_ctrl = [&]() {
            const std::string base = default_base(base_text);
            if (active_ctrl && active_ctrl_base == base)
                return active_ctrl;
            return make_ctrl_only(base);
        };

        const ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->WorkPos);
        ImGui::SetNextWindowSize(viewport->WorkSize);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        ImGui::Begin("T510-FNIC IQ Console",
                     nullptr,
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                         ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);
        ImGui::PopStyleVar(2);

        const uint32_t fifo_levels = static_cast<uint32_t>(counters.fifo_levels);
        ImGui::TextColored(ImVec4(0.46f, 0.86f, 0.98f, 1.0f), "T510-FNIC IQ Console");
        ImGui::SameLine();
        ImGui::TextDisabled("Aurora/XDMA live capture workspace");
        ImGui::SameLine(ImGui::GetWindowWidth() - 280.0f);
        ImGui::TextColored(running ? ImVec4(0.42f, 0.95f, 0.62f, 1.0f) :
                                    ImVec4(0.80f, 0.84f, 0.88f, 1.0f),
                           "%s", status.c_str());
        if (!error.empty()) {
            ImGui::SameLine();
            ImGui::TextColored(ImVec4(1.0f, 0.38f, 0.28f, 1.0f), "%s", error.c_str());
        }
        ImGui::Spacing();

        static float left_width = 430.0f;
        static bool resize_left_active = false;
        constexpr float kSplitterWidth = 7.0f;
        constexpr float kMinLeftWidth = 340.0f;
        constexpr float kMinMainWidth = 560.0f;
        const ImVec2 main_avail = ImGui::GetContentRegionAvail();
        const float max_left_width =
            std::max(kMinLeftWidth, main_avail.x - kSplitterWidth - kMinMainWidth);
        if (resize_left_active && ImGui::IsMouseDragging(ImGuiMouseButton_Left, 0.0f)) {
            left_width += ImGui::GetIO().MouseDelta.x;
        }
        left_width = std::max(kMinLeftWidth, std::min(left_width, max_left_width));

        ImGui::BeginChild("ControlPane", ImVec2(left_width, 0.0f), true);
        ImGui::TextColored(ImVec4(0.55f, 0.86f, 0.98f, 1.0f), "Device");
        ImGui::BeginDisabled(running);
        draw_labeled_input_text("XDMA base", base_text, sizeof(base_text));
        draw_labeled_input_int("Packet bytes", &packet_bytes_ui);
        draw_labeled_input_int("Bulk packets", &bulk_packets_ui);
        draw_labeled_input_int("Display interval ms", &display_interval_ms_ui);
        ImGui::TextDisabled("Sample rate: 245.760 MSPS");
        ImGui::Checkbox("Control FNIC RX bridge", &control_bridge_ui);
        ImGui::Checkbox("Swap I/Q", &swap_iq_ui);
        ImGui::Checkbox("Invert I", &invert_i_ui);
        ImGui::Checkbox("Invert Q", &invert_q_ui);
        ImGui::EndDisabled();
        ImGui::Checkbox("Auto waveform scale", &auto_scale_ui);

        ImGui::Spacing();
        if (!running) {
            if (ImGui::Button("Start", ImVec2(-1.0f, 34.0f))) {
                cfg.base = base_text;
                cfg.packet_bytes = static_cast<uint32_t>(std::max(packet_bytes_ui, 32));
                cfg.sample_rate_hz = 245760000u;
                cfg.bulk_packets = static_cast<size_t>(std::max(bulk_packets_ui, 1));
                cfg.display_interval_ms =
                    static_cast<uint32_t>(std::max(display_interval_ms_ui, 1));
                cfg.control_bridge = control_bridge_ui;
                cfg.display.swap_iq = swap_iq_ui;
                cfg.display.invert_i = invert_i_ui;
                cfg.display.invert_q = invert_q_ui;
                waterfall.rows.clear();
                last_waterfall_packets = 0;
                reader.start(cfg);
            }
        } else if (ImGui::Button("Stop", ImVec2(-1.0f, 34.0f))) {
            reader.stop();
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.55f, 0.86f, 0.98f, 1.0f), "RFDC");
        ImGui::TextDisabled("PS-side RFDC control via FNIC mailbox");
        draw_labeled_input_int("T510 target", &t510_target_ui);
        ImGui::TextDisabled("RX LO MHz");
        ImGui::PushItemWidth(-1.0f);
        ImGui::InputDouble("##RX LO MHz", &rx_lo_mhz_ui, 1.0, 10.0, "%.6f");
        ImGui::PopItemWidth();

        if (ImGui::Button("Read RX LO", ImVec2((left_width - 40.0f) * 0.5f, 30.0f))) {
            try {
                const auto ctrl = get_rfdc_ctrl();
                uint64_t freq_hz = 0;
                {
                    std::lock_guard<std::mutex> ctrl_lock(shared.ctrl_mutex);
                    freq_hz = get_t510_rx_freq_hz(
                        ctrl,
                        static_cast<uint8_t>(std::clamp(t510_target_ui, 0, 255)));
                }
                rx_lo_mhz_ui = static_cast<double>(freq_hz) / 1000000.0;
                std::ostringstream oss;
                oss << "RX LO " << rx_lo_mhz_ui << " MHz";
                rfdc_status = oss.str();
            } catch (const std::exception& ex) {
                rfdc_status = std::string("Read failed: ") + ex.what();
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Apply RX LO", ImVec2(-1.0f, 30.0f))) {
            try {
                const double clamped_mhz = std::max(0.0, rx_lo_mhz_ui);
                const uint64_t freq_hz =
                    static_cast<uint64_t>(clamped_mhz * 1000000.0 + 0.5);
                const auto ctrl = get_rfdc_ctrl();
                uint64_t actual_hz = 0;
                {
                    std::lock_guard<std::mutex> ctrl_lock(shared.ctrl_mutex);
                    actual_hz =
                        set_t510_rx_freq_hz(ctrl,
                                            static_cast<uint8_t>(std::clamp(t510_target_ui, 0, 255)),
                                            freq_hz);
                }
                rx_lo_mhz_ui = static_cast<double>(actual_hz) / 1000000.0;
                std::ostringstream oss;
                oss << "Applied RX LO " << rx_lo_mhz_ui << " MHz";
                rfdc_status = oss.str();
            } catch (const std::exception& ex) {
                rfdc_status = std::string("Apply failed: ") + ex.what();
            }
        }
        ImGui::TextWrapped("%s", rfdc_status.c_str());

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.55f, 0.86f, 0.98f, 1.0f), "Counters");
        ImGui::Text("Aurora status 0x%llx", static_cast<unsigned long long>(counters.aurora_status));
        ImGui::Text("XDMA status   0x%llx", static_cast<unsigned long long>(counters.xdma_status));
        ImGui::Text("FIFO wr %u  rd %u",
                    static_cast<unsigned>(fifo_levels >> 16u),
                    static_cast<unsigned>(fifo_levels & 0xffffu));
        ImGui::Text("Aurora frames %llu", static_cast<unsigned long long>(counters.aurora_frames));
        ImGui::Text("XDMA frames   %llu", static_cast<unsigned long long>(counters.xdma_frames));
        ImGui::Text("Backpressure  %llu", static_cast<unsigned long long>(counters.xdma_backpressure));
        ImGui::Text("Drops %llu  Overflows %llu  Seq %llu",
                    static_cast<unsigned long long>(counters.aurora_drops),
                    static_cast<unsigned long long>(counters.aurora_overflows),
                    static_cast<unsigned long long>(counters.aurora_seq_jumps));
        ImGui::EndChild();

        ImGui::SameLine(0.0f, 0.0f);
        const ImVec2 splitter_pos = ImGui::GetCursorScreenPos();
        ImGui::InvisibleButton("main_splitter", ImVec2(kSplitterWidth, main_avail.y));
        resize_left_active = ImGui::IsItemActive();
        const ImU32 splitter_color =
            ImGui::IsItemHovered() || ImGui::IsItemActive()
                ? IM_COL32(74, 178, 220, 210)
                : IM_COL32(38, 66, 86, 170);
        ImGui::GetWindowDrawList()->AddRectFilled(
            ImVec2(splitter_pos.x + 2.0f, splitter_pos.y),
            ImVec2(splitter_pos.x + kSplitterWidth - 2.0f, splitter_pos.y + main_avail.y),
            splitter_color,
            3.0f);

        ImGui::SameLine(0.0f, 0.0f);
        ImGui::BeginChild("MainPane", ImVec2(0.0f, 0.0f), false);

        ImGui::BeginChild("MetricsBar", ImVec2(0.0f, 96.0f), true);
        ImGui::Columns(6, "metric_columns", false);
        draw_metric("RX throughput", "%.2f MiB/s", metrics.mib_s);
        ImGui::NextColumn();
        draw_metric("Sample rate", "245.760 MSPS");
        ImGui::NextColumn();
        draw_metric("RX samples/s", "%.3f MSPS", metrics.msps);
        ImGui::NextColumn();
        draw_metric("Packets", fmt_u64(metrics.packets));
        ImGui::NextColumn();
        draw_metric("Lost packets", fmt_u64(metrics.lost_packets));
        ImGui::NextColumn();
        draw_metric("Last seq", fmt_u64(metrics.last_seq));
        ImGui::Columns(1);
        ImGui::EndChild();

        ImGui::BeginChild("StatusStrip", ImVec2(0.0f, 58.0f), true);
        ImGui::Text("SID %u   Seq jumps %s   Bad magic %s   Length mismatch %s   Short reads %s   Partial reads %s",
                    unsigned(metrics.last_sid),
                    fmt_u64(metrics.seq_jumps).c_str(),
                    fmt_u64(metrics.bad_magic).c_str(),
                    fmt_u64(metrics.length_mismatch).c_str(),
                    fmt_u64(metrics.short_reads).c_str(),
                    fmt_u64(metrics.partial_reads).c_str());
        ImGui::Text("Display segment: I peak %.5f   Q peak %.5f   IQ RMS %.5f",
                    metrics.display_i_peak,
                    metrics.display_q_peak,
                    metrics.display_rms);
        ImGui::EndChild();

        ImGui::Spacing();
        if (!wave_i.empty()) {
            float y_min = -1.0f;
            float y_max = 1.0f;
            if (auto_scale_ui) {
                const float peak = std::max({metrics.display_i_peak,
                                             metrics.display_q_peak,
                                             0.001f});
                const float bound = std::min(1.0f, peak * 1.25f);
                y_min = -bound;
                y_max = bound;
            }
            const std::vector<float> spectrum_db = make_spectrum_db(spectrum_samples);
            if (!spectrum_db.empty() && metrics.packets != last_waterfall_packets) {
                waterfall.push(spectrum_db);
                last_waterfall_packets = metrics.packets;
            }
            draw_iq_waveform_plot(wave_i, wave_q, 220.0f, y_min, y_max);
            draw_spectrum_trace("Spectrum dBFS relative", spectrum_db, 210.0f);
            draw_waterfall_trace("Waterfall", waterfall, 210.0f);
        } else {
            ImGui::BeginChild("EmptyState", ImVec2(0.0f, 0.0f), true);
            ImGui::TextDisabled("Waiting for IQ samples");
            ImGui::EndChild();
        }

        ImGui::EndChild();
        ImGui::End();

        ImGui::Render();
        int display_w = 0;
        int display_h = 0;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(0.08f, 0.09f, 0.11f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    reader.stop();
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
