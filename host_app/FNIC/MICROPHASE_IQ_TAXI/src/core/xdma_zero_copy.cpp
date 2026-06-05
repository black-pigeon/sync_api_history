#include "include/sdr/core/xdma_zero_copy.hpp"

#include <algorithm>
#include <cerrno>
#include <cstdint>
#include <chrono>
#include <cstring>
#include <fcntl.h>
#include <poll.h>
#include <stdexcept>
#include <system_error>
#include <unistd.h>
#include <vector>

using namespace sdr;
using namespace sdr::core;

namespace {
constexpr size_t kXdmaAlignment = 4096u;
constexpr size_t kXdmaCharXferBytesMax = 255u * 4096u;
constexpr size_t kDefaultPacketBytes = 17024u;

size_t align_up(size_t value, size_t align)
{
    return ((value + align - 1) / align) * align;
}

ssize_t read_retry(int fd, void* buf, size_t len)
{
    ssize_t rc;
    do {
        rc = ::read(fd, buf, len);
    } while (rc < 0 && errno == EINTR);
    return rc;
}

ssize_t write_retry(int fd, const void* buf, size_t len)
{
    size_t total = 0;
    const uint8_t* p = static_cast<const uint8_t*>(buf);
    while (total < len) {
        ssize_t rc = ::write(fd, p + total, len - total);
        if (rc < 0) {
            if (errno == EINTR)
                continue;
            return rc;
        }
        total += static_cast<size_t>(rc);
    }
    return static_cast<ssize_t>(total);
}

struct xdma_header
{
    uint16_t magic_type;
    uint16_t seq;
    uint8_t sid;
    uint32_t length;
};

uint64_t load_le64(const uint8_t* p)
{
    return ((uint64_t)p[0]) |
           ((uint64_t)p[1] << 8) |
           ((uint64_t)p[2] << 16) |
           ((uint64_t)p[3] << 24) |
           ((uint64_t)p[4] << 32) |
           ((uint64_t)p[5] << 40) |
           ((uint64_t)p[6] << 48) |
           ((uint64_t)p[7] << 56);
}

xdma_header parse_header(const uint8_t* p)
{
    const uint64_t raw = load_le64(p);
    xdma_header h;
    h.length = raw & 0x00ffffffu;
    h.sid = (raw >> 24) & 0xffu;
    h.seq = (raw >> 32) & 0xffffu;
    h.magic_type = (raw >> 48) & 0xffffu;
    return h;
}

bool header_is_valid(const xdma_header& h, size_t max_packet_bytes)
{
    if (h.length < 16u)
        return false;
    if (h.length > max_packet_bytes)
        return false;
    switch (h.magic_type) {
    case 0x5501u:
    case 0x5502u:
    case 0x5503u:
    case 0x5504u:
    case 0x5505u:
        return true;
    default:
        return false;
    }
}

bool wait_fd_readable(int fd, double timeout_sec)
{
    if (timeout_sec < 0.0)
        timeout_sec = 0.0;

    const int timeout_ms = static_cast<int>(timeout_sec * 1000.0);
    struct pollfd pfd {};
    pfd.fd = fd;
    pfd.events = POLLIN;

    for (;;) {
        const int rc = ::poll(&pfd, 1, timeout_ms);
        if (rc > 0)
            return true;
        if (rc == 0)
            return false;
        if (errno != EINTR)
            return false;
    }
}

class xdma_zero_copy_mrb : public managed_recv_buffer
{
public:
    xdma_zero_copy_mrb(void* mem, int fd, size_t packet_bytes, size_t packet_stride)
        : _mem(mem)
        , _fd(fd)
        , _packet_bytes(packet_bytes)
        , _packet_stride(packet_stride)
    {
    }

    void release(void) override
    {
        _claimer.release();
    }

    sptr get_new(double timeout, size_t& index)
    {
        if (!_claimer.claim_with_wait(timeout))
            return sptr();

        index++;
        if (!wait_fd_readable(_fd, timeout)) {
            _claimer.release();
            return sptr();
        }

        const ssize_t rc = read_retry(_fd, _mem, _packet_stride);
        if (rc < 0) {
            _claimer.release();
            return sptr();
        }

        const size_t total = static_cast<size_t>(rc);
        if (total < 16u) {
            _claimer.release();
            return sptr();
        }

        const xdma_header h = parse_header(static_cast<const uint8_t*>(_mem));
        if (!header_is_valid(h, _packet_bytes) || h.length > total) {
            _claimer.release();
            return sptr();
        }

        return make(this, _mem, h.length);
    }

private:
    void* _mem;
    int _fd;
    size_t _packet_bytes;
    size_t _packet_stride;
    simple_claimer _claimer;
};

class xdma_zero_copy_msb : public managed_send_buffer
{
public:
    xdma_zero_copy_msb(void* mem, int fd, size_t frame_size)
        : _mem(mem)
        , _fd(fd)
        , _frame_size(frame_size)
    {
    }

    void release(void) override
    {
        if (size() > 0) {
            const ssize_t rc = write_retry(_fd, _mem, size());
            (void)rc;
        }
        _claimer.release();
    }

    sptr get_new(double timeout, size_t& index)
    {
        if (!_claimer.claim_with_wait(timeout))
            return sptr();
        index++;
        return make(this, _mem, _frame_size);
    }

private:
    void* _mem;
    int _fd;
    size_t _frame_size;
    simple_claimer _claimer;
};

class xdma_zero_copy_impl : public xdma_zero_copy
{
public:
    xdma_zero_copy_impl(const xdma_zero_copy_params& xdma_params,
            const zero_copy_xport_params& xport_params)
        : _recv_device(resolve_recv_device(xdma_params))
        , _send_device(resolve_send_device(xdma_params))
        , _packet_bytes(xdma_params.packet_bytes ? xdma_params.packet_bytes : kDefaultPacketBytes)
        , _packet_stride(xdma_params.packet_stride ? xdma_params.packet_stride
                                                   : align_up(_packet_bytes, kXdmaAlignment))
        , _compact_strided_packets(xdma_params.compact_strided_packets)
        , _eop_flush(xdma_params.eop_flush)
        , _recv_frame_size(std::max(xport_params.recv_frame_size ? xport_params.recv_frame_size : _packet_stride,
                                    _packet_stride))
        , _send_frame_size(xport_params.send_frame_size ? xport_params.send_frame_size : _packet_bytes)
        , _num_recv_frames(xport_params.num_recv_frames ? xport_params.num_recv_frames : 16u)
        , _num_send_frames(xport_params.num_send_frames ? xport_params.num_send_frames : 16u)
        , _can_recv(!_recv_device.empty())
        , _can_send(!_send_device.empty())
        , _recv_buffer_pool(_can_recv ? buffer_pool::make(_num_recv_frames, _recv_frame_size, kXdmaAlignment) : nullptr)
        , _send_buffer_pool(_can_send ? buffer_pool::make(_num_send_frames, _send_frame_size, kXdmaAlignment) : nullptr)
        , _next_recv_buff_index(0)
        , _next_send_buff_index(0)
    {
        const int rd_flags = O_RDONLY;
        const int wr_flags = O_WRONLY;

        if (_can_recv) {
            _recv_fd = ::open(_recv_device.c_str(), rd_flags);
            if (_recv_fd < 0) {
                throw std::runtime_error("failed to open XDMA recv device: " + _recv_device + ": " +
                                         std::strerror(errno));
            }
        }

        if (_can_send) {
            _send_fd = ::open(_send_device.c_str(), wr_flags);
            if (_send_fd < 0) {
                if (_recv_fd >= 0)
                    ::close(_recv_fd);
                throw std::runtime_error("failed to open XDMA send device: " + _send_device + ": " +
                                         std::strerror(errno));
            }
        }

        if (_can_recv) {
            for (size_t i = 0; i < _num_recv_frames; ++i) {
                _mrb_pool.push_back(std::make_shared<xdma_zero_copy_mrb>(
                    _recv_buffer_pool->at(i), _recv_fd, _packet_bytes, _packet_stride));
            }
        }

        if (_can_send) {
            for (size_t i = 0; i < _num_send_frames; ++i) {
                _msb_pool.push_back(std::make_shared<xdma_zero_copy_msb>(
                    _send_buffer_pool->at(i), _send_fd, _send_frame_size));
            }
        }
    }

    ~xdma_zero_copy_impl() override
    {
        if (_recv_fd >= 0) {
            ::close(_recv_fd);
            _recv_fd = -1;
        }
        if (_send_fd >= 0) {
            ::close(_send_fd);
            _send_fd = -1;
        }
    }

    managed_recv_buffer::sptr get_recv_buff(double timeout) override
    {
        if (!_can_recv)
            return managed_recv_buffer::sptr();
        if (_next_recv_buff_index == _num_recv_frames)
            _next_recv_buff_index = 0;
        return _mrb_pool[_next_recv_buff_index]->get_new(timeout, _next_recv_buff_index);
    }

    size_t get_num_recv_frames(void) const override
    {
        return _num_recv_frames;
    }

    size_t get_recv_frame_size(void) const override
    {
        return _recv_frame_size;
    }

    managed_send_buffer::sptr get_send_buff(double timeout, uint32_t len) override
    {
        if (!_can_send)
            return managed_send_buffer::sptr();
        if (_next_send_buff_index == _num_send_frames)
            _next_send_buff_index = 0;
        (void)len;
        return _msb_pool[_next_send_buff_index]->get_new(timeout, _next_send_buff_index);
    }

    size_t get_num_send_frames(void) const override
    {
        return _num_send_frames;
    }

    size_t get_send_frame_size(void) const override
    {
        return _send_frame_size;
    }

    std::string get_device(void) const override
    {
        return _recv_device + "|" + _send_device;
    }

    size_t get_packet_bytes(void) const override
    {
        return _packet_bytes;
    }

    size_t get_packet_stride(void) const override
    {
        return _packet_stride;
    }

private:
    static std::string resolve_recv_device(const xdma_zero_copy_params& params)
    {
        if (!params.recv_device.empty())
            return params.recv_device;
        if (params.recv_device.empty() && params.send_device.empty())
            return params.device;
        return std::string();
    }

    static std::string resolve_send_device(const xdma_zero_copy_params& params)
    {
        if (!params.send_device.empty())
            return params.send_device;
        if (params.recv_device.empty() && params.send_device.empty())
            return params.device;
        return std::string();
    }

    std::string _recv_device;
    std::string _send_device;
    size_t _packet_bytes;
    size_t _packet_stride;
    bool _compact_strided_packets;
    bool _eop_flush;
    const size_t _recv_frame_size;
    const size_t _send_frame_size;
    const size_t _num_recv_frames;
    const size_t _num_send_frames;
    bool _can_recv;
    bool _can_send;
    int _recv_fd = -1;
    int _send_fd = -1;
    buffer_pool::sptr _recv_buffer_pool;
    buffer_pool::sptr _send_buffer_pool;
    std::vector<std::shared_ptr<xdma_zero_copy_msb>> _msb_pool;
    std::vector<std::shared_ptr<xdma_zero_copy_mrb>> _mrb_pool;
    size_t _next_recv_buff_index;
    size_t _next_send_buff_index;
};

} // namespace

xdma_zero_copy::sptr xdma_zero_copy::make(const std::string& device,
        const zero_copy_xport_params& default_buff_args)
{
    xdma_zero_copy_params params;
    params.device = device;
    return make(params, default_buff_args);
}

xdma_zero_copy::sptr xdma_zero_copy::make(const xdma_zero_copy_params& xdma_params,
        const zero_copy_xport_params& default_buff_args)
{
    zero_copy_xport_params xport_params = default_buff_args;
    if (xport_params.num_recv_frames == 0)
        xport_params.num_recv_frames = 16u;
    if (xport_params.num_send_frames == 0)
        xport_params.num_send_frames = 16u;
    if (xport_params.recv_frame_size == 0)
        xport_params.recv_frame_size = xdma_params.packet_stride ? xdma_params.packet_stride : align_up(kDefaultPacketBytes, kXdmaAlignment);
    if (xport_params.send_frame_size == 0)
        xport_params.send_frame_size = xdma_params.packet_bytes ? xdma_params.packet_bytes : kDefaultPacketBytes;

    return std::make_shared<xdma_zero_copy_impl>(xdma_params, xport_params);
}
