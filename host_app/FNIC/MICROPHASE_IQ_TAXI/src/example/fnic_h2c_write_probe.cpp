#include "../driver/M300/m300_xdma_protocol.hpp"

#include <cerrno>
#include <cstdint>
#include <cstring>
#include <fcntl.h>
#include <iostream>
#include <stdexcept>
#include <string>
#include <unistd.h>

using namespace sdr::driver;

namespace {

void write_or_throw(int fd, const void* data, size_t bytes)
{
    const uint8_t* p = static_cast<const uint8_t*>(data);
    size_t done = 0;
    while (done < bytes) {
        const ssize_t rc = ::write(fd, p + done, bytes - done);
        if (rc < 0) {
            throw std::runtime_error("write failed: errno=" + std::to_string(errno) +
                                     " (" + std::strerror(errno) + ")");
        }
        if (rc == 0) {
            throw std::runtime_error("write returned 0");
        }
        done += static_cast<size_t>(rc);
        std::cout << "write rc=" << rc << " total=" << done << "\n";
    }
}

void read_or_throw(int fd, void* data, size_t bytes)
{
    uint8_t* p = static_cast<uint8_t*>(data);
    size_t done = 0;
    while (done < bytes) {
        const ssize_t rc = ::read(fd, p + done, bytes - done);
        if (rc < 0) {
            throw std::runtime_error("read failed: errno=" + std::to_string(errno) +
                                     " (" + std::strerror(errno) + ")");
        }
        if (rc == 0) {
            throw std::runtime_error("read returned 0");
        }
        done += static_cast<size_t>(rc);
        std::cout << "read rc=" << rc << " total=" << done << "\n";
    }
}

}

int main(int argc, char** argv)
{
    std::string dev = "/dev/xdma0_h2c_0";
    std::string resp_dev = "/dev/xdma0_c2h_0";
    size_t write_bytes = M300_CTRL_BYTES;
    bool read_response = true;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--dev" && i + 1 < argc) {
            dev = argv[++i];
        } else if (arg == "--resp-dev" && i + 1 < argc) {
            resp_dev = argv[++i];
        } else if (arg == "--bytes" && i + 1 < argc) {
            write_bytes = static_cast<size_t>(std::stoull(argv[++i]));
        } else if (arg == "--no-read-response") {
            read_response = false;
        } else if (arg == "--help") {
            std::cout << "Usage: fnic_h2c_write_probe [--dev /dev/xdma0_h2c_0] "
                         "[--resp-dev /dev/xdma0_c2h_0] [--bytes 32|4096] "
                         "[--no-read-response]\n";
            return 0;
        }
    }

    void* mem = nullptr;
    if (::posix_memalign(&mem, 4096, write_bytes) != 0 || !mem) {
        std::cerr << "posix_memalign failed\n";
        return 1;
    }
    std::memset(mem, 0, write_bytes);

    uint8_t* p = static_cast<uint8_t*>(mem);
    m300_ctrl_packet pkt;
    pkt.hdr.magic_type = M300_MAGIC_CTRL;
    pkt.hdr.seq = 0;
    pkt.hdr.sid = 0;
    pkt.hdr.length = M300_CTRL_BYTES;
    pkt.cmd_id = M300_CMD_GET_VERSION;
    write_ctrl_packet(p, pkt);

    const int fd = ::open(dev.c_str(), O_WRONLY);
    if (fd < 0) {
        std::cerr << "open " << dev << " failed: " << std::strerror(errno) << "\n";
        ::free(mem);
        return 1;
    }

    int resp_fd = -1;
    if (read_response) {
        resp_fd = ::open(resp_dev.c_str(), O_RDONLY);
        if (resp_fd < 0) {
            std::cerr << "open " << resp_dev << " failed: " << std::strerror(errno) << "\n";
            ::close(fd);
            ::free(mem);
            return 1;
        }
    }

    try {
        write_or_throw(fd, mem, write_bytes);
        if (read_response) {
            uint8_t resp[M300_RESP_BYTES] = {};
            read_or_throw(resp_fd, resp, sizeof(resp));
            const m300_resp_packet pkt = parse_resp_packet(resp);
            std::cout << "resp magic=0x" << std::hex << pkt.hdr.magic_type
                      << " seq=" << std::dec << pkt.hdr.seq
                      << " sid=" << unsigned(pkt.hdr.sid)
                      << " len=" << pkt.hdr.length
                      << " cmd=0x" << std::hex << pkt.cmd_id
                      << " status=0x" << pkt.status
                      << " value0=0x" << pkt.value0
                      << " value1=0x" << pkt.value1
                      << " value2=0x" << pkt.value2 << std::dec << "\n";
        }
    } catch (const std::exception& ex) {
        std::cerr << ex.what() << "\n";
        if (resp_fd >= 0)
            ::close(resp_fd);
        ::close(fd);
        ::free(mem);
        return 1;
    }

    if (resp_fd >= 0)
        ::close(resp_fd);
    ::close(fd);
    ::free(mem);
    return 0;
}
