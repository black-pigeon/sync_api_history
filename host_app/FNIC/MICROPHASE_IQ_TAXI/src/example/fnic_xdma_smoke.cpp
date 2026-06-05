#include "../driver/M300/m300_xdma_impl.hpp"
#include "../driver/M300/m300_xdma_protocol.hpp"
#include "include/sdr/core/xdma_zero_copy.hpp"

#include <csignal>
#include <algorithm>
#include <chrono>
#include <cinttypes>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <thread>
#include <iostream>
#include <memory>
#include <poll.h>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unistd.h>
#include <vector>

using namespace sdr::driver;

namespace {

volatile std::sig_atomic_t g_stop_requested = 0;

void fnic_handle_stop_signal(int)
{
    g_stop_requested = 1;
}

constexpr uint32_t FNIC_REG_VERSION = 0x00010000u;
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
constexpr auto FNIC_RX_STOP_SETTLE = std::chrono::milliseconds(300);
constexpr auto FNIC_RX_START_SETTLE = std::chrono::milliseconds(0);
constexpr size_t FNIC_XDMA_ALIGNMENT = 4096u;
constexpr size_t FNIC_XDMA_CHAR_XFER_BYTES_MAX = 255u * 4096u;
constexpr size_t FNIC_RX_HEADER_BYTES = 16u;

std::string default_base(const std::string& base)
{
    return base.empty() ? std::string("/dev/xdma0") : base;
}

size_t align_up(size_t value, size_t align)
{
    return ((value + align - 1) / align) * align;
}

std::string fnic_resolve_rx_c2h_path(const std::string& base)
{
    if (base.find('=') == std::string::npos)
        return base + "_c2h_1";

    size_t begin = 0;
    while (begin < base.size()) {
        const size_t end = base.find(',', begin);
        const std::string item =
            base.substr(begin, end == std::string::npos ? std::string::npos : end - begin);
        const size_t eq = item.find('=');
        if (eq != std::string::npos && item.substr(0, eq) == "rx")
            return item.substr(eq + 1);
        if (end == std::string::npos)
            break;
        begin = end + 1;
    }
    return "/dev/xdma0_c2h_1";
}

std::string fnic_resolve_ctrl_h2c_path(const std::string& base)
{
    if (base.find('=') == std::string::npos)
        return base + "_h2c_0";

    size_t begin = 0;
    while (begin < base.size()) {
        const size_t end = base.find(',', begin);
        const std::string item =
            base.substr(begin, end == std::string::npos ? std::string::npos : end - begin);
        const size_t eq = item.find('=');
        if (eq != std::string::npos && item.substr(0, eq) == "ctrl")
            return item.substr(eq + 1);
        if (end == std::string::npos)
            break;
        begin = end + 1;
    }
    return "/dev/xdma0_h2c_0";
}

std::string fnic_resolve_resp_c2h_path(const std::string& base)
{
    if (base.find('=') == std::string::npos)
        return base + "_c2h_0";

    size_t begin = 0;
    while (begin < base.size()) {
        const size_t end = base.find(',', begin);
        const std::string item =
            base.substr(begin, end == std::string::npos ? std::string::npos : end - begin);
        const size_t eq = item.find('=');
        if (eq != std::string::npos && item.substr(0, eq) == "resp")
            return item.substr(eq + 1);
        if (end == std::string::npos)
            break;
        begin = end + 1;
    }
    return "/dev/xdma0_c2h_0";
}

sdr::core::zero_copy_xport_params make_fnic_xport_params(size_t recv_frames,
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

std::shared_ptr<m300_xdma_ctrl> make_fnic_ctrl_only(const std::string& base)
{
    const auto ctrl_params = make_fnic_xport_params(16u, 16u, 32u, 32u);
    const auto ctrl_xport = sdr::core::xdma_zero_copy::make(
        sdr::core::xdma_zero_copy_params{
            fnic_resolve_ctrl_h2c_path(base),
            std::string(),
            fnic_resolve_ctrl_h2c_path(base),
            32u,
            0u,
            false,
            false},
        ctrl_params);
    const auto resp_xport = sdr::core::xdma_zero_copy::make(
        sdr::core::xdma_zero_copy_params{
            fnic_resolve_resp_c2h_path(base),
            fnic_resolve_resp_c2h_path(base),
            std::string(),
            32u,
            0u,
            false,
            false},
        ctrl_params);
    return std::make_shared<m300_xdma_ctrl>(ctrl_xport, resp_xport);
}

bool wait_fd_readable(int fd, double timeout_sec)
{
    if (timeout_sec < 0.0)
        timeout_sec = 0.0;

    struct pollfd pfd {};
    pfd.fd = fd;
    pfd.events = POLLIN;
    const int timeout_ms = static_cast<int>(timeout_sec * 1000.0);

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

void write_all_retry(int fd, const void* buf, size_t len)
{
    const auto* p = static_cast<const uint8_t*>(buf);
    size_t done = 0;
    while (done < len) {
        const ssize_t rc = ::write(fd, p + done, len - done);
        if (rc < 0) {
            if (errno == EINTR)
                continue;
            throw std::runtime_error("failed to write CS16 capture: " +
                                     std::string(std::strerror(errno)));
        }
        if (rc == 0)
            throw std::runtime_error("failed to write CS16 capture: short write");
        done += static_cast<size_t>(rc);
    }
}

class AlignedBuffer {
public:
    explicit AlignedBuffer(size_t bytes)
    {
        if (::posix_memalign(&ptr_, FNIC_XDMA_ALIGNMENT, bytes) != 0)
            throw std::runtime_error("failed to allocate aligned RX bulk buffer");
    }

    ~AlignedBuffer()
    {
        std::free(ptr_);
    }

    void* data()
    {
        return ptr_;
    }

private:
    void* ptr_ = nullptr;
};

class FdGuard {
public:
    explicit FdGuard(int fd = -1) : fd_(fd)
    {
    }

    ~FdGuard()
    {
        if (fd_ >= 0)
            ::close(fd_);
    }

    int get() const
    {
        return fd_;
    }

    void reset(int fd = -1)
    {
        if (fd_ >= 0)
            ::close(fd_);
        fd_ = fd;
    }

private:
    int fd_ = -1;
};

m300_ctrl_response fnic_write_reg64(const std::shared_ptr<m300_xdma_ctrl>& ctrl,
                                    uint8_t target,
                                    uint32_t addr,
                                    uint64_t value,
                                    double timeout_sec = 1.0)
{
    return ctrl->send_command(M300_CMD_WRITE_REG, 0x02, target, addr,
                              static_cast<uint32_t>(value),
                              static_cast<uint32_t>(value >> 32),
                              0, 0, timeout_sec);
}

uint64_t fnic_read_reg64(const std::shared_ptr<m300_xdma_ctrl>& ctrl,
                         uint8_t target,
                         uint32_t addr,
                         double timeout_sec = 1.0)
{
    const auto resp = ctrl->send_command(M300_CMD_READ_REG, 0x01, target, addr,
                                         0, 0, 0, 0, timeout_sec);
    return (static_cast<uint64_t>(resp.pkt.value1) << 32) | resp.pkt.value0;
}

void fnic_set_stream_enable(const std::shared_ptr<m300_xdma_ctrl>& ctrl,
                            bool enable)
{
    (void)fnic_write_reg64(ctrl, FNIC_TARGET_GLOBAL, FNIC_REG_STREAM_ENABLE,
                           enable ? 1u : 0u);
    std::this_thread::sleep_for(enable ? FNIC_RX_START_SETTLE :
                                         FNIC_RX_STOP_SETTLE);
}

struct fnic_rx_bridge_counters {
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

fnic_rx_bridge_counters read_rx_bridge_counters(const std::shared_ptr<m300_xdma_ctrl>& ctrl)
{
    fnic_rx_bridge_counters c;
    c.aurora_status = fnic_read_reg64(ctrl, FNIC_TARGET_GLOBAL, FNIC_REG_AURORA_STATUS);
    c.aurora_frames = fnic_read_reg64(ctrl, FNIC_TARGET_GLOBAL, FNIC_REG_AURORA_RX_FRAMES);
    c.aurora_drops = fnic_read_reg64(ctrl, FNIC_TARGET_GLOBAL, FNIC_REG_AURORA_RX_DROPS);
    c.aurora_overflows = fnic_read_reg64(ctrl, FNIC_TARGET_GLOBAL, FNIC_REG_AURORA_RX_OVERFLOWS);
    c.aurora_seq_jumps = fnic_read_reg64(ctrl, FNIC_TARGET_GLOBAL, FNIC_REG_AURORA_RX_SEQ_JUMPS);
    c.fifo_levels = fnic_read_reg64(ctrl, FNIC_TARGET_GLOBAL, FNIC_REG_RX_FIFO_LEVELS);
    c.xdma_status = fnic_read_reg64(ctrl, FNIC_TARGET_GLOBAL, FNIC_REG_XDMA_STATUS);
    c.xdma_frames = fnic_read_reg64(ctrl, FNIC_TARGET_GLOBAL, FNIC_REG_XDMA_RX_FRAMES);
    c.xdma_backpressure = fnic_read_reg64(ctrl, FNIC_TARGET_GLOBAL, FNIC_REG_XDMA_RX_BACKPRESSURE);
    return c;
}

void print_rx_bridge_counters(const char* label, const fnic_rx_bridge_counters& c)
{
    const uint32_t fifo_levels = static_cast<uint32_t>(c.fifo_levels);
    const uint16_t fifo_wr = static_cast<uint16_t>(fifo_levels >> 16);
    const uint16_t fifo_rd = static_cast<uint16_t>(fifo_levels & 0xffffu);

    std::cout << label
              << ": aurora_status=0x" << std::hex << c.aurora_status
              << " xdma_status=0x" << c.xdma_status << std::dec
              << " aurora_frames=" << c.aurora_frames
              << " aurora_drops=" << c.aurora_drops
              << " aurora_overflows=" << c.aurora_overflows
              << " aurora_seq_jumps=" << c.aurora_seq_jumps
              << " fifo_wr=" << fifo_wr
              << " fifo_rd=" << fifo_rd
              << " xdma_frames=" << c.xdma_frames
              << " xdma_backpressure=" << c.xdma_backpressure << "\n";
}

bool fnic_rx_bridge_looks_empty(const fnic_rx_bridge_counters& c)
{
    const uint32_t fifo_levels = static_cast<uint32_t>(c.fifo_levels);
    const uint16_t fifo_wr = static_cast<uint16_t>(fifo_levels >> 16);
    const uint16_t fifo_rd = static_cast<uint16_t>(fifo_levels & 0xffffu);
    return fifo_wr == fifo_rd;
}

bool wait_for_rx_bridge_empty(const std::shared_ptr<m300_xdma_ctrl>& ctrl,
                              const char* label,
                              std::chrono::milliseconds timeout)
{
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    fnic_rx_bridge_counters last;
    do {
        last = read_rx_bridge_counters(ctrl);
        if (fnic_rx_bridge_looks_empty(last))
            return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    } while (std::chrono::steady_clock::now() < deadline);

    print_rx_bridge_counters(label, last);
    return false;
}

class FnicRxShutdownGuard {
public:
    explicit FnicRxShutdownGuard(std::shared_ptr<m300_xdma_ctrl> ctrl) :
        ctrl_(std::move(ctrl))
    {
    }

    ~FnicRxShutdownGuard()
    {
        shutdown("rx_bridge_shutdown_not_empty");
    }

    void release()
    {
        armed_ = false;
    }

    void shutdown(const char* label) noexcept
    {
        if (!armed_)
            return;
        armed_ = false;
        try {
            fnic_set_stream_enable(ctrl_, false);
            (void)wait_for_rx_bridge_empty(ctrl_, label, std::chrono::milliseconds(2000));
        } catch (const std::exception& ex) {
            std::cerr << "rx_shutdown_error: " << ex.what() << "\n";
        } catch (...) {
            std::cerr << "rx_shutdown_error: unknown exception\n";
        }
    }

private:
    std::shared_ptr<m300_xdma_ctrl> ctrl_;
    bool armed_ = true;
};

bool process_fnic_rx_packet(const uint8_t* p,
                            uint32_t packet_bytes,
                            bool bandwidth,
                            int save_cs16_fd,
                            size_t packet_index,
                            uint16_t& expected_seq,
                            bool& have_seq,
                            uint64_t& bytes,
                            uint64_t& seq_jumps,
                            uint64_t& lost_packets,
                            size_t& packets_received)
{
    const m300_header hdr = parse_header(p);
    if (hdr.magic_type != M300_MAGIC_RX) {
        std::cerr << "bad magic: 0x" << std::hex << hdr.magic_type << std::dec << "\n";
        return false;
    }
    if (hdr.length != packet_bytes) {
        throw std::runtime_error("FNIC RX packet length mismatch: expected " +
                                 std::to_string(packet_bytes) +
                                 " got " + std::to_string(hdr.length));
    }

    if (!have_seq) {
        expected_seq = static_cast<uint16_t>(hdr.seq + 1u);
        have_seq = true;
    } else {
        const uint16_t lost = static_cast<uint16_t>(hdr.seq - expected_seq);
        if (lost != 0) {
            seq_jumps++;
            lost_packets += lost;
            if (!bandwidth) {
                std::cerr << "seq jump expected=" << expected_seq
                          << " got=" << hdr.seq
                          << " lost=" << lost << "\n";
            }
        }
        expected_seq = static_cast<uint16_t>(hdr.seq + 1u);
    }

    if (save_cs16_fd >= 0) {
        if (hdr.length < FNIC_RX_HEADER_BYTES)
            throw std::runtime_error("FNIC RX packet is too short for CS16 payload");
        write_all_retry(save_cs16_fd, p + FNIC_RX_HEADER_BYTES,
                        hdr.length - FNIC_RX_HEADER_BYTES);
    }

    bytes += hdr.length;
    packets_received++;
    if (!bandwidth) {
        std::cout << "rx[" << packet_index << "] seq=" << hdr.seq
                  << " sid=" << unsigned(hdr.sid)
                  << " len=" << hdr.length << "\n";
    }
    return true;
}

}

int fnic_xdma_smoke_main(int argc, char** argv)
{
    std::string base = "/dev/xdma0";
    size_t rx_reads = 8;
    uint32_t packet_bytes = 17024u;
    bool start_only = false;
    bool bandwidth = false;
    bool keep_running = false;
    bool start_counters = true;
    bool status_only = false;
    bool poll_status = false;
    double read_timeout_sec = 1.0;
    size_t bulk_packets = 1;
    size_t prime_reads = 0;
    std::string save_cs16_path;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--base" && i + 1 < argc) {
            base = argv[++i];
        } else if (arg == "--reads" && i + 1 < argc) {
            rx_reads = static_cast<size_t>(std::stoull(argv[++i]));
        } else if (arg == "--packet-bytes" && i + 1 < argc) {
            packet_bytes = static_cast<uint32_t>(std::stoul(argv[++i]));
        } else if ((arg == "--read-timeout" || arg == "--read-timeout-sec") && i + 1 < argc) {
            read_timeout_sec = std::stod(argv[++i]);
        } else if (arg == "--start-only") {
            start_only = true;
        } else if (arg == "--status-only") {
            status_only = true;
        } else if (arg == "--poll-status") {
            poll_status = true;
        } else if (arg == "--bandwidth") {
            bandwidth = true;
        } else if (arg == "--bulk-packets" && i + 1 < argc) {
            bulk_packets = static_cast<size_t>(std::stoull(argv[++i]));
            if (bulk_packets == 0)
                bulk_packets = 1;
        } else if (arg == "--fast-rx") {
            bulk_packets = 16;
        } else if (arg == "--prime-reads" && i + 1 < argc) {
            prime_reads = static_cast<size_t>(std::stoull(argv[++i]));
        } else if (arg == "--save-cs16" && i + 1 < argc) {
            save_cs16_path = argv[++i];
        } else if (arg == "--keep-running") {
            keep_running = true;
        } else if (arg == "--no-start-counters") {
            start_counters = false;
        } else if (arg == "--start-counters") {
            start_counters = true;
        } else if (arg == "--help") {
            std::cout << "Usage: fnic_xdma_smoke [--base /dev/xdma0] [--reads N] "
                         "[--packet-bytes N] [--read-timeout SEC] "
                         "[--start-only] [--status-only] [--poll-status] "
                         "[--keep-running] [--bandwidth] [--bulk-packets N] "
                         "[--fast-rx] [--prime-reads N] "
                         "[--save-cs16 FILE] "
                         "[--no-start-counters]\n";
            return 0;
        }
    }

    const size_t packet_stride = align_up(packet_bytes, FNIC_XDMA_ALIGNMENT);
    size_t effective_bulk_packets = bulk_packets;
    if (effective_bulk_packets > 1) {
        effective_bulk_packets = std::min(effective_bulk_packets,
                                          FNIC_XDMA_CHAR_XFER_BYTES_MAX / packet_stride);
        if (effective_bulk_packets == 0)
            effective_bulk_packets = 1;
    }
    const bool use_bulk_rx = effective_bulk_packets > 1;

    std::shared_ptr<M300XdmaImpl> dev;
    std::shared_ptr<m300_xdma_ctrl> ctrl;
    if (use_bulk_rx) {
        ctrl = make_fnic_ctrl_only(default_base(base));
    } else {
        dev = std::make_shared<M300XdmaImpl>(default_base(base));
        if (!dev->isInitialSuccess()) {
            std::cerr << "FNIC XDMA init failed: " << dev->last_error() << "\n";
            return 1;
        }
        ctrl = dev->get_ctrl();
    }

    const auto version_resp = ctrl->get_version();
    const uint64_t version_reg = fnic_read_reg64(ctrl, FNIC_TARGET_GLOBAL, FNIC_REG_VERSION);
    const uint64_t build_reg = fnic_read_reg64(ctrl, FNIC_TARGET_GLOBAL, FNIC_REG_BUILD_ID);
    std::cout << "get_version value0=0x" << std::hex << version_resp.pkt.value0
              << " value1=0x" << version_resp.pkt.value1
              << " reg_version=0x" << version_reg
              << " build=0x" << build_reg << std::dec << "\n";

    if (status_only || poll_status) {
        do {
            const auto counters = read_rx_bridge_counters(ctrl);
            print_rx_bridge_counters("rx_bridge_status", counters);
            if (poll_status)
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
        } while (poll_status && !g_stop_requested);
        return 0;
    }

    FnicRxShutdownGuard shutdown_guard(ctrl);

    fnic_set_stream_enable(ctrl, false);
    if (!wait_for_rx_bridge_empty(ctrl, "rx_bridge_stop_not_empty",
                                  std::chrono::milliseconds(3000))) {
        throw std::runtime_error("FNIC RX bridge did not empty before restart");
    }
    if (dev)
        dev->configure_rx_packet_bytes(packet_bytes);
    (void)fnic_write_reg64(ctrl, FNIC_TARGET_RX, FNIC_REG_RX_PACKET_BYTES, packet_bytes);
    const uint64_t rx_packet_bytes_reg =
        fnic_read_reg64(ctrl, FNIC_TARGET_RX, FNIC_REG_RX_PACKET_BYTES);
    const size_t bulk_bytes = effective_bulk_packets * packet_stride;
    std::cout << "rx_config packet_bytes=" << packet_bytes
              << " reg_rx_packet_bytes=" << rx_packet_bytes_reg
              << " read_timeout=" << read_timeout_sec << " sec"
              << " rx_mode=" << (effective_bulk_packets > 1 ? "bulk" : "single")
              << " bulk_packets=" << effective_bulk_packets
              << " bulk_bytes=" << bulk_bytes
              << " prime_reads=" << prime_reads << "\n";
    auto rx_xport = use_bulk_rx ? nullptr : dev->get_rx_xport();
    FdGuard bulk_rx_fd;
    std::string bulk_rx_path;
    if (use_bulk_rx) {
        bulk_rx_path = fnic_resolve_rx_c2h_path(default_base(base));
        const int raw_fd = ::open(bulk_rx_path.c_str(), O_RDONLY);
        if (raw_fd < 0) {
            throw std::runtime_error("failed to open bulk RX device " + bulk_rx_path + ": " +
                                     std::strerror(errno));
        }
        bulk_rx_fd.reset(raw_fd);
    }
    FdGuard save_cs16_fd;
    uint64_t cs16_payload_bytes = 0;
    if (!save_cs16_path.empty()) {
        const int raw_fd = ::open(save_cs16_path.c_str(),
                                  O_CREAT | O_WRONLY | O_TRUNC, 0644);
        if (raw_fd < 0) {
            throw std::runtime_error("failed to open CS16 capture " + save_cs16_path +
                                     ": " + std::strerror(errno));
        }
        save_cs16_fd.reset(raw_fd);
        std::cout << "save_cs16 path=" << save_cs16_path
                  << " payload_bytes_per_packet="
                  << (packet_bytes >= FNIC_RX_HEADER_BYTES ?
                      packet_bytes - FNIC_RX_HEADER_BYTES : 0u)
                  << "\n";
    }
    fnic_rx_bridge_counters counters_start;
    if (start_counters) {
        counters_start = read_rx_bridge_counters(ctrl);
        print_rx_bridge_counters("rx_bridge_start", counters_start);
    }
    fnic_set_stream_enable(ctrl, true);

    if (start_only) {
        std::cout << "FNIC RX started packet_bytes=" << packet_bytes << "\n";
        shutdown_guard.release();
        return 0;
    }

    uint16_t expected_seq = 0;
    bool have_seq = false;
    uint64_t bytes = 0;
    uint64_t seq_jumps = 0;
    uint64_t lost_packets = 0;
    size_t packets_received = 0;
    size_t packet_attempts = 0;
    uint64_t bulk_read_calls = 0;
    uint64_t bulk_short_reads = 0;
    uint64_t bulk_partial_reads = 0;
    uint64_t timed_bytes_start = 0;
    size_t timed_packets_start = 0;
    bool timing_started = (prime_reads == 0);
    auto start = std::chrono::steady_clock::now();
    auto maybe_start_timing = [&]() {
        if (!timing_started && packets_received >= prime_reads) {
            timed_bytes_start = bytes;
            timed_packets_start = packets_received;
            start = std::chrono::steady_clock::now();
            timing_started = true;
        }
    };

    if (!use_bulk_rx) {
        for (; packet_attempts < rx_reads && !g_stop_requested; ++packet_attempts) {
            auto buff = rx_xport->get_recv_buff(read_timeout_sec);
            if (!buff) {
                if (g_stop_requested)
                    break;
                const auto counters_timeout = read_rx_bridge_counters(ctrl);
                print_rx_bridge_counters("rx_bridge_timeout", counters_timeout);
                shutdown_guard.shutdown("rx_bridge_timeout_shutdown_not_empty");

                std::ostringstream oss;
                oss << "timeout waiting for FNIC RX packet at read " << packet_attempts
                    << "; HOST --packet-bytes=" << packet_bytes
                    << " must match the incoming Aurora header length/T510 PACKET_BYTES";
                throw std::runtime_error(oss.str());
            }

            const auto* p = static_cast<const uint8_t*>(buff->cast<const void*>());
            try {
                (void)process_fnic_rx_packet(p, packet_bytes, bandwidth,
                                             save_cs16_fd.get(), packet_attempts,
                                             expected_seq, have_seq, bytes, seq_jumps,
                                             lost_packets, packets_received);
                if (save_cs16_fd.get() >= 0)
                    cs16_payload_bytes += packet_bytes - FNIC_RX_HEADER_BYTES;
                maybe_start_timing();
            } catch (const std::exception&) {
                const auto counters_mismatch = read_rx_bridge_counters(ctrl);
                print_rx_bridge_counters("rx_bridge_length_mismatch", counters_mismatch);
                shutdown_guard.shutdown("rx_bridge_mismatch_shutdown_not_empty");
                throw;
            }
        }
    } else {
        AlignedBuffer bulk_buffer(bulk_bytes);

        while (packet_attempts < rx_reads && !g_stop_requested) {
            if (!wait_fd_readable(bulk_rx_fd.get(), read_timeout_sec)) {
                if (g_stop_requested)
                    break;
                const auto counters_timeout = read_rx_bridge_counters(ctrl);
                print_rx_bridge_counters("rx_bridge_timeout", counters_timeout);
                shutdown_guard.shutdown("rx_bridge_timeout_shutdown_not_empty");

                std::ostringstream oss;
                oss << "timeout waiting for FNIC bulk RX packet at read " << packet_attempts
                    << "; HOST --packet-bytes=" << packet_bytes
                    << " must match the incoming Aurora header length/T510 PACKET_BYTES";
                throw std::runtime_error(oss.str());
            }

            const size_t want_packets = std::min(effective_bulk_packets,
                                                 rx_reads - packet_attempts);
            const size_t want_bytes = want_packets * packet_stride;
            const ssize_t rc = read_retry(bulk_rx_fd.get(), bulk_buffer.data(), want_bytes);
            if (rc < 0) {
                throw std::runtime_error("bulk RX read failed on " + bulk_rx_path + ": " +
                                         std::strerror(errno));
            }
            if (rc == 0) {
                const auto counters_timeout = read_rx_bridge_counters(ctrl);
                print_rx_bridge_counters("rx_bridge_read_zero", counters_timeout);
                shutdown_guard.shutdown("rx_bridge_read_zero_shutdown_not_empty");
                throw std::runtime_error("bulk RX read returned 0 bytes");
            }

            bulk_read_calls++;
            const size_t got_bytes = static_cast<size_t>(rc);
            if (got_bytes < want_bytes)
                bulk_short_reads++;
            if ((got_bytes % packet_stride) != 0u) {
                bulk_partial_reads++;
                const auto counters_partial = read_rx_bridge_counters(ctrl);
                print_rx_bridge_counters("rx_bridge_partial_bulk_read", counters_partial);
                shutdown_guard.shutdown("rx_bridge_partial_bulk_shutdown_not_empty");
                throw std::runtime_error("bulk RX read returned non-packet-aligned byte count: " +
                                         std::to_string(got_bytes));
            }

            const size_t got_packets = got_bytes / packet_stride;
            const auto* base_ptr = static_cast<const uint8_t*>(bulk_buffer.data());
            for (size_t j = 0; j < got_packets && packet_attempts < rx_reads; ++j) {
                try {
                    (void)process_fnic_rx_packet(base_ptr + j * packet_stride,
                                                 packet_bytes, bandwidth,
                                                 save_cs16_fd.get(), packet_attempts,
                                                 expected_seq, have_seq, bytes, seq_jumps,
                                                 lost_packets, packets_received);
                    if (save_cs16_fd.get() >= 0)
                        cs16_payload_bytes += packet_bytes - FNIC_RX_HEADER_BYTES;
                    maybe_start_timing();
                } catch (const std::exception&) {
                    const auto counters_mismatch = read_rx_bridge_counters(ctrl);
                    print_rx_bridge_counters("rx_bridge_length_mismatch", counters_mismatch);
                    shutdown_guard.shutdown("rx_bridge_mismatch_shutdown_not_empty");
                    throw;
                }
                packet_attempts++;
            }
        }
    }

    const auto end = std::chrono::steady_clock::now();
    if (bandwidth) {
        if (!timing_started) {
            start = end;
            timed_bytes_start = bytes;
            timed_packets_start = packets_received;
        }
        const double sec = std::chrono::duration<double>(end - start).count();
        const uint64_t timed_bytes = bytes - timed_bytes_start;
        const size_t timed_packets = packets_received - timed_packets_start;
        const double mib_s = sec > 0.0 ?
            static_cast<double>(timed_bytes) / (1024.0 * 1024.0) / sec : 0.0;
        const double gbit_s = sec > 0.0 ?
            static_cast<double>(timed_bytes) * 8.0 / 1000000000.0 / sec : 0.0;
        const auto counters_end = read_rx_bridge_counters(ctrl);

        std::cout << "done: packets=" << packets_received
                  << " bytes=" << bytes
                  << " seq_jumps=" << seq_jumps
                  << " lost_packets=" << lost_packets << "\n";
        if (prime_reads != 0) {
            std::cout << "prime_rx: packets=" << timed_packets_start
                      << " bytes=" << timed_bytes_start
                      << " timed_packets=" << timed_packets
                      << " timed_bytes=" << timed_bytes << "\n";
        }
        if (use_bulk_rx) {
            std::cout << "bulk_rx: reads=" << bulk_read_calls
                      << " requested_packets=" << effective_bulk_packets
                      << " short_reads=" << bulk_short_reads
                      << " partial_reads=" << bulk_partial_reads << "\n";
        }
        std::cout << "bandwidth: elapsed=" << sec
                  << " sec payload=" << mib_s << " MiB/s "
                  << gbit_s << " Gbit/s\n";
        print_rx_bridge_counters("rx_bridge_end", counters_end);
        if (start_counters) {
            std::cout << "rx_bridge_delta"
                      << ": aurora_frames=" << (counters_end.aurora_frames - counters_start.aurora_frames)
                      << " aurora_drops=" << (counters_end.aurora_drops - counters_start.aurora_drops)
                      << " aurora_overflows=" << (counters_end.aurora_overflows - counters_start.aurora_overflows)
                      << " aurora_seq_jumps=" << (counters_end.aurora_seq_jumps - counters_start.aurora_seq_jumps)
                      << " xdma_frames=" << (counters_end.xdma_frames - counters_start.xdma_frames)
                      << " xdma_backpressure=" << (counters_end.xdma_backpressure - counters_start.xdma_backpressure)
                      << "\n";
        }
    }
    if (save_cs16_fd.get() >= 0) {
        std::cout << "save_cs16_done path=" << save_cs16_path
                  << " bytes=" << cs16_payload_bytes
                  << " complex_samples=" << (cs16_payload_bytes / 4u)
                  << "\n";
    }

    if (keep_running)
        shutdown_guard.release();
    else
        shutdown_guard.shutdown("rx_bridge_end_shutdown_not_empty");
    return 0;
}

int main(int argc, char** argv)
{
    std::signal(SIGINT, fnic_handle_stop_signal);
    std::signal(SIGTERM, fnic_handle_stop_signal);

    try {
        return fnic_xdma_smoke_main(argc, argv);
    } catch (const std::exception& ex) {
        std::cerr << "fnic_xdma_smoke_error: " << ex.what() << "\n";
        return 1;
    } catch (...) {
        std::cerr << "fnic_xdma_smoke_error: unknown exception\n";
        return 1;
    }
}
