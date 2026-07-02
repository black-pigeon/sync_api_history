#include "embedded_iqtaxi/control_client.hpp"

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <stdexcept>
#include <string>

#include <arpa/inet.h>
#include <netdb.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

namespace embedded_iqtaxi {
namespace {

constexpr std::uint32_t kCtrlPacketBytes = 32u;
constexpr std::uint32_t kPacketTypeCtrl = 0x5501u;
constexpr std::uint32_t kPacketTypeResp = 0x5502u;
constexpr std::uint32_t kCmdWriteReg = 0x0002u;
constexpr std::uint32_t kCmdReadReg = 0x0003u;
constexpr std::uint32_t kFlagRead = 0x01u;
constexpr std::uint32_t kFlagWrite = 0x02u;
constexpr std::uint32_t kReadbackAddr = 0xFFFFu;
constexpr std::uint32_t kControlSid = 0x70u;

std::string errno_message(const std::string& prefix)
{
    return prefix + ": " + std::strerror(errno);
}

void serialize_header(std::uint32_t* words,
                      std::uint16_t packet_type,
                      std::uint16_t seq,
                      std::uint8_t sid)
{
    words[0] = (static_cast<std::uint32_t>(sid) << 24) | kCtrlPacketBytes;
    words[1] = (static_cast<std::uint32_t>(packet_type) << 16) | seq;
    words[2] = 0u;
    words[3] = 0u;
}

} // namespace

ControlClient::ControlClient(std::string host, std::uint16_t port, double timeout_sec)
    : host_(std::move(host))
    , port_(port)
    , timeout_sec_(timeout_sec)
{
}

ControlClient::~ControlClient()
{
    close();
}

ControlClient::ControlClient(ControlClient&& other) noexcept
{
    *this = std::move(other);
}

ControlClient& ControlClient::operator=(ControlClient&& other) noexcept
{
    if (this == &other)
        return *this;

    close();
    host_ = std::move(other.host_);
    port_ = other.port_;
    timeout_sec_ = other.timeout_sec_;
    fd_ = other.fd_;
    seq_ = other.seq_;
    other.fd_ = -1;
    other.seq_ = 0;
    return *this;
}

void ControlClient::open()
{
    if (fd_ >= 0)
        return;

    fd_ = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (fd_ < 0)
        throw std::runtime_error(errno_message("socket"));

    sockaddr_in addr {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port_);

    if (::inet_pton(AF_INET, host_.c_str(), &addr.sin_addr) != 1) {
        addrinfo hints {};
        addrinfo* result = nullptr;
        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_DGRAM;
        const int rc = ::getaddrinfo(host_.c_str(), nullptr, &hints, &result);
        if (rc != 0 || !result) {
            close();
            throw std::runtime_error("resolve " + host_ + ": " + gai_strerror(rc));
        }
        addr.sin_addr = reinterpret_cast<sockaddr_in*>(result->ai_addr)->sin_addr;
        ::freeaddrinfo(result);
    }

    if (::connect(fd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        const auto error = errno_message("connect " + host_ + ":" + std::to_string(port_));
        close();
        throw std::runtime_error(error);
    }
}

void ControlClient::close() noexcept
{
    if (fd_ >= 0) {
        ::close(fd_);
        fd_ = -1;
    }
}

void ControlClient::poke32(std::uint32_t addr, std::uint32_t data)
{
    (void)command(addr, data, false);
}

void ControlClient::poke64(std::uint32_t addr, std::uint64_t data)
{
    (void)command(addr, data, false);
}

std::uint32_t ControlClient::peek32(std::uint32_t addr)
{
    return static_cast<std::uint32_t>(command(kReadbackAddr, addr, true));
}

std::uint64_t ControlClient::peek64(std::uint32_t addr)
{
    return command(kReadbackAddr, addr, true);
}

void ControlClient::set_timeout(double timeout_sec)
{
    timeout_sec_ = std::max(timeout_sec, 0.001);
}

std::uint64_t ControlClient::command(std::uint32_t addr, std::uint64_t data, bool read_back)
{
    if (fd_ < 0)
        throw std::runtime_error("control socket is not open");

    std::uint32_t words[8] = {};
    const std::uint16_t seq = seq_++;
    serialize_header(words, kPacketTypeCtrl, seq, kControlSid);

    words[4] = (read_back ? kCmdReadReg : kCmdWriteReg) |
               ((read_back ? kFlagRead : kFlagWrite) << 16);
    words[5] = read_back ? static_cast<std::uint32_t>(data) : addr;
    words[6] = read_back ? 0u : static_cast<std::uint32_t>(data & 0xFFFFFFFFull);
    words[7] = read_back ? 0u : static_cast<std::uint32_t>((data >> 32) & 0xFFFFFFFFull);

    const ssize_t sent = ::send(fd_, words, sizeof(words), 0);
    if (sent != static_cast<ssize_t>(sizeof(words))) {
        if (sent < 0)
            throw std::runtime_error(errno_message("send control command"));
        throw std::runtime_error("short control command send");
    }

    return wait_response(seq, read_back);
}

std::uint64_t ControlClient::wait_response(std::uint16_t expected_seq, bool read_back)
{
    for (;;) {
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(fd_, &readfds);

        timeval timeout {};
        timeout.tv_sec = static_cast<time_t>(timeout_sec_);
        timeout.tv_usec = static_cast<suseconds_t>(
            (timeout_sec_ - static_cast<double>(timeout.tv_sec)) * 1000000.0);

        const int ready = ::select(fd_ + 1, &readfds, nullptr, nullptr, &timeout);
        if (ready < 0) {
            if (errno == EINTR)
                continue;
            throw std::runtime_error(errno_message("select control response"));
        }
        if (ready == 0)
            throw std::runtime_error("control response timeout");

        std::uint32_t words[8] = {};
        const ssize_t got = ::recv(fd_, words, sizeof(words), 0);
        if (got < 0) {
            if (errno == EINTR)
                continue;
            throw std::runtime_error(errno_message("recv control response"));
        }
        if (got < static_cast<ssize_t>(sizeof(words)))
            continue;

        const std::uint32_t packet_len = words[0] & 0x00FFFFFFu;
        const std::uint16_t packet_type = static_cast<std::uint16_t>(words[1] >> 16);
        const std::uint16_t seq = static_cast<std::uint16_t>(words[1] & 0xFFFFu);
        if (packet_type != kPacketTypeResp || seq != expected_seq || packet_len != kCtrlPacketBytes)
            continue;

        if (!read_back)
            return 0;
        return (static_cast<std::uint64_t>(words[6]) << 32) | words[5];
    }
}

} // namespace embedded_iqtaxi
