#include "m300_tx_streamer.hpp"

#include "include/sdr/api/Device.hpp"
#include "m300_xdma_protocol.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <utility>

using sdr::core::managed_send_buffer;
using sdr::driver::M300_HDR_BYTES;
using sdr::driver::M300_MAGIC_TX;
using sdr::driver::m300_header;
using sdr::driver::store_le64;
using sdr::driver::write_header;

namespace {
constexpr double kCtrlTimeoutSec = 1.0;
constexpr size_t kAxisBytes = 16u;
constexpr size_t kSamplesPerAxisWord = 4u;
constexpr size_t kMaxAggregatePackets = 16u;

size_t align_up(size_t value, size_t alignment)
{
    return ((value + alignment - 1u) / alignment) * alignment;
}

void store_le32(uint8_t* p, uint32_t value)
{
    p[0] = static_cast<uint8_t>(value);
    p[1] = static_cast<uint8_t>(value >> 8u);
    p[2] = static_cast<uint8_t>(value >> 16u);
    p[3] = static_cast<uint8_t>(value >> 24u);
}

uint32_t pack_iq(int16_t i_sample, int16_t q_sample)
{
    return (static_cast<uint32_t>(static_cast<uint16_t>(i_sample)) << 16u) |
           static_cast<uint16_t>(q_sample);
}

int16_t float_to_i16(float value)
{
    const float clipped = std::clamp(value, -1.0f, 1.0f);
    return static_cast<int16_t>(std::lround(clipped * 32767.0f));
}
}

m300_tx_streamer::m300_tx_streamer(const sdr::driver::m300_xdma_ctrl::sptr& ctrl,
                                   const sdr::core::xdma_zero_copy::sptr& tx_xport,
                                   size_t max_packet_bytes,
                                   std::function<void()> tx_active_callback)
    : _ctrl(ctrl)
    , _tx_xport(tx_xport)
    , _max_packet_bytes(max_packet_bytes)
    , _tx_active_callback(std::move(tx_active_callback))
{
    if (!_ctrl || !_tx_xport) {
        throw std::runtime_error("m300_tx_streamer requires valid ctrl and TX transport");
    }

    if (_max_packet_bytes <= M300_HDR_BYTES + kAxisBytes ||
        (_max_packet_bytes % kAxisBytes) != 0u) {
        throw std::runtime_error("M300 TX protocol packet size is invalid");
    }

    const size_t frame_bytes = _tx_xport->get_send_frame_size();
    if (frame_bytes < _max_packet_bytes) {
        throw std::runtime_error("M300 TX transport frame is too small");
    }
    _max_packets_per_write = std::min(
        kMaxAggregatePackets, frame_bytes / _max_packet_bytes);
    _max_samples_per_packet =
        ((_max_packet_bytes - M300_HDR_BYTES) / kAxisBytes) * kSamplesPerAxisWord;
    _max_samples_per_send = _max_samples_per_packet * _max_packets_per_write;
    _samples_per_packet = _max_samples_per_packet;
}

m300_tx_streamer::~m300_tx_streamer()
{
    try {
        set_stream_tx_stop();
    } catch (...) {
    }
}

size_t m300_tx_streamer::get_num_channels() const
{
    return 1u;
}

size_t m300_tx_streamer::get_max_num_samps() const
{
    return _max_samples_per_send;
}

void m300_tx_streamer::configure(size_t samples_per_packet,
                                 bool timed,
                                 uint8_t channel_enable)
{
    if (channel_enable != 0x01u) {
        throw std::runtime_error("M300 TX streamer currently supports one channel");
    }

    std::lock_guard<std::mutex> lock(_mutex);
    _channel_enable = channel_enable;
    _samples_per_packet = std::max<size_t>(
        1u, std::min(samples_per_packet, _max_samples_per_packet));
    _ignore_timestamps = !timed;
    if (_active) {
        configure_hardware_locked();
    }
}

void m300_tx_streamer::set_tx_source(uint32_t source)
{
    std::lock_guard<std::mutex> lock(_mutex);
    _tx_source = source;
    if (_active) {
        _ctrl->write_axi(kCenterCtrlBase + kRegTxSourceSel, source, kCtrlTimeoutSec);
    }
}

void m300_tx_streamer::set_stream_tx_start()
{
    std::lock_guard<std::mutex> lock(_mutex);
    _sequence = 0u;
    _active = true;
    _tx_active_callback_pending = static_cast<bool>(_tx_active_callback);
    configure_hardware_locked();
}

void m300_tx_streamer::set_stream_tx_stop()
{
    std::lock_guard<std::mutex> lock(_mutex);
    _active = false;
    _tx_active_callback_pending = false;
    _ctrl->write_axi(kCenterCtrlBase + kRegTxSourceSel, kTxSourceOff, kCtrlTimeoutSec);
}

void m300_tx_streamer::dds_ctrl(uint32_t phase_ctrl)
{
    std::lock_guard<std::mutex> lock(_mutex);
    _ctrl->write_axi(kCenterCtrlBase + kRegTxDdsFreqCtrl, phase_ctrl, kCtrlTimeoutSec);
}

size_t m300_tx_streamer::send(const buffs_type& buffs,
                              size_t nsamps_per_buff,
                              uint64_t& time_stamp,
                              uint32_t sample_format)
{
    return send_impl(buffs, nsamps_per_buff, time_stamp, sample_format, 1.0);
}

size_t m300_tx_streamer::send_nonblocking(const buffs_type& buffs,
                                          size_t nsamps_per_buff,
                                          uint64_t& time_stamp,
                                          uint32_t sample_format)
{
    return send_impl(buffs, nsamps_per_buff, time_stamp, sample_format, 0.0);
}

size_t m300_tx_streamer::send_impl(const buffs_type& buffs,
                                   size_t nsamps_per_buff,
                                   uint64_t& time_stamp,
                                   uint32_t sample_format,
                                   double timeout_sec)
{
    if (buffs.size() != 1u || buffs[0] == nullptr || nsamps_per_buff == 0u) {
        return 0u;
    }
    if (sample_format != MICRORF_FORMAT_FLOAT32 &&
        sample_format != MICRORF_FORMAT_INT16) {
        throw std::runtime_error("M300 TX supports CF32 and CS16 samples");
    }

    std::unique_lock<std::mutex> lock(_mutex);
    if (!_active) {
        return 0u;
    }

    const size_t sample_bytes = sample_format == MICRORF_FORMAT_FLOAT32 ?
        sizeof(float) * 2u : sizeof(int16_t) * 2u;
    const uint8_t* source = static_cast<const uint8_t*>(buffs[0]);
    size_t total_sent = 0u;

    while (total_sent < nsamps_per_buff) {
        managed_send_buffer::sptr buffer =
            _tx_xport->get_send_buff(timeout_sec, static_cast<uint32_t>(_max_packet_bytes));
        if (!buffer) {
            break;
        }

        uint8_t* aggregate = buffer->cast<uint8_t*>();
        const size_t aggregate_capacity = buffer->size();
        size_t aggregate_bytes = 0u;
        size_t aggregate_samples = 0u;
        size_t aggregate_packets = 0u;

        while (total_sent + aggregate_samples < nsamps_per_buff &&
               aggregate_packets < _max_packets_per_write) {
            const size_t packet_samples = std::min(
                _samples_per_packet,
                nsamps_per_buff - total_sent - aggregate_samples);
            const size_t padded_samples = align_up(packet_samples, kSamplesPerAxisWord);
            const size_t packet_bytes =
                M300_HDR_BYTES + padded_samples * sizeof(uint32_t);
            if (aggregate_bytes + packet_bytes > aggregate_capacity) {
                break;
            }

            fill_packet(aggregate + aggregate_bytes,
                        source + (total_sent + aggregate_samples) * sample_bytes,
                        packet_samples,
                        padded_samples,
                        time_stamp + total_sent + aggregate_samples,
                        sample_format);
            aggregate_bytes += packet_bytes;
            aggregate_samples += packet_samples;
            ++aggregate_packets;
        }

        if (aggregate_packets == 0u) {
            buffer->commit(0u);
            buffer.reset();
            break;
        }

        buffer->commit(aggregate_bytes);
        buffer.reset();
        total_sent += aggregate_samples;
    }

    time_stamp += total_sent;

    // Configuration writes happen before real TX clock/data activity.  A GUI
    // attenuation change works because it updates the AD9361 only after H2C
    // has populated the FPGA TX path.  Reproduce that ordering once for every
    // stream start, immediately after the first successful data submission.
    const bool notify_tx_active = total_sent > 0u &&
                                  _tx_active_callback_pending &&
                                  static_cast<bool>(_tx_active_callback);
    auto tx_active_callback = _tx_active_callback;
    if (notify_tx_active) {
        // Match the complete path taken by GNU Radio's runtime attenuation
        // setter.  Besides touching the RFIC it rewrites all FPGA TX controls
        // after data is already flowing.
        configure_hardware_locked();
        _tx_active_callback_pending = false;
    }
    lock.unlock();

    if (notify_tx_active) {
        try {
            tx_active_callback();
            std::cout << "M300 TX path and attenuation relatched after first IQ data"
                      << std::endl;
        } catch (const std::exception& ex) {
            std::cerr << "M300 TX post-data attenuation apply failed: "
                      << ex.what() << std::endl;
            std::lock_guard<std::mutex> retry_lock(_mutex);
            if (_active) {
                _tx_active_callback_pending = true;
            }
        }
    }
    return total_sent;
}

void m300_tx_streamer::configure_hardware_locked()
{
    _ctrl->write_axi(kCenterCtrlBase + kRegChannelEnable,
                     _channel_enable, kCtrlTimeoutSec);
    _ctrl->write_axi(kCenterCtrlBase + kRegTxSamplesPerPacket,
                     static_cast<uint32_t>(_samples_per_packet), kCtrlTimeoutSec);
    _ctrl->write_axi(kCenterCtrlBase + kRegIgnoreTxTimestamps,
                     _ignore_timestamps ? 1u : 0u, kCtrlTimeoutSec);
    _ctrl->write_axi(kCenterCtrlBase + kRegFcWindow, 0u, kCtrlTimeoutSec);
    _ctrl->write_axi(kCenterCtrlBase + kRegTxSourceSel,
                     _tx_source, kCtrlTimeoutSec);
}

void m300_tx_streamer::fill_packet(uint8_t* packet,
                                   const void* samples,
                                   size_t sample_count,
                                   size_t padded_samples,
                                   uint64_t timestamp,
                                   uint32_t sample_format)
{
    const size_t packet_bytes = M300_HDR_BYTES + padded_samples * sizeof(uint32_t);
    std::memset(packet, 0, packet_bytes);

    m300_header header;
    header.magic_type = M300_MAGIC_TX;
    header.seq = _sequence++;
    header.sid = 0u;
    header.length = static_cast<uint32_t>(packet_bytes);
    write_header(packet, header);
    store_le64(packet + 8u, timestamp);

    uint8_t* payload = packet + M300_HDR_BYTES;
    for (size_t i = 0; i < sample_count; ++i) {
        int16_t i_sample = 0;
        int16_t q_sample = 0;
        if (sample_format == MICRORF_FORMAT_FLOAT32) {
            const float* input = static_cast<const float*>(samples);
            i_sample = float_to_i16(input[i * 2u]);
            q_sample = float_to_i16(input[i * 2u + 1u]);
        } else {
            const int16_t* input = static_cast<const int16_t*>(samples);
            i_sample = input[i * 2u];
            q_sample = input[i * 2u + 1u];
        }
        store_le32(payload + i * sizeof(uint32_t), pack_iq(i_sample, q_sample));
    }
}
