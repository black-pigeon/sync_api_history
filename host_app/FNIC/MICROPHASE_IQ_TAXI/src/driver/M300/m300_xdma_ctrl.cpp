#include "m300_xdma_ctrl.hpp"

#include <algorithm>
#include <chrono>
#include <cstring>
#include <stdexcept>

using namespace sdr::driver;
using namespace sdr::core;

namespace {
constexpr double kDefaultTimeoutSec = 1.0;
}

m300_xdma_ctrl::m300_xdma_ctrl(const xdma_zero_copy::sptr& ctrl_xport,
                               const xdma_zero_copy::sptr& resp_xport)
    : _ctrl_xport(ctrl_xport)
    , _resp_xport(resp_xport)
{
    if (!_ctrl_xport || !_resp_xport) {
        throw std::runtime_error("m300_xdma_ctrl requires valid ctrl/resp transports");
    }
}

m300_ctrl_response m300_xdma_ctrl::send_command(uint16_t cmd_id,
                                                uint8_t flags,
                                                uint8_t target,
                                                uint32_t arg0,
                                                uint32_t arg1,
                                                uint32_t arg2,
                                                uint64_t timestamp,
                                                uint8_t sid,
                                                double timeout_sec)
{
    managed_send_buffer::sptr send_buff = _ctrl_xport->get_send_buff(timeout_sec, M300_CTRL_BYTES);
    if (!send_buff) {
        throw std::runtime_error("failed to allocate M300 CTRL send buffer");
    }

    uint8_t* p = static_cast<uint8_t*>(send_buff->cast<void*>());
    m300_ctrl_packet pkt;
    pkt.hdr.magic_type = M300_MAGIC_CTRL;
    pkt.hdr.seq = _seq;
    pkt.hdr.sid = sid;
    pkt.hdr.length = M300_CTRL_BYTES;
    pkt.timestamp = timestamp;
    pkt.cmd_id = cmd_id;
    pkt.flags = flags;
    pkt.target = target;
    pkt.arg0 = arg0;
    pkt.arg1 = arg1;
    pkt.arg2 = arg2;
    write_ctrl_packet(p, pkt);
    send_buff->commit(M300_CTRL_BYTES);
    send_buff.reset();

    m300_ctrl_response resp = wait_for_response(_seq, sid, timeout_sec);
    _seq = static_cast<uint16_t>(_seq + 1u);
    return resp;
}

m300_ctrl_response m300_xdma_ctrl::wait_for_response(uint16_t expected_seq,
                                                     uint8_t expected_sid,
                                                     double timeout_sec)
{
    const auto deadline = std::chrono::steady_clock::now() +
        std::chrono::duration<double>(std::max(timeout_sec, kDefaultTimeoutSec));

    for (;;) {
        const auto now = std::chrono::steady_clock::now();
        if (now >= deadline) {
            throw std::runtime_error("M300 CTRL response timeout");
        }

        const double remaining = std::chrono::duration<double>(deadline - now).count();
        managed_recv_buffer::sptr recv_buff = _resp_xport->get_recv_buff(remaining);
        if (!recv_buff) {
            throw std::runtime_error("M300 CTRL response timeout");
        }
        if (recv_buff->size() < M300_RESP_BYTES) {
            continue;
        }

        m300_ctrl_response response;
        response.pkt = parse_resp_packet(static_cast<const uint8_t*>(recv_buff->cast<const void*>()));
        if (response.pkt.hdr.magic_type != M300_MAGIC_RESP) {
            continue;
        }
        if (response.pkt.hdr.length != M300_RESP_BYTES) {
            continue;
        }
        if (response.pkt.hdr.seq != expected_seq || response.pkt.hdr.sid != expected_sid) {
            continue;
        }
        if (response.pkt.status != M300_STATUS_OK) {
            throw std::runtime_error("M300 CTRL command failed, status=" +
                                     std::to_string(response.pkt.status));
        }
        return response;
    }
}

m300_ctrl_response m300_xdma_ctrl::nop(double timeout_sec)
{
    return send_command(M300_CMD_NOP, 0x00, 0x00, 0, 0, 0, 0, 0, timeout_sec);
}

m300_ctrl_response m300_xdma_ctrl::get_version(double timeout_sec)
{
    return send_command(M300_CMD_GET_VERSION, 0x00, 0x00, 0, 0, 0, 0, 0, timeout_sec);
}

m300_ctrl_response m300_xdma_ctrl::write_reg(uint32_t addr, uint32_t value, double timeout_sec)
{
    return send_command(M300_CMD_WRITE_REG, 0x02, 0x00, addr, value, 0, 0, 0, timeout_sec);
}

m300_ctrl_response m300_xdma_ctrl::write_reg64(uint32_t addr, uint64_t value, double timeout_sec)
{
    return send_command(M300_CMD_WRITE_REG, 0x02, 0x00, addr,
                        static_cast<uint32_t>(value),
                        static_cast<uint32_t>(value >> 32),
                        0, 0, timeout_sec);
}

uint32_t m300_xdma_ctrl::read_reg(uint32_t addr, double timeout_sec)
{
    const m300_ctrl_response resp =
        send_command(M300_CMD_READ_REG, 0x01, 0x00, addr, 0, 0, 0, 0, timeout_sec);
    return resp.pkt.value0;
}

uint64_t m300_xdma_ctrl::read_reg64(uint32_t addr, double timeout_sec)
{
    const m300_ctrl_response resp =
        send_command(M300_CMD_READ_REG, 0x01, 0x00, addr, 0, 0, 0, 0, timeout_sec);
    return (static_cast<uint64_t>(resp.pkt.value1) << 32) | resp.pkt.value0;
}

m300_ctrl_response m300_xdma_ctrl::set_rx_packet_bytes(uint32_t packet_bytes, double timeout_sec)
{
    return send_command(M300_CMD_SET_RX_PACKET_BYTES, 0x02, 0x00, packet_bytes, 0, 0, 0, 0, timeout_sec);
}

m300_ctrl_response m300_xdma_ctrl::start_rx(double timeout_sec)
{
    return send_command(M300_CMD_START_RX, 0x02, 0x00, 1, 0, 0, 0, 0, timeout_sec);
}

m300_ctrl_response m300_xdma_ctrl::stop_rx(double timeout_sec)
{
    return send_command(M300_CMD_STOP_RX, 0x02, 0x00, 1, 0, 0, 0, 0, timeout_sec);
}

m300_ctrl_response m300_xdma_ctrl::set_rx_sid(uint32_t sid, double timeout_sec)
{
    return send_command(M300_CMD_SET_RX_SID, 0x02, 0x00, sid, 0, 0, 0, 0, timeout_sec);
}

m300_ctrl_response m300_xdma_ctrl::set_timestamp(uint64_t ts, double timeout_sec)
{
    return send_command(M300_CMD_SET_TIMESTAMP, 0x02, 0x00,
                        static_cast<uint32_t>(ts),
                        static_cast<uint32_t>(ts >> 32),
                        0, ts, 0, timeout_sec);
}

uint64_t m300_xdma_ctrl::get_timestamp(double timeout_sec)
{
    const m300_ctrl_response resp =
        send_command(M300_CMD_GET_TIMESTAMP, 0x01, 0x00, 0, 0, 0, 0, 0, timeout_sec);
    return (static_cast<uint64_t>(resp.pkt.value1) << 32) | resp.pkt.value0;
}

m300_ctrl_response m300_xdma_ctrl::clear_counters(uint32_t mask, double timeout_sec)
{
    return send_command(M300_CMD_CLEAR_COUNTERS, 0x02, 0x00, mask, 0, 0, 0, 0, timeout_sec);
}

uint64_t m300_xdma_ctrl::get_counter(uint32_t counter_id, double timeout_sec)
{
    const m300_ctrl_response resp =
        send_command(M300_CMD_GET_COUNTER, 0x01, 0x00, counter_id, 0, 0, 0, 0, timeout_sec);
    return (static_cast<uint64_t>(resp.pkt.value1) << 32) | resp.pkt.value0;
}
