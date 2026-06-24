#include "./e200_impl.hpp"
#include "../E100/local_e100_regs.hpp"

#include <algorithm>
#include <chrono>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <string>

using namespace e100;

namespace {
constexpr uint32_t kIqPacketHeaderBytes = 16u;
constexpr uint32_t kMiB = 1024u * 1024u;
constexpr uint32_t kE200RecordLengthGranularityBytes = 4u * kMiB;
constexpr uint32_t kE200RecordLengthMinBytes = kE200RecordLengthGranularityBytes;
constexpr uint32_t kE200RecordLengthMaxBytes = 256u * kMiB;
constexpr size_t kE200RecordSocketBufferBytes = 64u * 1024u * 1024u;
constexpr size_t kE200RecordRecvFrames = 2048u;
constexpr size_t kE200RecordSendFrames = 16u;

double remaining_timeout_sec(const std::chrono::steady_clock::time_point& deadline)
{
    const auto now = std::chrono::steady_clock::now();
    if (now >= deadline) {
        return 0.0;
    }
    return std::chrono::duration<double>(deadline - now).count();
}

void throw_if_record_command_failed(uint64_t ack_value, const char* command)
{
    if (ack_value == 0u) {
        return;
    }
    throw std::runtime_error(std::string("E200 IQ record command failed: ") + command);
}

void validate_record_length(uint32_t length_bytes)
{
    if (length_bytes < kE200RecordLengthMinBytes ||
        length_bytes > kE200RecordLengthMaxBytes ||
        (length_bytes % kE200RecordLengthGranularityBytes) != 0u) {
        throw std::invalid_argument(
            "E200 IQ record length must be 4..256 MiB and a multiple of 4 MiB");
    }
}
} // namespace

E200Impl::E200Impl(const std::string port)
    : IqtaxiUdpImpl(port, e200_udp_profile())
{
    zero_copy_xport_params record_buff_args;
    record_buff_args.send_frame_size = 1500 - 20 - 8;
    record_buff_args.recv_frame_size = 1500 - 20 - 8;
    record_buff_args.num_send_frames = kE200RecordSendFrames;
    record_buff_args.num_recv_frames = kE200RecordRecvFrames;
    record_buff_args.send_buff_size = kE200RecordSocketBufferBytes;
    record_buff_args.recv_buff_size = kE200RecordSocketBufferBytes;

    _record_udp = udp_zero_copy::make(
        port, BOOST_STRINGIZE(MICROPHASE_E200_UDP_RECORD_PORT), record_buff_args);
    _record_data_bus = std::make_shared<local_ctrl>(_record_udp, 0x73, 8192);
}

void E200Impl::configure_iq_record(uint32_t length_bytes, uint32_t dma_block_size)
{
    if (length_bytes == 0u || dma_block_size == 0u) {
        throw std::invalid_argument("E200 IQ record length and DMA block size must be non-zero");
    }
    if ((length_bytes & 0x3u) != 0u || (dma_block_size & 0x3u) != 0u) {
        throw std::invalid_argument("E200 IQ record length and DMA block size must be 4-byte aligned");
    }
    validate_record_length(length_bytes);

    auto local_bus = get_local_bus();
    throw_if_record_command_failed(
        local_bus->poke32_ack_value(CUSTOM_SET_RECORD_DMA_BLOCK_SIZE, dma_block_size, 1.0),
        "set record DMA block size");
    throw_if_record_command_failed(
        local_bus->poke32_ack_value(CUSTOM_SET_RECORD_LENGTH_BYTES, length_bytes, 1.0),
        "set record length");
}

void E200Impl::start_iq_record(uint32_t length_bytes)
{
    if ((length_bytes & 0x3u) != 0u) {
        throw std::invalid_argument("E200 IQ record length must be 4-byte aligned");
    }
    if (length_bytes != 0u) {
        validate_record_length(length_bytes);
    }

    throw_if_record_command_failed(
        get_local_bus()->poke32_ack_value(CUSTOM_SET_RECORD_START, length_bytes, 1.0),
        "start record");
}

uint32_t E200Impl::get_iq_record_status()
{
    return get_local_bus()->peek32(CUSTOM_RB_GET_RECORD_STATUS);
}

bool E200Impl::is_iq_record_done()
{
    return (get_iq_record_status() & RECORD_STATUS_DONE) != 0u;
}

uint32_t E200Impl::get_iq_record_transfered_len()
{
    return get_local_bus()->peek32(CUSTOM_RB_GET_RECORD_TRANSFERED_LEN);
}

uint32_t E200Impl::get_iq_record_dma_offset()
{
    return get_local_bus()->peek32(CUSTOM_RB_GET_RECORD_DMA_OFFSET);
}

uint32_t E200Impl::get_iq_record_last_chunk_bytes()
{
    return get_local_bus()->peek32(CUSTOM_RB_GET_RECORD_DMA_LAST_BYTES);
}

size_t E200Impl::read_iq_record_chunk(void* dst, size_t max_bytes, double timeout_sec)
{
    if (!dst) {
        throw std::invalid_argument("E200 IQ record destination buffer is null");
    }
    if (max_bytes == 0u) {
        return 0u;
    }

    auto data_bus = _record_data_bus;
    const uint32_t chunk_bytes = static_cast<uint32_t>(
        data_bus->poke32_ack_value(CUSTOM_SET_RECORD_DMA_READ_NEXT, 0u, timeout_sec));
    if (chunk_bytes == 0u) {
        return 0u;
    }
    if (chunk_bytes == std::numeric_limits<uint32_t>::max()) {
        throw std::runtime_error("E200 IQ record chunk request failed");
    }
    if (chunk_bytes > max_bytes) {
        throw std::runtime_error("E200 IQ record destination buffer is smaller than the next DMA chunk");
    }

    uint8_t* out = static_cast<uint8_t*>(dst);
    size_t copied = 0u;
    const auto deadline =
        std::chrono::steady_clock::now() +
        std::chrono::duration_cast<std::chrono::steady_clock::duration>(
            std::chrono::duration<double>(timeout_sec));

    while (copied < chunk_bytes) {
        const double remaining = remaining_timeout_sec(deadline);
        if (remaining <= 0.0) {
            throw std::runtime_error("E200 IQ record data receive timeout");
        }

        managed_recv_buffer::sptr recv_buffer = data_bus->get_xport()->get_recv_buff(remaining);
        if (!recv_buffer || recv_buffer->size() < kIqPacketHeaderBytes) {
            throw std::runtime_error("E200 IQ record data receive timeout");
        }

        uint32_t hdr_words[4] = {};
        std::memcpy(hdr_words, recv_buffer->cast<const void*>(), sizeof(hdr_words));

        sdr_header_t hdr{};
        data_bus->deserialize_hdr(hdr_words, hdr);
        if (hdr.magic_type != PACKET_TYPE_RX_IQ ||
            hdr.packet_len < kIqPacketHeaderBytes ||
            recv_buffer->size() < kIqPacketHeaderBytes) {
            continue;
        }

        const size_t packet_bytes = std::min<size_t>(hdr.packet_len, recv_buffer->size());
        const size_t payload_bytes = packet_bytes - kIqPacketHeaderBytes;
        const size_t bytes_to_copy = std::min<size_t>(payload_bytes, chunk_bytes - copied);
        if (bytes_to_copy == 0u) {
            continue;
        }

        const uint8_t* payload =
            recv_buffer->cast<const uint8_t*>() + kIqPacketHeaderBytes;
        std::memcpy(out + copied, payload, bytes_to_copy);
        copied += bytes_to_copy;
    }

    return copied;
}

std::vector<uint8_t> E200Impl::read_iq_record_all(double timeout_sec)
{
    const uint32_t length_bytes = get_local_bus()->peek32(CUSTOM_RB_GET_RECORD_LENGTH_BYTES);
    std::vector<uint8_t> data(length_bytes);
    size_t offset = 0u;

    if (length_bytes == 0u) {
        return data;
    }
    if (!is_iq_record_done()) {
        throw std::runtime_error("E200 IQ record is not done yet");
    }

    while (offset < data.size()) {
        const size_t got = read_iq_record_chunk(data.data() + offset,
                                                data.size() - offset,
                                                timeout_sec);
        if (got == 0u) {
            throw std::runtime_error("E200 IQ record ended before the configured length");
        }
        offset += got;
    }

    return data;
}
