#include "embedded_iqtaxi/device.hpp"

#include <limits>
#include <stdexcept>
#include <utility>

#include "e100_manager.h"

namespace embedded_iqtaxi {
namespace {

std::uint32_t checked_u32(std::size_t value, const char* name)
{
    if (value > std::numeric_limits<std::uint32_t>::max())
        throw std::runtime_error(std::string(name) + " is too large");
    return static_cast<std::uint32_t>(value);
}

} // namespace

std::size_t iqtaxi_payload_bytes(std::size_t dma_block_bytes)
{
    if (dma_block_bytes <= kIqtaxiDmaHeaderBytes)
        throw std::runtime_error("DMA block is too small for an IQTAXI packet");
    return dma_block_bytes - kIqtaxiDmaHeaderBytes;
}

std::uint32_t iqtaxi_payload_samples(std::size_t dma_block_bytes)
{
    const std::size_t payload_bytes = iqtaxi_payload_bytes(dma_block_bytes);
    if ((payload_bytes % 4u) != 0u)
        throw std::runtime_error("IQTAXI payload must be 4-byte aligned");
    return checked_u32(payload_bytes / 4u, "IQTAXI payload samples");
}

EmbeddedIqtaxiDevice::EmbeddedIqtaxiDevice(DeviceConfig config)
    : config_(std::move(config))
    , ctrl_(config_.ctrl_host, config_.ctrl_port, config_.ctrl_timeout_sec)
    , dma_(config_.dma)
{
}

EmbeddedIqtaxiDevice::~EmbeddedIqtaxiDevice()
{
    close();
}

void EmbeddedIqtaxiDevice::open()
{
    if (opened_)
        return;
    ctrl_.open();
    quiesce_rx();
    dma_.open();
    opened_ = true;
}

void EmbeddedIqtaxiDevice::close() noexcept
{
    if (opened_)
        stop_rx();
    dma_.close();
    ctrl_.close();
    opened_ = false;
    rx_configured_ = false;
    rx_started_ = false;
}

bool EmbeddedIqtaxiDevice::is_open() const
{
    return opened_;
}

void EmbeddedIqtaxiDevice::configure_rx(const RxConfig& config)
{
    require_open();
    rx_config_ = config;

    const std::uint32_t payload_bytes =
        checked_u32(iqtaxi_payload_bytes(config_.dma.block_bytes), "IQTAXI payload bytes");
    const std::uint32_t payload_samples = iqtaxi_payload_samples(config_.dma.block_bytes);

    ctrl_.poke32(CUSTOM_SET_STOP_RX, 1u);
    ctrl_.poke32(CUSTOM_SET_RX_MODE_EXIT, 1u);
    ctrl_.poke32(CUSTOM_SET_DMA_MODE, rx_config_.dma_mode);
    ctrl_.poke32(CUSTOM_SET_CHANNEL_ENABLE_ADDR, rx_config_.channel_enable);
    ctrl_.poke32(CUSTOM_SET_RX_SAMPLE_NUMS_ADDR, payload_samples);
    ctrl_.poke32(CUSTOM_SET_RX_MAX_PACKET_BYTES, payload_bytes);

    if (rx_config_.config_rf) {
        ctrl_.poke32(CUSTOM_SET_SAMPLE_RATE_DY, rx_config_.sample_rate_hz);
        ctrl_.poke64(CUSTOM_SET_RX_CH1_LO_FREQ_ADDR, rx_config_.rx_lo_hz);
        if (rx_config_.agc_mode != 0u)
            ctrl_.poke32(CUSTOM_SET_RX_CH1_AGC_MODE_ADDR, rx_config_.agc_mode);
        else
            ctrl_.poke32(CUSTOM_SET_RX_CH1_GAIN_ADDR, rx_config_.rx_gain_db);
    }

    ctrl_.poke32(CUSTOM_SET_RX_MODE, rx_config_.rx_mode);
    rx_configured_ = true;
    rx_started_ = false;
}

void EmbeddedIqtaxiDevice::start_rx()
{
    require_open();
    if (!rx_configured_)
        configure_rx(rx_config_);
    ctrl_.poke32(CUSTOM_SET_START_RX, 1u);
    rx_started_ = true;
}

void EmbeddedIqtaxiDevice::stop_rx() noexcept
{
    try {
        ctrl_.poke32(CUSTOM_SET_STOP_RX, 1u);
        ctrl_.poke32(CUSTOM_SET_RX_MODE_EXIT, 1u);
        if (!config_.keep_dma_mode)
            ctrl_.poke32(CUSTOM_SET_DMA_MODE, 0u);
    } catch (...) {
    }
    rx_started_ = false;
}

void EmbeddedIqtaxiDevice::quiesce_rx() noexcept
{
    try {
        ctrl_.poke32(CUSTOM_SET_STOP_RX, 1u);
        ctrl_.poke32(CUSTOM_SET_RX_MODE_EXIT, 1u);
        ctrl_.poke32(CUSTOM_SET_DMA_MODE, rx_config_.dma_mode);
    } catch (...) {
    }
    rx_started_ = false;
}

const std::uint8_t* EmbeddedIqtaxiDevice::recv_rx_block(std::size_t bytes)
{
    require_open();
    if (!rx_started_)
        throw std::runtime_error("RX stream is not started");
    dma_.receive(bytes);
    return dma_.rx_buffer();
}

void EmbeddedIqtaxiDevice::dump_dma_regs()
{
    require_open();
    dma_.dump_regs();
}

std::size_t EmbeddedIqtaxiDevice::block_bytes() const
{
    return config_.dma.block_bytes;
}

const std::string& EmbeddedIqtaxiDevice::dma_device() const
{
    return config_.dma.device;
}

const DeviceConfig& EmbeddedIqtaxiDevice::config() const
{
    return config_;
}

const RxConfig& EmbeddedIqtaxiDevice::rx_config() const
{
    return rx_config_;
}

void EmbeddedIqtaxiDevice::require_open() const
{
    if (!opened_)
        throw std::runtime_error("embedded IQTAXI device is not open");
}

} // namespace embedded_iqtaxi
