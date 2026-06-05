#include "../driver/M300/m300_xdma_impl.hpp"
#include "../driver/M300/m300_xdma_protocol.hpp"

#include <cerrno>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <fcntl.h>
#include <iomanip>
#include <iostream>
#include <memory>
#include <poll.h>
#include <stdexcept>
#include <string>
#include <unistd.h>
#include <vector>

using namespace sdr::driver;

namespace {

constexpr uint32_t FNIC_REG_RX_PACKET_BYTES = 0x00010018u;
constexpr uint32_t FNIC_REG_STREAM_ENABLE = 0x00010028u;
constexpr uint8_t FNIC_TARGET_GLOBAL = 0x00u;
constexpr uint8_t FNIC_TARGET_RX = 0x01u;

size_t align_up(size_t value, size_t align)
{
    return ((value + align - 1) / align) * align;
}

std::string default_base(const std::string& base)
{
    return base.empty() ? std::string("/dev/xdma0") : base;
}

std::string rx_path_from_base(const std::string& base)
{
    return default_base(base) + "_c2h_1";
}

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

void dump_hex(const uint8_t* p, size_t n)
{
    const size_t per_line = 16;
    for (size_t i = 0; i < n; i += per_line) {
        std::cout << std::hex << std::setw(4) << std::setfill('0') << i << ": ";
        const size_t line_n = std::min(per_line, n - i);
        for (size_t j = 0; j < line_n; ++j)
            std::cout << std::setw(2) << unsigned(p[i + j]) << ' ';
        std::cout << std::dec << std::setfill(' ') << "\n";
    }
}

} // namespace

int main(int argc, char** argv)
{
    std::string base = "/dev/xdma0";
    uint32_t packet_bytes = 1040u;
    size_t read_bytes = 0;
    double timeout_sec = 2.0;
    bool keep_running = false;
    bool no_start = false;
    bool direct_read = false;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--base" && i + 1 < argc) {
            base = argv[++i];
        } else if (arg == "--packet-bytes" && i + 1 < argc) {
            packet_bytes = static_cast<uint32_t>(std::stoul(argv[++i]));
        } else if (arg == "--read-bytes" && i + 1 < argc) {
            read_bytes = static_cast<size_t>(std::stoull(argv[++i]));
        } else if (arg == "--timeout" && i + 1 < argc) {
            timeout_sec = std::stod(argv[++i]);
        } else if (arg == "--keep-running") {
            keep_running = true;
        } else if (arg == "--no-start") {
            no_start = true;
        } else if (arg == "--direct-read") {
            direct_read = true;
        } else if (arg == "--help") {
            std::cout << "Usage: fnic_c2h_raw_dump [--base /dev/xdma0] "
                         "[--packet-bytes 1040] [--read-bytes N] "
                         "[--timeout SEC] [--keep-running] [--no-start] "
                         "[--direct-read]\n";
            return 0;
        }
    }

    if (read_bytes == 0)
        read_bytes = align_up(packet_bytes, 4096u);

    const std::string rx_path = rx_path_from_base(base);
    const int rx_fd = ::open(rx_path.c_str(), O_RDONLY);
    if (rx_fd < 0) {
        std::cerr << "failed to open " << rx_path << ": " << std::strerror(errno) << "\n";
        return 1;
    }

    auto dev = std::make_shared<M300XdmaImpl>(default_base(base));
    if (!dev->isInitialSuccess()) {
        std::cerr << "FNIC XDMA init failed: " << dev->last_error() << "\n";
        ::close(rx_fd);
        return 1;
    }

    auto ctrl = dev->get_ctrl();
    if (!no_start) {
        (void)fnic_write_reg64(ctrl, FNIC_TARGET_GLOBAL, FNIC_REG_STREAM_ENABLE, 0);
        (void)fnic_write_reg64(ctrl, FNIC_TARGET_RX, FNIC_REG_RX_PACKET_BYTES, packet_bytes);
        (void)fnic_write_reg64(ctrl, FNIC_TARGET_GLOBAL, FNIC_REG_STREAM_ENABLE, 1);
    }

    std::vector<uint8_t> buf(read_bytes);
    std::cout << (direct_read ? "direct-read " : "poll ")
              << rx_path << " read_bytes=" << read_bytes
              << " packet_bytes=" << packet_bytes
              << " timeout=" << timeout_sec << " sec\n";

    if (!direct_read && !wait_fd_readable(rx_fd, timeout_sec)) {
        std::cerr << "timeout: " << rx_path << " is not readable\n";
        if (!keep_running && !no_start)
            (void)fnic_write_reg64(ctrl, FNIC_TARGET_GLOBAL, FNIC_REG_STREAM_ENABLE, 0);
        ::close(rx_fd);
        return 2;
    }

    const ssize_t rc = read_retry(rx_fd, buf.data(), buf.size());
    if (rc < 0) {
        std::cerr << "read failed: " << std::strerror(errno) << "\n";
        if (!keep_running && !no_start)
            (void)fnic_write_reg64(ctrl, FNIC_TARGET_GLOBAL, FNIC_REG_STREAM_ENABLE, 0);
        ::close(rx_fd);
        return 1;
    }

    std::cout << "read returned " << rc << " bytes\n";
    if (rc >= 16) {
        const auto hdr = parse_header(buf.data());
        const uint64_t timestamp = load_le64(buf.data() + 8);
        std::cout << "header magic=0x" << std::hex << hdr.magic_type
                  << " seq=0x" << hdr.seq
                  << " sid=0x" << unsigned(hdr.sid)
                  << " length=0x" << hdr.length
                  << " timestamp=0x" << timestamp << std::dec
                  << " (" << hdr.length << " bytes)\n";
    }

    dump_hex(buf.data(), std::min<size_t>(64, static_cast<size_t>(rc)));

    if (!keep_running && !no_start)
        (void)fnic_write_reg64(ctrl, FNIC_TARGET_GLOBAL, FNIC_REG_STREAM_ENABLE, 0);
    ::close(rx_fd);
    return 0;
}
