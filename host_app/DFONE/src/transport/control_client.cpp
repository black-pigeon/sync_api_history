#include "dfone/control_client.hpp"

#include <arpa/inet.h>
#include <algorithm>
#include <cerrno>
#include <cstring>
#include <limits>
#include <netinet/in.h>
#include <sstream>
#include <sys/socket.h>
#include <unistd.h>
#include <utility>

#include "dfone/log.hpp"

namespace dfone {
namespace {

constexpr std::size_t kHeaderBytes = 16;
constexpr std::size_t kCommandBytes = 24;
constexpr std::size_t kMaxPacketBytes = 64U * 1024U * 1024U;
constexpr std::uint8_t kDefaultSid = 0x70;

std::uint32_t read_u32_le(const std::uint8_t *p)
{
    return static_cast<std::uint32_t>(p[0]) |
           (static_cast<std::uint32_t>(p[1]) << 8U) |
           (static_cast<std::uint32_t>(p[2]) << 16U) |
           (static_cast<std::uint32_t>(p[3]) << 24U);
}

void write_u32_le(std::uint8_t *p, std::uint32_t v)
{
    p[0] = static_cast<std::uint8_t>(v & 0xffU);
    p[1] = static_cast<std::uint8_t>((v >> 8U) & 0xffU);
    p[2] = static_cast<std::uint8_t>((v >> 16U) & 0xffU);
    p[3] = static_cast<std::uint8_t>((v >> 24U) & 0xffU);
}

bool write_all(int fd, const std::uint8_t *data, std::size_t len)
{
    std::size_t sent = 0;
    while (sent < len) {
        const ssize_t n = ::send(fd, data + sent, len - sent, MSG_NOSIGNAL);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            return false;
        }
        if (n == 0) {
            return false;
        }
        sent += static_cast<std::size_t>(n);
    }
    return true;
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
            return false;
        }
        got += static_cast<std::size_t>(n);
    }
    return true;
}

std::uint32_t encode_capture_sample_count(std::size_t sample_count)
{
    if (sample_count == 0) {
        return 0;
    }
    return static_cast<std::uint32_t>(
        std::min<std::size_t>(sample_count, std::numeric_limits<std::uint32_t>::max()));
}

}  // namespace

ControlClient::ControlClient(DeviceEndpoint endpoint)
    : endpoint_(std::move(endpoint))
{
}

bool ControlClient::connect()
{
    if (connected_) {
        return true;
    }

    socket_fd_ = ::socket(AF_INET, SOCK_STREAM, 0);
    if (socket_fd_ < 0) {
        log(LogLevel::Error, std::string("create TCP socket failed: ") + std::strerror(errno));
        return false;
    }

    timeval timeout{};
    timeout.tv_sec = 10;
    timeout.tv_usec = 0;
    (void)::setsockopt(socket_fd_, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
    (void)::setsockopt(socket_fd_, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(endpoint_.command_port);
    if (::inet_pton(AF_INET, endpoint_.device_ip.c_str(), &addr.sin_addr) != 1) {
        log(LogLevel::Error, "device-ip must be an IPv4 address");
        disconnect();
        return false;
    }

    if (::connect(socket_fd_, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) < 0) {
        log(LogLevel::Error, std::string("connect failed: ") + std::strerror(errno));
        disconnect();
        return false;
    }

    connected_ = true;

    std::ostringstream oss;
    oss << "connected to DFONE TCP control/data channel " << endpoint_.device_ip << ':'
        << endpoint_.command_port;
    log(LogLevel::Info, oss.str());
    return true;
}

void ControlClient::disconnect()
{
    if (socket_fd_ >= 0) {
        ::close(socket_fd_);
        socket_fd_ = -1;
    }
    connected_ = false;
}

bool ControlClient::is_connected() const
{
    return connected_;
}

const DeviceEndpoint &ControlClient::endpoint() const
{
    return endpoint_;
}

bool ControlClient::set_rx_gain(std::uint32_t gain_db)
{
    return send_command(CommandAddress::kSetRxGain, gain_db);
}

bool ControlClient::set_tx_attenuation(std::uint32_t atten_db)
{
    return send_command(CommandAddress::kSetTxAtten, atten_db);
}

bool ControlClient::set_tx_cal_source(std::uint32_t source)
{
    return send_command(CommandAddress::kSetTxCalSource, source != 0U ? 1U : 0U);
}

bool ControlClient::set_ref_clock_source(std::uint32_t source)
{
    return send_command(CommandAddress::kSetRefClockSource, source & 0x3U);
}

bool ControlClient::configure_adf4002()
{
    return send_command(CommandAddress::kConfigureAdf4002, 0);
}

bool ControlClient::set_sample_rate(std::uint32_t sample_rate_hz)
{
    return send_command(CommandAddress::kSetSampleClockRate, sample_rate_hz);
}

bool ControlClient::set_rx_lo_frequency(std::uint64_t rx_lo_hz)
{
    const std::uint32_t lo_low = static_cast<std::uint32_t>(rx_lo_hz & 0xffffffffULL);
    const std::uint32_t lo_high = static_cast<std::uint32_t>((rx_lo_hz >> 32U) & 0xffffffffULL);

    return send_command(CommandAddress::kSetRxLoFreqLow, lo_low) &&
           send_command(CommandAddress::kSetRxLoFreqHigh, lo_high);
}

bool ControlClient::set_calibration_rx_lo_frequency(std::uint64_t rx_lo_hz)
{
    const std::uint32_t lo_low = static_cast<std::uint32_t>(rx_lo_hz & 0xffffffffULL);
    const std::uint32_t lo_high = static_cast<std::uint32_t>((rx_lo_hz >> 32U) & 0xffffffffULL);

    return send_command(CommandAddress::kSetCalRxLoFreqLow, lo_low) &&
           send_command(CommandAddress::kSetCalRxLoFreqHigh, lo_high);
}

bool ControlClient::set_tx_lo_frequency(std::uint64_t tx_lo_hz)
{
    (void)tx_lo_hz;
    log(LogLevel::Warn,
        "independent TX LO command is not defined by current DFONE firmware; RX LO command also sets active TX LO");
    return true;
}

bool ControlClient::set_rf_switch(RfSwitchMode mode)
{
    return send_command(CommandAddress::kSetRfSwitch, static_cast<std::uint32_t>(mode));
}

bool ControlClient::set_factory_phase(
    const std::array<std::int16_t, kPhaseCompCount> &phase_comp)
{
    static constexpr CommandAddress kPhaseAddrs[kPhaseCompCount] = {
        CommandAddress::kSetSwitchPhase0,
        CommandAddress::kSetSwitchPhase1,
        CommandAddress::kSetSwitchPhase2,
        CommandAddress::kSetSwitchPhase3,
        CommandAddress::kSetSwitchPhase4,
        CommandAddress::kSetSwitchPhase5,
        CommandAddress::kSetSwitchPhase6,
    };

    for (std::size_t i = 0; i < phase_comp.size(); ++i) {
        const std::uint32_t value =
            static_cast<std::uint32_t>(static_cast<std::uint16_t>(phase_comp[i]));
        if (!send_command(kPhaseAddrs[i], value)) {
            return false;
        }
    }

    return true;
}

bool ControlClient::request_internal_uncalibrated_iq(IqCapture &capture, std::size_t sample_count)
{
    return send_command_for_capture(CommandAddress::kGetInternalUncalIq,
                                    encode_capture_sample_count(sample_count),
                                    capture);
}

bool ControlClient::request_external_uncalibrated_iq(IqCapture &capture, std::size_t sample_count)
{
    return send_command_for_capture(CommandAddress::kGetExternalUncalIq,
                                    encode_capture_sample_count(sample_count),
                                    capture);
}

bool ControlClient::request_synchronized_iq(IqCapture &capture, std::size_t sample_count)
{
    return send_command_for_capture(CommandAddress::kGetIq,
                                    encode_capture_sample_count(sample_count),
                                    capture);
}

bool ControlClient::request_uncorrected_iq(IqCapture &capture, std::size_t sample_count)
{
    return send_command_for_capture(CommandAddress::kGetUncorrectedIq,
                                    encode_capture_sample_count(sample_count),
                                    capture);
}

bool ControlClient::send_command(CommandAddress addr, std::uint32_t value)
{
    if (!send_command_frame(addr, value)) {
        return false;
    }

    std::uint64_t response = 1;
    if (!read_response(response)) {
        return false;
    }

    if (response != 0) {
        std::ostringstream oss;
        oss << "command failed addr=0x" << std::hex << static_cast<std::uint32_t>(addr)
            << " response=0x" << response;
        log(LogLevel::Error, oss.str());
        return false;
    }

    return true;
}

bool ControlClient::send_command_for_capture(CommandAddress addr,
                                             std::uint32_t value,
                                             IqCapture &capture)
{
    capture = {};
    if (!send_command_frame(addr, value)) {
        return false;
    }

    bool got_capture = false;
    while (true) {
        PacketHeader header{};
        std::vector<std::uint8_t> payload;
        if (!read_packet(header, payload)) {
            return false;
        }

        const auto type = static_cast<PacketType>(header.magic_type);
        if (type == PacketType::kRxIq || type == PacketType::kCalibration) {
            capture.header = header;
            capture.payload = std::move(payload);
            got_capture = true;
            continue;
        }

        if (type == PacketType::kResponse) {
            if (payload.size() < sizeof(std::uint64_t)) {
                log(LogLevel::Error, "short response packet");
                return false;
            }
            const std::uint64_t response =
                static_cast<std::uint64_t>(read_u32_le(payload.data())) |
                (static_cast<std::uint64_t>(read_u32_le(payload.data() + 4)) << 32U);
            if (response != 0) {
                log(LogLevel::Error, "capture command returned non-zero response");
                return false;
            }
            return got_capture;
        }

        log(LogLevel::Warn, "ignored unexpected packet while waiting for capture");
    }
}

bool ControlClient::send_command_frame(CommandAddress addr, std::uint32_t value)
{
    if (!connected_ || socket_fd_ < 0) {
        log(LogLevel::Error, "control channel is not connected");
        return false;
    }

    std::uint8_t frame[kCommandBytes] = {};
    write_u32_le(frame + 0, (static_cast<std::uint32_t>(kDefaultSid) << 24U) |
                              static_cast<std::uint32_t>(kCommandBytes));
    write_u32_le(frame + 4, (static_cast<std::uint32_t>(PacketType::kControl) << 16U) |
                              static_cast<std::uint32_t>(next_seq_++));
    write_u32_le(frame + 8, 0);
    write_u32_le(frame + 12, 0);
    write_u32_le(frame + 16, value);
    write_u32_le(frame + 20, static_cast<std::uint32_t>(addr));

    if (!write_all(socket_fd_, frame, sizeof(frame))) {
        log(LogLevel::Error, std::string("send command failed: ") + std::strerror(errno));
        disconnect();
        return false;
    }

    return true;
}

bool ControlClient::read_packet(PacketHeader &header, std::vector<std::uint8_t> &payload)
{
    std::uint8_t raw_header[kHeaderBytes] = {};
    if (!read_exact(socket_fd_, raw_header, sizeof(raw_header))) {
        log(LogLevel::Error, std::string("read packet header failed: ") + std::strerror(errno));
        disconnect();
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
        log(LogLevel::Error, "invalid DFONE packet length");
        disconnect();
        return false;
    }

    payload.resize(header.packet_len - kHeaderBytes);
    if (!payload.empty() && !read_exact(socket_fd_, payload.data(), payload.size())) {
        log(LogLevel::Error, std::string("read packet payload failed: ") + std::strerror(errno));
        disconnect();
        return false;
    }

    return true;
}

bool ControlClient::read_response(std::uint64_t &response)
{
    while (true) {
        PacketHeader header{};
        std::vector<std::uint8_t> payload;
        if (!read_packet(header, payload)) {
            return false;
        }

        if (static_cast<PacketType>(header.magic_type) != PacketType::kResponse) {
            log(LogLevel::Warn, "ignored non-response packet while waiting for command response");
            continue;
        }

        if (payload.size() < sizeof(std::uint64_t)) {
            log(LogLevel::Error, "short response packet");
            return false;
        }

        response = static_cast<std::uint64_t>(read_u32_le(payload.data())) |
                   (static_cast<std::uint64_t>(read_u32_le(payload.data() + 4)) << 32U);
        return true;
    }
}

}  // namespace dfone
