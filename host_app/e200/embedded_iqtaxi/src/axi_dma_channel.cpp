#include "embedded_iqtaxi/axi_dma_channel.hpp"

#include <cerrno>
#include <cstring>
#include <stdexcept>
#include <string>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/time.h>
#include <unistd.h>
#include <fcntl.h>

#include "my-axi-dma-driver.h"

namespace embedded_iqtaxi {
namespace {

double timeval_to_sec(const timeval& value)
{
    return static_cast<double>(value.tv_sec) + static_cast<double>(value.tv_usec) / 1000000.0;
}

std::string errno_message(const std::string& prefix)
{
    return prefix + ": " + std::strerror(errno);
}

} // namespace

AxiDmaChannel::AxiDmaChannel(AxiDmaConfig config)
    : config_(std::move(config))
{
}

AxiDmaChannel::~AxiDmaChannel()
{
    close();
}

AxiDmaChannel::AxiDmaChannel(AxiDmaChannel&& other) noexcept
{
    *this = std::move(other);
}

AxiDmaChannel& AxiDmaChannel::operator=(AxiDmaChannel&& other) noexcept
{
    if (this == &other)
        return *this;

    close();
    config_ = std::move(other.config_);
    fd_ = other.fd_;
    rx_buffer_ = other.rx_buffer_;
    tx_buffer_ = other.tx_buffer_;
    rx_len_ = other.rx_len_;
    tx_len_ = other.tx_len_;

    other.fd_ = -1;
    other.rx_buffer_ = nullptr;
    other.tx_buffer_ = nullptr;
    other.rx_len_ = 0;
    other.tx_len_ = 0;
    return *this;
}

void AxiDmaChannel::open()
{
    if (fd_ >= 0)
        return;

    if (config_.block_bytes == 0 || config_.block_bytes > kMaxDmaBlockBytes)
        throw std::runtime_error("invalid DMA block size");
    if (config_.s2mm_buffers == 0 || config_.mm2s_buffers == 0)
        throw std::runtime_error("DMA buffer count must be non-zero");

    fd_ = ::open(config_.device.c_str(), O_RDWR);
    if (fd_ < 0)
        throw std::runtime_error(errno_message("open " + config_.device));

    try {
        reset();
        ioctl_checked(IOCTL_MY_DMA_SET_S2MM_TRANSFER_BLOCK_SIZE,
                      static_cast<int>(config_.block_bytes),
                      "IOCTL_MY_DMA_SET_S2MM_TRANSFER_BLOCK_SIZE");
        ioctl_checked(IOCTL_MY_DMA_SET_MM2S_TRANSFER_BLOCK_SIZE,
                      static_cast<int>(config_.block_bytes),
                      "IOCTL_MY_DMA_SET_MM2S_TRANSFER_BLOCK_SIZE");
        ioctl_checked(IOCTL_MY_DMA_SET_NUMBER_OF_BUFFERS_S2MM,
                      static_cast<int>(config_.s2mm_buffers),
                      "IOCTL_MY_DMA_SET_NUMBER_OF_BUFFERS_S2MM");
        ioctl_checked(IOCTL_MY_DMA_SET_NUMBER_OF_BUFFERS_MM2S,
                      static_cast<int>(config_.mm2s_buffers),
                      "IOCTL_MY_DMA_SET_NUMBER_OF_BUFFERS_MM2S");
        ioctl_checked(IOCTL_MY_DMA_ALLOCATE_COHERENT_MEMORY, 1,
                      "IOCTL_MY_DMA_ALLOCATE_COHERENT_MEMORY");
        mmap_buffers();
        reset();
        ioctl_checked(IOCTL_MY_DMA_SET_NUMBER_OF_BLOCKS_TO_S2MM, 1,
                      "IOCTL_MY_DMA_SET_NUMBER_OF_BLOCKS_TO_S2MM");
        ioctl_checked(IOCTL_MY_DMA_SET_NUMBER_OF_BLOCKS_TO_MM2S, 1,
                      "IOCTL_MY_DMA_SET_NUMBER_OF_BLOCKS_TO_MM2S");
    } catch (...) {
        close();
        throw;
    }
}

void AxiDmaChannel::close() noexcept
{
    release_mmaps();
    release_driver_memory();
    if (fd_ >= 0) {
        ::close(fd_);
        fd_ = -1;
    }
}

void AxiDmaChannel::reset()
{
    ioctl_checked(IOCTL_MY_DMA_RESET, 1, "IOCTL_MY_DMA_RESET");
}

void AxiDmaChannel::dump_regs()
{
    ioctl_checked(IOCTL_MY_DMA_DUMP_REGS, 1, "IOCTL_MY_DMA_DUMP_REGS");
}

std::uint8_t* AxiDmaChannel::rx_buffer()
{
    return rx_buffer_;
}

std::uint8_t* AxiDmaChannel::tx_buffer()
{
    return tx_buffer_;
}

const std::uint8_t* AxiDmaChannel::rx_buffer() const
{
    return rx_buffer_;
}

const std::uint8_t* AxiDmaChannel::tx_buffer() const
{
    return tx_buffer_;
}

std::size_t AxiDmaChannel::block_bytes() const
{
    return config_.block_bytes;
}

const std::string& AxiDmaChannel::device() const
{
    return config_.device;
}

bool AxiDmaChannel::is_open() const
{
    return fd_ >= 0;
}

void AxiDmaChannel::receive(std::size_t bytes)
{
    validate_transfer_size(bytes);
    if (config_.reset_before_receive) {
        reset();
        ioctl_checked(IOCTL_MY_DMA_SET_NUMBER_OF_BLOCKS_TO_S2MM, 1,
                      "IOCTL_MY_DMA_SET_NUMBER_OF_BLOCKS_TO_S2MM");
        ioctl_checked(IOCTL_MY_DMA_SET_NUMBER_OF_BLOCKS_TO_MM2S, 1,
                      "IOCTL_MY_DMA_SET_NUMBER_OF_BLOCKS_TO_MM2S");
        rx_len_ = config_.block_bytes;
        tx_len_ = config_.block_bytes;
    }
    if (bytes != rx_len_) {
        ioctl_checked(IOCTL_MY_DMA_SET_S2MM_TRANSFER_BLOCK_SIZE,
                      static_cast<int>(bytes),
                      "IOCTL_MY_DMA_SET_S2MM_TRANSFER_BLOCK_SIZE");
        rx_len_ = bytes;
    }
    ioctl_checked(IOCTL_MY_DMA_START_S2MM, 1, "IOCTL_MY_DMA_START_S2MM");
    wait_done(IOCTL_MY_DMA_GET_S2MM_STATUS, "IOCTL_MY_DMA_GET_S2MM_STATUS");
}

void AxiDmaChannel::transmit(std::size_t bytes)
{
    validate_transfer_size(bytes);
    if (bytes != tx_len_) {
        ioctl_checked(IOCTL_MY_DMA_SET_MM2S_TRANSFER_BLOCK_SIZE,
                      static_cast<int>(bytes),
                      "IOCTL_MY_DMA_SET_MM2S_TRANSFER_BLOCK_SIZE");
        tx_len_ = bytes;
    }
    ioctl_checked(IOCTL_MY_DMA_START_MM2S, 1, "IOCTL_MY_DMA_START_MM2S");
    wait_done(IOCTL_MY_DMA_GET_MM2S_STATUS, "IOCTL_MY_DMA_GET_MM2S_STATUS");
}

int AxiDmaChannel::ioctl_checked(unsigned long request, int value, const char* name)
{
    if (fd_ < 0)
        throw std::runtime_error("DMA device is not open");
    const int rc = ::ioctl(fd_, request, value);
    if (rc < 0)
        throw std::runtime_error(errno_message(name));
    return rc;
}

int AxiDmaChannel::ioctl_status(unsigned long request, int* value, const char* name)
{
    if (fd_ < 0)
        throw std::runtime_error("DMA device is not open");
    const int rc = ::ioctl(fd_, request, value);
    if (rc < 0)
        throw std::runtime_error(errno_message(name));
    return rc;
}

void AxiDmaChannel::wait_done(unsigned long status_ioctl, const char* name)
{
    timeval start {};
    timeval now {};
    int busy = 0;

    gettimeofday(&start, nullptr);
    do {
        ioctl_status(status_ioctl, &busy, name);
        gettimeofday(&now, nullptr);
        if (timeval_to_sec(now) - timeval_to_sec(start) > config_.timeout_sec)
            throw std::runtime_error(std::string(name) + " timeout");
    } while (busy);
}

void AxiDmaChannel::mmap_buffers()
{
    ioctl_checked(IOCTL_MY_DMA_SET_S2MM_MMAP, 1, "IOCTL_MY_DMA_SET_S2MM_MMAP");
    ioctl_checked(IOCLT_MY_DMA_SET_BUFFER_NO_MMAP, 0, "IOCLT_MY_DMA_SET_BUFFER_NO_MMAP");
    rx_buffer_ = static_cast<std::uint8_t*>(
        ::mmap(nullptr, config_.block_bytes, PROT_READ | PROT_WRITE, MAP_SHARED, fd_, 0));
    ioctl_checked(IOCTL_MY_DMA_SET_S2MM_MMAP, 0, "IOCTL_MY_DMA_SET_S2MM_MMAP");
    if (rx_buffer_ == MAP_FAILED) {
        rx_buffer_ = nullptr;
        throw std::runtime_error(errno_message("mmap S2MM buffer"));
    }

    ioctl_checked(IOCTL_MY_DMA_SET_MM2S_MMAP, 1, "IOCTL_MY_DMA_SET_MM2S_MMAP");
    ioctl_checked(IOCLT_MY_DMA_SET_BUFFER_NO_MMAP, 0, "IOCLT_MY_DMA_SET_BUFFER_NO_MMAP");
    tx_buffer_ = static_cast<std::uint8_t*>(
        ::mmap(nullptr, config_.block_bytes, PROT_READ | PROT_WRITE, MAP_SHARED, fd_, 0));
    ioctl_checked(IOCTL_MY_DMA_SET_MM2S_MMAP, 0, "IOCTL_MY_DMA_SET_MM2S_MMAP");
    if (tx_buffer_ == MAP_FAILED) {
        tx_buffer_ = nullptr;
        throw std::runtime_error(errno_message("mmap MM2S buffer"));
    }

    rx_len_ = config_.block_bytes;
    tx_len_ = config_.block_bytes;
}

void AxiDmaChannel::release_mmaps() noexcept
{
    if (rx_buffer_) {
        ::munmap(rx_buffer_, config_.block_bytes);
        rx_buffer_ = nullptr;
    }
    if (tx_buffer_) {
        ::munmap(tx_buffer_, config_.block_bytes);
        tx_buffer_ = nullptr;
    }
}

void AxiDmaChannel::release_driver_memory() noexcept
{
    if (fd_ >= 0)
        (void)::ioctl(fd_, IOCTL_MY_DMA_RELEASE_COHERENT_MEMORY, 1);
}

void AxiDmaChannel::validate_transfer_size(std::size_t bytes) const
{
    if (fd_ < 0)
        throw std::runtime_error("DMA device is not open");
    if (bytes == 0 || bytes > config_.block_bytes)
        throw std::runtime_error("invalid DMA transfer size");
}

} // namespace embedded_iqtaxi
