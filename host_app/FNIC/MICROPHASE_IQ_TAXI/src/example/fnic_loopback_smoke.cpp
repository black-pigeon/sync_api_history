#include "../driver/M300/m300_xdma_protocol.hpp"
#include "../driver/M300/m300_xdma_ctrl.hpp"
#include "include/sdr/core/xdma_zero_copy.hpp"

#include <atomic>
#include <algorithm>
#include <chrono>
#include <cerrno>
#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <iostream>
#include <memory>
#include <sstream>
#include <poll.h>
#include <stdexcept>
#include <string>
#include <thread>
#include <unistd.h>

using namespace sdr::driver;

namespace {

volatile std::sig_atomic_t g_stop_requested = 0;

void handle_stop_signal(int)
{
    g_stop_requested = 1;
}

constexpr size_t FNIC_XDMA_ALIGNMENT = 4096u;
constexpr size_t FNIC_XDMA_CHAR_XFER_BYTES_MAX = 255u * 4096u;
constexpr uint32_t DEFAULT_PACKET_BYTES = 65536u;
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

void usage(const char* prog)
{
    std::cout << "Usage: " << prog
              << " [--base /dev/xdma0]"
              << " [--packets 1024]"
              << " [--packet-bytes 65536]"
              << " [--tx-bulk-packets 1]"
              << " [--rx-bulk-packets 15]"
              << " [--read-timeout 3]"
	              << " [--sid 0]"
	              << " [--start-seq 0]"
	              << " [--tx-gap-us 0]"
	              << " [--duplex]"
	              << " [--bandwidth]"
	              << " [--payload-check]"
	              << " [--no-payload-check]\n";
}

size_t align_up(size_t value, size_t align)
{
    return ((value + align - 1) / align) * align;
}

std::string resolve_path(const std::string& base, const char* suffix)
{
    return base.empty() ? std::string("/dev/xdma0") + suffix : base + suffix;
}

std::string resolve_ctrl_h2c_path(const std::string& base)
{
    return resolve_path(base, "_h2c_0");
}

std::string resolve_resp_c2h_path(const std::string& base)
{
    return resolve_path(base, "_c2h_0");
}

std::string resolve_tx_h2c_path(const std::string& base)
{
    return resolve_path(base, "_h2c_1");
}

std::string resolve_rx_c2h_path(const std::string& base)
{
    return resolve_path(base, "_c2h_1");
}

sdr::core::zero_copy_xport_params make_ctrl_xport_params()
{
    sdr::core::zero_copy_xport_params params;
    params.num_recv_frames = 16u;
    params.num_send_frames = 16u;
    params.recv_frame_size = 32u;
    params.send_frame_size = 32u;
    params.recv_buff_size = 16u * 32u;
    params.send_buff_size = 16u * 32u;
    return params;
}

std::shared_ptr<m300_xdma_ctrl> make_ctrl(const std::string& base)
{
    const auto ctrl_params = make_ctrl_xport_params();
    const auto ctrl_xport = sdr::core::xdma_zero_copy::make(
        sdr::core::xdma_zero_copy_params{
            resolve_ctrl_h2c_path(base),
            std::string(),
            resolve_ctrl_h2c_path(base),
            32u,
            0u,
            false,
            false},
        ctrl_params);
    const auto resp_xport = sdr::core::xdma_zero_copy::make(
        sdr::core::xdma_zero_copy_params{
            resolve_resp_c2h_path(base),
            resolve_resp_c2h_path(base),
            std::string(),
            32u,
            0u,
            false,
            false},
        ctrl_params);
    return std::make_shared<m300_xdma_ctrl>(ctrl_xport, resp_xport);
}

void write_reg64(const std::shared_ptr<m300_xdma_ctrl>& ctrl,
                 uint8_t target,
                 uint32_t addr,
                 uint64_t value)
{
    (void)ctrl->send_command(M300_CMD_WRITE_REG, 0x02, target, addr,
                             static_cast<uint32_t>(value),
                             static_cast<uint32_t>(value >> 32),
	                             0, 0, 1.0);
}

uint64_t read_reg64(const std::shared_ptr<m300_xdma_ctrl>& ctrl,
                    uint8_t target,
                    uint32_t addr)
{
    const auto resp = ctrl->send_command(M300_CMD_READ_REG, 0x01, target, addr,
                                         0, 0, 0, 0, 1.0);
    return (static_cast<uint64_t>(resp.pkt.value1) << 32) | resp.pkt.value0;
}

struct RxBridgeCounters {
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

RxBridgeCounters read_rx_bridge_counters(
    const std::shared_ptr<m300_xdma_ctrl>& ctrl)
{
    RxBridgeCounters c;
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

void print_rx_bridge_counters(const char* label, const RxBridgeCounters& c)
{
    const uint32_t levels = static_cast<uint32_t>(c.fifo_levels);
    const uint16_t fifo_wr = static_cast<uint16_t>(levels >> 16);
    const uint16_t fifo_rd = static_cast<uint16_t>(levels & 0xffffu);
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

RxBridgeCounters diff_rx_bridge_counters(const RxBridgeCounters& end,
                                         const RxBridgeCounters& start)
{
    RxBridgeCounters d;
    d.aurora_status = end.aurora_status;
    d.xdma_status = end.xdma_status;
    d.fifo_levels = end.fifo_levels;
    d.aurora_frames = end.aurora_frames - start.aurora_frames;
    d.aurora_drops = end.aurora_drops - start.aurora_drops;
    d.aurora_overflows = end.aurora_overflows - start.aurora_overflows;
    d.aurora_seq_jumps = end.aurora_seq_jumps - start.aurora_seq_jumps;
    d.xdma_frames = end.xdma_frames - start.xdma_frames;
    d.xdma_backpressure = end.xdma_backpressure - start.xdma_backpressure;
    return d;
}

class FdGuard {
public:
    explicit FdGuard(int fd = -1) : fd_(fd) {}
    ~FdGuard()
    {
        if (fd_ >= 0)
            ::close(fd_);
    }
    int get() const { return fd_; }
    void reset(int fd)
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
        if (::posix_memalign(&ptr_, FNIC_XDMA_ALIGNMENT, bytes) != 0 || !ptr_)
            throw std::runtime_error("posix_memalign failed");
        bytes_ = bytes;
        std::memset(ptr_, 0, bytes_);
    }
    ~AlignedBuffer()
    {
        std::free(ptr_);
    }
    void* data() { return ptr_; }
    const void* data() const { return ptr_; }
private:
    void* ptr_ = nullptr;
    size_t bytes_ = 0;
};

void store_le32(uint8_t* p, uint32_t v)
{
    p[0] = static_cast<uint8_t>(v);
    p[1] = static_cast<uint8_t>(v >> 8);
    p[2] = static_cast<uint8_t>(v >> 16);
    p[3] = static_cast<uint8_t>(v >> 24);
}

uint32_t load_le32(const uint8_t* p)
{
    return static_cast<uint32_t>(p[0]) |
           (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}

void fill_payload_pattern(uint8_t* p, uint32_t packet_bytes)
{
    std::memset(p, 0, packet_bytes);
    uint32_t word = 0;
    for (uint32_t off = M300_HDR_BYTES; off + 4 <= packet_bytes; off += 4)
        store_le32(p + off, word++);
}

void write_tx_header(uint8_t* p,
                     uint32_t packet_bytes,
                     uint16_t seq,
                     uint8_t sid,
                     uint64_t timestamp)
{
    m300_header hdr;
    hdr.magic_type = M300_MAGIC_TX;
    hdr.seq = seq;
    hdr.sid = sid;
    hdr.length = packet_bytes;
    write_header(p, hdr);
    store_le64(p + 8, timestamp);
}

bool is_restart_errno(int err)
{
    return err == EINTR ||
           err == 512 ||
           err == 513 ||
           err == 514 ||
           err == 516;
}

bool is_again_errno(int err)
{
    return err == EAGAIN ||
           err == EWOULDBLOCK;
}

std::string errno_message(const char* prefix, int err)
{
    std::ostringstream oss;
    oss << prefix << ": errno=" << err << " (" << std::strerror(err) << ")";
    return oss.str();
}

bool wait_fd_writable(int fd, double timeout_sec)
{
    struct pollfd pfd {};
    pfd.fd = fd;
    pfd.events = POLLOUT;
    const int timeout_ms = static_cast<int>(timeout_sec * 1000.0);
    const int rc = ::poll(&pfd, 1, timeout_ms);
    return rc > 0 && (pfd.revents & POLLOUT);
}

void write_all(int fd, const void* data, size_t bytes, double timeout_sec)
{
    const uint8_t* p = static_cast<const uint8_t*>(data);
    size_t done = 0;
    while (done < bytes && !g_stop_requested) {
        const ssize_t rc = ::write(fd, p + done, bytes - done);
        if (rc < 0) {
            const int saved_errno = errno;
            if (is_restart_errno(saved_errno))
                continue;
            if (is_again_errno(saved_errno)) {
                if (!wait_fd_writable(fd, timeout_sec))
                    throw std::runtime_error("timeout waiting for H2C write");
                continue;
            }
            throw std::runtime_error(errno_message("write failed", saved_errno));
        }
        if (rc == 0) {
            if (!wait_fd_writable(fd, timeout_sec))
                throw std::runtime_error("timeout after H2C write returned 0");
            continue;
        }
        done += static_cast<size_t>(rc);
    }
    if (done < bytes)
        throw std::runtime_error("write interrupted by stop request");
}

ssize_t read_retry(int fd, void* data, size_t bytes)
{
    for (unsigned attempt = 0; attempt < 16 && !g_stop_requested; ++attempt) {
        const ssize_t rc = ::read(fd, data, bytes);
        if (rc >= 0)
            return rc;
        if (!is_restart_errno(errno))
            return rc;
        std::this_thread::yield();
    }
    return -1;
}

bool wait_fd_readable(int fd, double timeout_sec)
{
    struct pollfd pfd {};
    pfd.fd = fd;
    pfd.events = POLLIN;
    const int timeout_ms = static_cast<int>(timeout_sec * 1000.0);
    const int rc = ::poll(&pfd, 1, timeout_ms);
    return rc > 0;
}

struct RxStats {
    uint64_t packets = 0;
    uint64_t bytes = 0;
    uint64_t seq_jumps = 0;
    uint64_t lost_packets = 0;
    uint64_t payload_errors = 0;
    uint64_t bad_packets = 0;
    uint64_t reads = 0;
    uint64_t short_reads = 0;
    uint64_t partial_reads = 0;
    double elapsed_sec = 0.0;
};

bool check_payload_pattern(const uint8_t* p, uint32_t packet_bytes)
{
    uint32_t expected = 0;
    for (uint32_t off = M300_HDR_BYTES; off + 4 <= packet_bytes; off += 4) {
        if (load_le32(p + off) != expected)
            return false;
        ++expected;
    }
    return true;
}

void rx_thread_fn(int fd,
                  uint32_t packet_bytes,
                  uint32_t packets,
                  size_t packet_stride,
                  size_t rx_bulk_packets,
                  uint16_t start_seq,
                  bool independent_rx_seq,
                  bool stop_on_tx_done,
                  bool check_payload,
                  double read_timeout_sec,
                  std::atomic<bool>& rx_started,
                  std::atomic<bool>& tx_done,
                  RxStats& stats,
                  std::string& error)
{
    const auto t0 = std::chrono::steady_clock::now();
    try {
        const size_t bulk_bytes = packet_stride * rx_bulk_packets;
        AlignedBuffer rx_buffer(bulk_bytes);
        uint16_t expected_seq = start_seq;
        bool have_expected_seq = !independent_rx_seq;
        rx_started.store(true);

        while (stats.packets < packets && !g_stop_requested) {
            if (!wait_fd_readable(fd, read_timeout_sec)) {
                if (stop_on_tx_done && tx_done.load())
                    break;
                throw std::runtime_error("timeout waiting for RX data");
            }

            const size_t want_packets =
                std::min<size_t>(rx_bulk_packets, packets - stats.packets);
            const size_t want_bytes = want_packets * packet_stride;
            const ssize_t rc = read_retry(fd, rx_buffer.data(), want_bytes);
            if (rc < 0) {
                const int saved_errno = errno;
                if (is_again_errno(saved_errno))
                    continue;
                std::ostringstream oss;
                oss << errno_message("RX read failed", saved_errno)
                    << " want_bytes=" << want_bytes
                    << " packets_done=" << stats.packets;
                throw std::runtime_error(oss.str());
            }
            if (rc == 0)
                throw std::runtime_error("RX read returned 0");

            ++stats.reads;
            const size_t got_bytes = static_cast<size_t>(rc);
            if (got_bytes < want_bytes)
                ++stats.short_reads;
            if ((got_bytes % packet_stride) != 0u)
                throw std::runtime_error("RX read returned non-packet-aligned byte count");

            const size_t got_packets = got_bytes / packet_stride;
            const auto* base = static_cast<const uint8_t*>(rx_buffer.data());
            for (size_t i = 0; i < got_packets && stats.packets < packets; ++i) {
                const uint8_t* p = base + i * packet_stride;
                const m300_header hdr = parse_header(p);
                if (hdr.magic_type != M300_MAGIC_RX ||
                    hdr.length != packet_bytes) {
                    ++stats.bad_packets;
                    continue;
                }

                if (!have_expected_seq) {
                    have_expected_seq = true;
                } else {
                    const uint16_t lost = static_cast<uint16_t>(hdr.seq - expected_seq);
                    if (lost != 0) {
                        ++stats.seq_jumps;
                        stats.lost_packets += lost;
                    }
                }
                expected_seq = static_cast<uint16_t>(hdr.seq + 1u);

                if (check_payload && !check_payload_pattern(p, packet_bytes))
                    ++stats.payload_errors;

                ++stats.packets;
                stats.bytes += hdr.length;
            }
            if (stats.reads == 1 ||
                (stats.reads % 1024u) == 0 ||
                stats.packets >= packets) {
                std::cerr << "rx_progress: packets=" << stats.packets
                          << " reads=" << stats.reads
                          << " bytes=" << stats.bytes
                          << "\n";
            }
        }
        const auto t1 = std::chrono::steady_clock::now();
        stats.elapsed_sec =
            std::chrono::duration_cast<std::chrono::duration<double>>(t1 - t0).count();
    } catch (const std::exception& ex) {
        const auto t1 = std::chrono::steady_clock::now();
        stats.elapsed_sec =
            std::chrono::duration_cast<std::chrono::duration<double>>(t1 - t0).count();
        error = ex.what();
        rx_started.store(true);
    }
}

struct TxStats {
    uint64_t packets = 0;
    uint64_t bytes = 0;
    uint64_t writes = 0;
    double elapsed_sec = 0.0;
};

void tx_thread_fn(int fd,
                  uint32_t packet_bytes,
                  uint32_t packets,
	                  uint32_t tx_bulk_packets,
	                  uint8_t sid,
	                  uint16_t start_seq,
	                  double write_timeout_sec,
	                  uint32_t tx_gap_us,
	                  TxStats& stats,
	                  std::string& error)
{
    const auto t0 = std::chrono::steady_clock::now();
    try {
        const size_t tx_buffer_bytes = static_cast<size_t>(packet_bytes) * tx_bulk_packets;
        AlignedBuffer tx_buffer(tx_buffer_bytes);
        auto* base_ptr = static_cast<uint8_t*>(tx_buffer.data());
        for (uint32_t i = 0; i < tx_bulk_packets; ++i)
            fill_payload_pattern(base_ptr + static_cast<size_t>(i) * packet_bytes,
                                 packet_bytes);

        for (uint32_t base = 0; base < packets && !g_stop_requested; base += tx_bulk_packets) {
            const uint32_t count = std::min<uint32_t>(tx_bulk_packets, packets - base);
            for (uint32_t i = 0; i < count; ++i) {
                const uint32_t packet_index = base + i;
                write_tx_header(base_ptr + static_cast<size_t>(i) * packet_bytes,
                                packet_bytes,
                                static_cast<uint16_t>(start_seq + packet_index),
                                sid,
                                packet_index);
            }

            write_all(fd, tx_buffer.data(),
                      static_cast<size_t>(packet_bytes) * count,
                      write_timeout_sec);
            stats.packets += count;
            stats.bytes += static_cast<uint64_t>(packet_bytes) * count;
            ++stats.writes;
	            if (stats.writes == 1 ||
	                (stats.writes % 1024u) == 0 ||
	                stats.packets >= packets) {
	                std::cerr << "tx_progress: packets=" << stats.packets
	                          << " writes=" << stats.writes
	                          << " bytes=" << stats.bytes
	                          << "\n";
	            }
		            if (tx_gap_us != 0)
		                std::this_thread::sleep_for(std::chrono::microseconds(tx_gap_us));
		        }
        const auto t1 = std::chrono::steady_clock::now();
        stats.elapsed_sec =
            std::chrono::duration_cast<std::chrono::duration<double>>(t1 - t0).count();
    } catch (const std::exception& ex) {
        const auto t1 = std::chrono::steady_clock::now();
        stats.elapsed_sec =
            std::chrono::duration_cast<std::chrono::duration<double>>(t1 - t0).count();
        error = ex.what();
    }
}

} // namespace

int main(int argc, char** argv)
{
    std::signal(SIGINT, handle_stop_signal);
    std::signal(SIGTERM, handle_stop_signal);

    std::string base = "/dev/xdma0";
    uint32_t packets = 1024u;
    uint32_t packet_bytes = DEFAULT_PACKET_BYTES;
    uint32_t tx_bulk_packets = 1u;
    size_t rx_bulk_packets = 15u;
    uint16_t start_seq = 0u;
    uint8_t sid = 0u;
    uint32_t tx_gap_us = 0u;
    double read_timeout_sec = 3.0;
    bool duplex = false;
    bool bandwidth = false;
    bool check_payload = true;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--base" && i + 1 < argc) {
            base = argv[++i];
        } else if (arg == "--packets" && i + 1 < argc) {
            packets = static_cast<uint32_t>(std::stoul(argv[++i]));
        } else if (arg == "--packet-bytes" && i + 1 < argc) {
            packet_bytes = static_cast<uint32_t>(std::stoul(argv[++i]));
        } else if (arg == "--tx-bulk-packets" && i + 1 < argc) {
            tx_bulk_packets = static_cast<uint32_t>(std::stoul(argv[++i]));
        } else if (arg == "--rx-bulk-packets" && i + 1 < argc) {
            rx_bulk_packets = static_cast<size_t>(std::stoull(argv[++i]));
        } else if (arg == "--sid" && i + 1 < argc) {
            sid = static_cast<uint8_t>(std::stoul(argv[++i]) & 0xffu);
        } else if (arg == "--start-seq" && i + 1 < argc) {
            start_seq = static_cast<uint16_t>(std::stoul(argv[++i]) & 0xffffu);
        } else if (arg == "--tx-gap-us" && i + 1 < argc) {
            tx_gap_us = static_cast<uint32_t>(std::stoul(argv[++i]));
        } else if ((arg == "--read-timeout" || arg == "--read-timeout-sec") && i + 1 < argc) {
            read_timeout_sec = std::stod(argv[++i]);
        } else if (arg == "--duplex") {
            duplex = true;
            check_payload = false;
        } else if (arg == "--bandwidth") {
            bandwidth = true;
        } else if (arg == "--payload-check") {
            check_payload = true;
        } else if (arg == "--no-payload-check") {
            check_payload = false;
        } else if (arg == "--help") {
            usage(argv[0]);
            return 0;
        } else {
            usage(argv[0]);
            return 1;
        }
    }

    if (packet_bytes < M300_HDR_BYTES || (packet_bytes & 31u) != 0u) {
        std::cerr << "packet-bytes must be >= " << M300_HDR_BYTES
                  << " and 32-byte aligned\n";
        return 1;
    }
    if (tx_bulk_packets == 0)
        tx_bulk_packets = 1;
    if (rx_bulk_packets == 0)
        rx_bulk_packets = 1;

    const size_t packet_stride = align_up(packet_bytes, FNIC_XDMA_ALIGNMENT);
    rx_bulk_packets = std::min(rx_bulk_packets,
                               FNIC_XDMA_CHAR_XFER_BYTES_MAX / packet_stride);
    if (rx_bulk_packets == 0)
        rx_bulk_packets = 1;

    try {
        const std::string tx_path = resolve_tx_h2c_path(base);
        const std::string rx_path = resolve_rx_c2h_path(base);
        auto ctrl = make_ctrl(base);

        write_reg64(ctrl, FNIC_TARGET_GLOBAL, FNIC_REG_STREAM_ENABLE, 0);
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        write_reg64(ctrl, FNIC_TARGET_RX, FNIC_REG_RX_PACKET_BYTES, packet_bytes);
        write_reg64(ctrl, FNIC_TARGET_GLOBAL, FNIC_REG_STREAM_ENABLE, 1);

        FdGuard rx_fd(::open(rx_path.c_str(), O_RDONLY | O_NONBLOCK));
        if (rx_fd.get() < 0)
            throw std::runtime_error("open " + rx_path + " failed: " +
                                     std::strerror(errno));
        FdGuard tx_fd(::open(tx_path.c_str(), O_WRONLY | O_NONBLOCK));
        if (tx_fd.get() < 0)
            throw std::runtime_error("open " + tx_path + " failed: " +
                                     std::strerror(errno));

        std::cout << "loopback_config"
                  << " tx_dev=" << tx_path
                  << " rx_dev=" << rx_path
                  << " packets=" << packets
                  << " packet_bytes=" << packet_bytes
                  << " packet_stride=" << packet_stride
                  << " tx_bulk_packets=" << tx_bulk_packets
                  << " rx_bulk_packets=" << rx_bulk_packets
                  << " mode=" << (duplex ? "duplex" : "loopback")
                  << " sid=" << unsigned(sid)
                  << " start_seq=" << start_seq
                  << " tx_gap_us=" << tx_gap_us
                  << " payload_check=" << (check_payload ? 1 : 0)
                  << "\n";

        const auto rx_bridge_start = read_rx_bridge_counters(ctrl);
        print_rx_bridge_counters("rx_bridge_start", rx_bridge_start);

        RxStats rx_stats;
        TxStats tx_stats;
        std::string rx_error;
        std::string tx_error;
        std::atomic<bool> rx_started(false);
        std::atomic<bool> tx_done(false);

        const auto t0 = std::chrono::steady_clock::now();
        std::thread rx_thread(rx_thread_fn,
                              rx_fd.get(),
                              packet_bytes,
                              packets,
                              packet_stride,
                              rx_bulk_packets,
                              start_seq,
                              duplex,
                              !duplex,
                              check_payload,
                              read_timeout_sec,
                              std::ref(rx_started),
                              std::ref(tx_done),
                              std::ref(rx_stats),
                              std::ref(rx_error));
        while (!rx_started.load())
            std::this_thread::sleep_for(std::chrono::milliseconds(1));

        std::thread tx_thread(tx_thread_fn,
                              tx_fd.get(),
                              packet_bytes,
                              packets,
                              tx_bulk_packets,
                              sid,
                              start_seq,
                              read_timeout_sec,
                              tx_gap_us,
                              std::ref(tx_stats),
                              std::ref(tx_error));
        tx_thread.join();
        tx_done.store(true);
        rx_thread.join();
        const auto t1 = std::chrono::steady_clock::now();

        const auto rx_bridge_end = read_rx_bridge_counters(ctrl);

        if (!tx_error.empty())
            throw std::runtime_error("TX thread: " + tx_error);
        if (!rx_error.empty())
            throw std::runtime_error("RX thread: " + rx_error);

        const double elapsed =
            std::chrono::duration_cast<std::chrono::duration<double>>(t1 - t0).count();
        std::cout << "tx_done: packets=" << tx_stats.packets
                  << " writes=" << tx_stats.writes
                  << " bytes=" << tx_stats.bytes << "\n";
        std::cout << "rx_done: packets=" << rx_stats.packets
                  << " reads=" << rx_stats.reads
                  << " bytes=" << rx_stats.bytes
                  << " seq_jumps=" << rx_stats.seq_jumps
                  << " lost_packets=" << rx_stats.lost_packets
                  << " payload_errors=" << rx_stats.payload_errors
                  << " bad_packets=" << rx_stats.bad_packets
                  << " short_reads=" << rx_stats.short_reads
                  << " partial_reads=" << rx_stats.partial_reads
                  << "\n";

        if (bandwidth && elapsed > 0.0) {
            const double tx_gbit_s =
                static_cast<double>(tx_stats.bytes) * 8.0 / elapsed / 1.0e9;
            const double rx_gbit_s =
                static_cast<double>(rx_stats.bytes) * 8.0 / elapsed / 1.0e9;
            const double tx_thread_gbit_s =
                tx_stats.elapsed_sec > 0.0 ?
                static_cast<double>(tx_stats.bytes) * 8.0 /
                    tx_stats.elapsed_sec / 1.0e9 : 0.0;
            const double rx_thread_gbit_s =
                rx_stats.elapsed_sec > 0.0 ?
                static_cast<double>(rx_stats.bytes) * 8.0 /
                    rx_stats.elapsed_sec / 1.0e9 : 0.0;
            std::cout << "bandwidth: total_elapsed=" << elapsed
                      << " sec tx=" << tx_gbit_s
                      << " Gbit/s rx=" << rx_gbit_s
                      << " Gbit/s tx_thread_elapsed=" << tx_stats.elapsed_sec
                      << " sec tx_thread=" << tx_thread_gbit_s
                      << " Gbit/s rx_thread_elapsed=" << rx_stats.elapsed_sec
                      << " sec rx_thread=" << rx_thread_gbit_s
	                      << " Gbit/s\n";
        }

        print_rx_bridge_counters("rx_bridge_end", rx_bridge_end);
        print_rx_bridge_counters(
            "rx_bridge_delta",
            diff_rx_bridge_counters(rx_bridge_end, rx_bridge_start));

        write_reg64(ctrl, FNIC_TARGET_GLOBAL, FNIC_REG_STREAM_ENABLE, 0);

        if (rx_stats.packets != packets ||
            rx_stats.seq_jumps != 0 ||
            rx_stats.lost_packets != 0 ||
            rx_stats.payload_errors != 0 ||
            rx_stats.bad_packets != 0) {
            return 2;
        }
    } catch (const std::exception& ex) {
        std::cerr << "fnic_loopback_smoke_error: " << ex.what() << "\n";
        return 1;
    }

    return 0;
}
