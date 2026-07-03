#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

#include "embedded_iqtaxi/axi_dma_channel.hpp"
#include "embedded_iqtaxi/control_client.hpp"

namespace embedded_iqtaxi {

constexpr std::uint32_t kDefaultStreamMode = 1u;
constexpr std::uint32_t kDefaultDmaMode = 1u;
constexpr std::uint32_t kDefaultChannelEnable = 1u;
constexpr std::uint32_t kDefaultRxGainDb = 20u;
constexpr std::uint32_t kDefaultSampleRateHz = 15360000u;
constexpr std::uint64_t kDefaultRxLoHz = 2400000000ull;
constexpr std::size_t kIqtaxiDmaHeaderBytes = 16u;

struct DeviceConfig {
    std::string ctrl_host = kDefaultControlHost;
    std::uint16_t ctrl_port = kDefaultControlPort;
    double ctrl_timeout_sec = 25.0;
    AxiDmaConfig dma;
    bool keep_dma_mode = false;
};

struct RxConfig {
    std::uint32_t sample_rate_hz = kDefaultSampleRateHz;
    std::uint64_t rx_lo_hz = kDefaultRxLoHz;
    std::uint32_t rx_gain_db = kDefaultRxGainDb;
    std::uint32_t agc_mode = 0u;
    std::uint32_t channel_enable = kDefaultChannelEnable;
    std::uint32_t dma_mode = kDefaultDmaMode;
    std::uint32_t rx_mode = kDefaultStreamMode;
    bool config_rf = true;
};

class EmbeddedIqtaxiDevice {
public:
    explicit EmbeddedIqtaxiDevice(DeviceConfig config = {});
    ~EmbeddedIqtaxiDevice();

    EmbeddedIqtaxiDevice(const EmbeddedIqtaxiDevice&) = delete;
    EmbeddedIqtaxiDevice& operator=(const EmbeddedIqtaxiDevice&) = delete;

    void open();
    void close() noexcept;
    bool is_open() const;

    void configure_rx(const RxConfig& config);
    void start_rx();
    void stop_rx() noexcept;
    void quiesce_rx() noexcept;
    const std::uint8_t* recv_rx_block(std::size_t bytes);
    void dump_dma_regs();

    std::size_t block_bytes() const;
    const std::string& dma_device() const;
    const DeviceConfig& config() const;
    const RxConfig& rx_config() const;

private:
    void require_open() const;

    DeviceConfig config_;
    RxConfig rx_config_;
    ControlClient ctrl_;
    AxiDmaChannel dma_;
    bool opened_ = false;
    bool rx_configured_ = false;
    bool rx_started_ = false;
};

std::size_t iqtaxi_payload_bytes(std::size_t dma_block_bytes);
std::uint32_t iqtaxi_payload_samples(std::size_t dma_block_bytes);

} // namespace embedded_iqtaxi
