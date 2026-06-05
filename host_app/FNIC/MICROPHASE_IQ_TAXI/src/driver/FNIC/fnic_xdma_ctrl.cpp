#include "fnic_xdma_ctrl.hpp"

#include <algorithm>
#include <chrono>
#include <stdexcept>

using namespace sdr::driver;
using namespace sdr::core;

namespace {
constexpr double kDefaultTimeoutSec = 1.0;
}

fnic_xdma_ctrl::fnic_xdma_ctrl(const xdma_zero_copy::sptr& ctrl_xport,
                               const xdma_zero_copy::sptr& resp_xport)
    : ctrl_xport_(ctrl_xport)
    , resp_xport_(resp_xport)
{
    if (!ctrl_xport_ || !resp_xport_)
        throw std::runtime_error("fnic_xdma_ctrl requires valid ctrl/resp transports");
}

fnic_ctrl_response fnic_xdma_ctrl::send_command(uint16_t cmd_id,
                                                uint8_t flags,
                                                uint8_t target,
                                                uint32_t arg0,
                                                uint32_t arg1,
                                                uint32_t arg2,
                                                uint64_t timestamp,
                                                uint8_t sid,
                                                double timeout_sec)
{
    managed_send_buffer::sptr send_buff =
        ctrl_xport_->get_send_buff(timeout_sec, FNIC_XDMA_CTRL_BYTES);
    if (!send_buff)
        throw std::runtime_error("failed to allocate FNIC CTRL send buffer");

    uint8_t* p = static_cast<uint8_t*>(send_buff->cast<void*>());
    fnic_ctrl_packet pkt;
    pkt.hdr.magic_type = FNIC_XDMA_MAGIC_CTRL;
    pkt.hdr.seq = seq_;
    pkt.hdr.sid = sid;
    pkt.hdr.length = FNIC_XDMA_CTRL_BYTES;
    pkt.timestamp = timestamp;
    pkt.cmd_id = cmd_id;
    pkt.flags = flags;
    pkt.target = target;
    pkt.arg0 = arg0;
    pkt.arg1 = arg1;
    pkt.arg2 = arg2;
    fnic_write_ctrl_packet(p, pkt);
    send_buff->commit(FNIC_XDMA_CTRL_BYTES);
    send_buff.reset();

    fnic_ctrl_response resp = wait_for_response(seq_, sid, timeout_sec);
    seq_ = static_cast<uint16_t>(seq_ + 1u);
    return resp;
}

fnic_ctrl_response fnic_xdma_ctrl::wait_for_response(uint16_t expected_seq,
                                                     uint8_t expected_sid,
                                                     double timeout_sec)
{
    const auto deadline = std::chrono::steady_clock::now() +
        std::chrono::duration<double>(std::max(timeout_sec, kDefaultTimeoutSec));

    for (;;) {
        const auto now = std::chrono::steady_clock::now();
        if (now >= deadline)
            throw std::runtime_error("FNIC CTRL response timeout");

        const double remaining = std::chrono::duration<double>(deadline - now).count();
        managed_recv_buffer::sptr recv_buff = resp_xport_->get_recv_buff(remaining);
        if (!recv_buff)
            throw std::runtime_error("FNIC CTRL response timeout");
        if (recv_buff->size() < FNIC_XDMA_RESP_BYTES)
            continue;

        fnic_ctrl_response response;
        response.pkt =
            fnic_parse_resp_packet(static_cast<const uint8_t*>(recv_buff->cast<const void*>()));
        if (response.pkt.hdr.magic_type != FNIC_XDMA_MAGIC_RESP)
            continue;
        if (response.pkt.hdr.length != FNIC_XDMA_RESP_BYTES)
            continue;
        if (response.pkt.hdr.seq != expected_seq || response.pkt.hdr.sid != expected_sid)
            continue;
        if (response.pkt.status != FNIC_XDMA_STATUS_OK) {
            throw std::runtime_error("FNIC CTRL command failed, status=" +
                                     std::to_string(response.pkt.status));
        }
        return response;
    }
}
