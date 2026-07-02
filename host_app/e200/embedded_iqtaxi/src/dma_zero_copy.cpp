#include "embedded_iqtaxi/dma_zero_copy.hpp"

#include <algorithm>
#include <stdexcept>

namespace embedded_iqtaxi {
namespace {

class DmaManagedRecvBuffer : public sdr::core::managed_recv_buffer {
public:
    explicit DmaManagedRecvBuffer(AxiDmaChannel& channel)
        : channel_(channel)
    {
    }

    void release() override
    {
        claimer_.release();
    }

    sptr get_new(double timeout, std::size_t bytes)
    {
        if (!claimer_.claim_with_wait(timeout))
            return {};

        try {
            channel_.receive(bytes);
            return make(this, channel_.rx_buffer(), bytes);
        } catch (...) {
            claimer_.release();
            throw;
        }
    }

private:
    AxiDmaChannel& channel_;
    sdr::core::simple_claimer claimer_;
};

class DmaManagedSendBuffer : public sdr::core::managed_send_buffer {
public:
    explicit DmaManagedSendBuffer(AxiDmaChannel& channel)
        : channel_(channel)
    {
    }

    void release() override
    {
        try {
            if (size() > 0)
                channel_.transmit(size());
        } catch (...) {
        }
        claimer_.release();
    }

    sptr get_new(double timeout, std::size_t capacity)
    {
        if (!claimer_.claim_with_wait(timeout))
            return {};
        return make(this, channel_.tx_buffer(), capacity);
    }

private:
    AxiDmaChannel& channel_;
    sdr::core::simple_claimer claimer_;
};

class DmaZeroCopyImpl : public DmaZeroCopy {
public:
    explicit DmaZeroCopyImpl(DmaZeroCopyConfig config)
        : config_(std::move(config))
        , channel_(AxiDmaConfig{
              config_.device,
              config_.block_bytes,
              1,
              1,
          })
        , recv_buffer_(channel_)
        , send_buffer_(channel_)
    {
        channel_.open();
    }

    sdr::core::managed_recv_buffer::sptr get_recv_buff(double timeout) override
    {
        return recv_buffer_.get_new(timeout, config_.block_bytes);
    }

    std::size_t get_num_recv_frames() const override
    {
        return 1;
    }

    std::size_t get_recv_frame_size() const override
    {
        return config_.block_bytes;
    }

    sdr::core::managed_send_buffer::sptr get_send_buff(double timeout, std::uint32_t len) override
    {
        const std::size_t capacity = len == 0 ? config_.block_bytes
                                              : std::min<std::size_t>(len, config_.block_bytes);
        return send_buffer_.get_new(timeout, capacity);
    }

    std::size_t get_num_send_frames() const override
    {
        return 1;
    }

    std::size_t get_send_frame_size() const override
    {
        return config_.block_bytes;
    }

    const std::string& device() const override
    {
        return config_.device;
    }

    std::size_t block_bytes() const override
    {
        return config_.block_bytes;
    }

private:
    DmaZeroCopyConfig config_;
    AxiDmaChannel channel_;
    DmaManagedRecvBuffer recv_buffer_;
    DmaManagedSendBuffer send_buffer_;
};

} // namespace

DmaZeroCopy::sptr DmaZeroCopy::make(DmaZeroCopyConfig config)
{
    if (config.block_bytes == 0 || config.block_bytes > kMaxDmaBlockBytes)
        throw std::runtime_error("invalid DMA zero-copy block size");
    return std::make_shared<DmaZeroCopyImpl>(std::move(config));
}

} // namespace embedded_iqtaxi
