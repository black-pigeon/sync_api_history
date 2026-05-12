#include "dfone/internal/stream_client.hpp"

#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <limits>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sstream>
#include <sys/socket.h>
#include <unistd.h>

#include "dfone/internal/log.hpp"

namespace dfone {
namespace {

constexpr std::size_t kHeaderBytes = 16;
constexpr std::size_t kMaxPacketBytes = 64U * 1024U * 1024U;

std::uint32_t read_u32_le(const std::uint8_t *p)
{
    return static_cast<std::uint32_t>(p[0]) |
           (static_cast<std::uint32_t>(p[1]) << 8U) |
           (static_cast<std::uint32_t>(p[2]) << 16U) |
           (static_cast<std::uint32_t>(p[3]) << 24U);
}

bool read_exact(int fd, std::uint8_t *data, std::size_t len)
{
    std::size_t got = 0;
    while (got < len) {
        const ssize_t n = ::recv(fd, data + got, len - got, 0);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            return false;
        }
        if (n == 0) {
            errno = ECONNRESET;
            return false;
        }
        got += static_cast<std::size_t>(n);
    }
    return true;
}

}  // namespace

StreamClient::StreamClient(DeviceEndpoint endpoint)
    : endpoint_(endpoint)
{
}

bool StreamClient::open()
{
    if (open_) {
        return true;
    }

    socket_fd_ = ::socket(AF_INET, SOCK_STREAM, 0);
    if (socket_fd_ < 0) {
        log(LogLevel::Error, std::string("create TCP data socket failed: ") + std::strerror(errno));
        return false;
    }

    timeval timeout{};
    timeout.tv_sec = 10;
    timeout.tv_usec = 0;
    (void)::setsockopt(socket_fd_, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
    (void)::setsockopt(socket_fd_, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));

    const int recv_buf = 8 << 20;
    const int send_buf = 1 << 20;
    const int enable = 1;
    (void)::setsockopt(socket_fd_, SOL_SOCKET, SO_RCVBUF, &recv_buf, sizeof(recv_buf));
    (void)::setsockopt(socket_fd_, SOL_SOCKET, SO_SNDBUF, &send_buf, sizeof(send_buf));
    (void)::setsockopt(socket_fd_, IPPROTO_TCP, TCP_NODELAY, &enable, sizeof(enable));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(endpoint_.data_port);
    if (::inet_pton(AF_INET, endpoint_.device_ip.c_str(), &addr.sin_addr) != 1) {
        log(LogLevel::Error, "device-ip must be an IPv4 address");
        close();
        return false;
    }

    if (::connect(socket_fd_, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) < 0) {
        log(LogLevel::Error, std::string("connect data socket failed: ") + std::strerror(errno));
        close();
        return false;
    }

    open_ = true;

    std::ostringstream oss;
    oss << "connected to DFONE TCP data channel " << endpoint_.device_ip << ':'
        << endpoint_.data_port;
    log(LogLevel::Info, oss.str());
    return true;
}

void StreamClient::close()
{
    if (socket_fd_ >= 0) {
        ::close(socket_fd_);
        socket_fd_ = -1;
    }
    open_ = false;
}

bool StreamClient::is_open() const
{
    return open_;
}

bool StreamClient::capture_once(const CaptureRequest &request)
{
    if (!open_) {
        log(LogLevel::Error, "data channel is not open");
        return false;
    }

    std::ostringstream oss;
    oss << "TODO: capture " << request.sample_count << " samples";
    if (request.save_to_file && !request.output_path.empty()) {
        oss << " to " << request.output_path;
    }
    log(LogLevel::Info, oss.str());
    return true;
}

bool StreamClient::read_capture_packet(IqCapture &capture)
{
    capture = {};
    PacketHeader header{};
    std::vector<std::uint8_t> payload;
    if (!read_packet(header, payload)) {
        return false;
    }

    const auto type = static_cast<PacketType>(header.magic_type);
    if (type != PacketType::kRxIq && type != PacketType::kCalibration) {
        log(LogLevel::Error, "unexpected packet type on data channel");
        return false;
    }

    capture.header = header;
    capture.payload = std::move(payload);
    return true;
}

bool StreamClient::read_packet(PacketHeader &header, std::vector<std::uint8_t> &payload)
{
    if (!open_ || socket_fd_ < 0) {
        log(LogLevel::Error, "data channel is not open");
        return false;
    }

    std::uint8_t raw_header[kHeaderBytes] = {};
    if (!read_exact(socket_fd_, raw_header, sizeof(raw_header))) {
        log(LogLevel::Error, std::string("read data packet header failed: ") + std::strerror(errno));
        close();
        return false;
    }

    const std::uint32_t word0 = read_u32_le(raw_header + 0);
    const std::uint32_t word1 = read_u32_le(raw_header + 4);
    const std::uint32_t word2 = read_u32_le(raw_header + 8);
    const std::uint32_t word3 = read_u32_le(raw_header + 12);

    header.sid = static_cast<std::uint8_t>(word0 >> 24U);
    header.packet_len = word0 & 0x00ffffffU;
    header.magic_type = static_cast<std::uint16_t>(word1 >> 16U);
    header.seq = static_cast<std::uint16_t>(word1 & 0xffffU);
    header.timestamp = static_cast<std::uint64_t>(word2) |
                       (static_cast<std::uint64_t>(word3) << 32U);

    if (header.packet_len < kHeaderBytes || header.packet_len > kMaxPacketBytes) {
        log(LogLevel::Error, "invalid DFONE data packet length");
        close();
        return false;
    }

    payload.resize(header.packet_len - kHeaderBytes);
    if (!payload.empty() && !read_exact(socket_fd_, payload.data(), payload.size())) {
        log(LogLevel::Error, std::string("read data packet payload failed: ") + std::strerror(errno));
        close();
        return false;
    }

    return true;
}

}  // namespace dfone
