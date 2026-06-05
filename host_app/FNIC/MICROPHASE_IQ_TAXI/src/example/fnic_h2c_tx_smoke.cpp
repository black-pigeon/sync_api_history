#include "../driver/M300/m300_xdma_protocol.hpp"

#include <chrono>
#include <cerrno>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include <unistd.h>

using namespace sdr::driver;

namespace {

constexpr size_t FNIC_XDMA_ALIGNMENT = 4096u;
constexpr uint32_t DEFAULT_PACKET_BYTES = 65536u;

void usage(const char* prog)
{
    std::cout << "Usage: " << prog
              << " [--dev /dev/xdma0_h2c_1]"
              << " [--packets 1024]"
              << " [--packet-bytes 65536]"
              << " [--bulk-packets 1]"
              << " [--sid 0]"
              << " [--start-seq 0]"
              << " [--gap-us 0]"
              << " [--bandwidth]\n";
}

void write_all(int fd, const void* data, size_t bytes)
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
    }
}

void store_le32(uint8_t* p, uint32_t v)
{
    p[0] = static_cast<uint8_t>(v);
    p[1] = static_cast<uint8_t>(v >> 8);
    p[2] = static_cast<uint8_t>(v >> 16);
    p[3] = static_cast<uint8_t>(v >> 24);
}

void fill_payload_pattern(uint8_t* p, uint32_t packet_bytes)
{
    std::memset(p, 0, packet_bytes);

    uint32_t word = 0;
    for (uint32_t off = M300_HDR_BYTES; off + 4 <= packet_bytes; off += 4) {
        store_le32(p + off, word++);
    }
}

void write_tx_header(uint8_t* p,
                     uint32_t packet_bytes,
                     uint16_t seq,
                     uint8_t sid,
                     uint64_t timestamp)
{
    m300_header hdr;
    hdr.magic_type = M300_MAGIC_TX;
    hdr.seq = seq;
    hdr.sid = sid;
    hdr.length = packet_bytes;
    write_header(p, hdr);
    store_le64(p + 8, timestamp);
}

} // namespace

int main(int argc, char** argv)
{
    std::string dev = "/dev/xdma0_h2c_1";
    uint32_t packets = 1024u;
    uint32_t packet_bytes = DEFAULT_PACKET_BYTES;
    uint32_t bulk_packets = 1u;
    uint16_t start_seq = 0u;
    uint8_t sid = 0;
    uint32_t gap_us = 0;
    bool bandwidth = false;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--dev" && i + 1 < argc) {
            dev = argv[++i];
        } else if (arg == "--packets" && i + 1 < argc) {
            packets = static_cast<uint32_t>(std::stoul(argv[++i]));
        } else if (arg == "--packet-bytes" && i + 1 < argc) {
            packet_bytes = static_cast<uint32_t>(std::stoul(argv[++i]));
        } else if (arg == "--bulk-packets" && i + 1 < argc) {
            bulk_packets = static_cast<uint32_t>(std::stoul(argv[++i]));
        } else if (arg == "--start-seq" && i + 1 < argc) {
            start_seq = static_cast<uint16_t>(std::stoul(argv[++i]) & 0xffffu);
        } else if (arg == "--sid" && i + 1 < argc) {
            sid = static_cast<uint8_t>(std::stoul(argv[++i]) & 0xffu);
        } else if (arg == "--gap-us" && i + 1 < argc) {
            gap_us = static_cast<uint32_t>(std::stoul(argv[++i]));
        } else if (arg == "--bandwidth") {
            bandwidth = true;
        } else if (arg == "--help") {
            usage(argv[0]);
            return 0;
        } else {
            usage(argv[0]);
            return 1;
        }
    }

    if (packet_bytes < M300_HDR_BYTES || (packet_bytes & 31u) != 0u) {
        std::cerr << "packet-bytes must be >= " << M300_HDR_BYTES
                  << " and 32-byte aligned\n";
        return 1;
    }
    if (bulk_packets == 0)
        bulk_packets = 1;

    const size_t buffer_bytes = static_cast<size_t>(packet_bytes) * bulk_packets;
    void* mem = nullptr;
    if (::posix_memalign(&mem, FNIC_XDMA_ALIGNMENT, buffer_bytes) != 0 || !mem) {
        std::cerr << "posix_memalign failed\n";
        return 1;
    }
    uint8_t* buffer = static_cast<uint8_t*>(mem);
    for (uint32_t i = 0; i < bulk_packets; ++i)
        fill_payload_pattern(buffer + static_cast<size_t>(i) * packet_bytes,
                             packet_bytes);

    const int fd = ::open(dev.c_str(), O_WRONLY);
    if (fd < 0) {
        std::cerr << "open " << dev << " failed: " << std::strerror(errno) << "\n";
        ::free(mem);
        return 1;
    }

    std::cout << "h2c_tx_config dev=" << dev
              << " packets=" << packets
              << " packet_bytes=" << packet_bytes
              << " bulk_packets=" << bulk_packets
              << " bulk_bytes=" << buffer_bytes
              << " sid=" << unsigned(sid)
              << " start_seq=" << start_seq
              << " gap_us=" << gap_us << "\n";

    uint64_t bytes = 0;
    uint32_t writes = 0;
    const auto t0 = std::chrono::steady_clock::now();
    try {
        for (uint32_t base = 0; base < packets; base += bulk_packets) {
            const uint32_t count =
                std::min<uint32_t>(bulk_packets, packets - base);
            for (uint32_t i = 0; i < count; ++i) {
                const uint32_t packet_index = base + i;
                write_tx_header(buffer + static_cast<size_t>(i) * packet_bytes,
                                packet_bytes,
                                static_cast<uint16_t>(start_seq + packet_index),
                                sid,
                                packet_index);
            }
            write_all(fd, buffer, static_cast<size_t>(packet_bytes) * count);
            bytes += static_cast<uint64_t>(packet_bytes) * count;
            ++writes;
            if (gap_us != 0)
                ::usleep(gap_us);
        }
    } catch (const std::exception& ex) {
        std::cerr << ex.what() << "\n";
        ::close(fd);
        ::free(mem);
        return 1;
    }
    const auto t1 = std::chrono::steady_clock::now();
    const double elapsed =
        std::chrono::duration_cast<std::chrono::duration<double>>(t1 - t0).count();

    std::cout << "done: packets=" << packets
              << " writes=" << writes
              << " bytes=" << bytes << "\n";
    if (bandwidth && elapsed > 0.0) {
        const double mib_s = static_cast<double>(bytes) / (1024.0 * 1024.0) / elapsed;
        const double gbit_s = static_cast<double>(bytes) * 8.0 / elapsed / 1.0e9;
        std::cout << "bandwidth: elapsed=" << elapsed
                  << " sec payload=" << mib_s << " MiB/s "
                  << gbit_s << " Gbit/s\n";
    }

    ::close(fd);
    ::free(mem);
    return 0;
}
