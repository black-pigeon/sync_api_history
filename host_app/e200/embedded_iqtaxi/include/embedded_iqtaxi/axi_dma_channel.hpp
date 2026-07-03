#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace embedded_iqtaxi {

constexpr const char* kDefaultEmbeddedIqtaxiDmaNode = "/dev/my-axi-dma-driver_10";
constexpr std::size_t kDefaultDmaBlockBytes = 1u * 1024u * 1024u;
constexpr std::size_t kMaxDmaBlockBytes = 4u * 1024u * 1024u;

struct AxiDmaConfig {
    std::string device = kDefaultEmbeddedIqtaxiDmaNode;
    std::size_t block_bytes = kDefaultDmaBlockBytes;
    unsigned s2mm_buffers = 1;
    unsigned mm2s_buffers = 1;
    double timeout_sec = 1.0;
    bool reset_before_receive = false;
};

class AxiDmaChannel {
public:
    explicit AxiDmaChannel(AxiDmaConfig config = {});
    ~AxiDmaChannel();

    AxiDmaChannel(const AxiDmaChannel&) = delete;
    AxiDmaChannel& operator=(const AxiDmaChannel&) = delete;

    AxiDmaChannel(AxiDmaChannel&& other) noexcept;
    AxiDmaChannel& operator=(AxiDmaChannel&& other) noexcept;

    void open();
    void close() noexcept;
    void reset();
    void dump_regs();

    std::uint8_t* rx_buffer();
    std::uint8_t* tx_buffer();
    const std::uint8_t* rx_buffer() const;
    const std::uint8_t* tx_buffer() const;

    std::size_t block_bytes() const;
    const std::string& device() const;
    bool is_open() const;

    void receive(std::size_t bytes);
    void transmit(std::size_t bytes);

private:
    int ioctl_checked(unsigned long request, int value, const char* name);
    int ioctl_status(unsigned long request, int* value, const char* name);
    void wait_done(unsigned long status_ioctl, const char* name);
    void mmap_buffers();
    void release_mmaps() noexcept;
    void release_driver_memory() noexcept;
    void validate_transfer_size(std::size_t bytes) const;

    AxiDmaConfig config_;
    int fd_ = -1;
    std::uint8_t* rx_buffer_ = nullptr;
    std::uint8_t* tx_buffer_ = nullptr;
    std::size_t rx_len_ = 0;
    std::size_t tx_len_ = 0;
};

} // namespace embedded_iqtaxi
