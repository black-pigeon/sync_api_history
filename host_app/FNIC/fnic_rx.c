#define _DEFAULT_SOURCE

#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define DEVICE_DEFAULT "/dev/xdma0_c2h_0"
#define MAGIC_TYPE_RX_DATA 0x5503u
#define HEADER_BYTES 8u
#define TIMESTAMP_BYTES 8u
#define PACKET_BYTES_DEFAULT 17024u
#define HOST_PACKET_STRIDE_DEFAULT 20480u
#define READ_PACKETS_DEFAULT 50u
#define READ_BYTES_DEFAULT (HOST_PACKET_STRIDE_DEFAULT * READ_PACKETS_DEFAULT)
#define READ_COUNT_DEFAULT 10000u
#define EOP_FLUSH_DEFAULT 0
#define VERBOSE_DEFAULT 0
#define BAD_HEADER_DUMP_LIMIT 8u
#define XDMA_CHAR_XFER_BYTES_MAX (255u * 4096u)
#define XDMA_ERESTARTSYS 512

static volatile sig_atomic_t stop_requested;

struct fnic_header {
    uint16_t magic_type;
    uint16_t seq;
    uint8_t sid;
    uint32_t length;
};

static void on_signal(int signo)
{
    (void)signo;
    stop_requested = 1;
}

static uint64_t load_le64(const uint8_t *p)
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

static struct fnic_header parse_header(const uint8_t *p)
{
    uint64_t raw = load_le64(p);
    struct fnic_header h;

    h.length = raw & 0x00ffffffu;
    h.sid = (raw >> 24) & 0xffu;
    h.seq = (raw >> 32) & 0xffffu;
    h.magic_type = (raw >> 48) & 0xffffu;
    return h;
}

static int header_is_valid(struct fnic_header h, uint32_t max_packet_bytes)
{
    if (h.magic_type != MAGIC_TYPE_RX_DATA)
        return 0;
    if (h.length < HEADER_BYTES + TIMESTAMP_BYTES)
        return 0;
    if (h.length > max_packet_bytes)
        return 0;
    return 1;
}

static size_t find_next_header(const uint8_t *buf, size_t len,
                               uint32_t max_packet_bytes)
{
    size_t i;

    if (len < HEADER_BYTES)
        return len;

    for (i = 1; i + HEADER_BYTES <= len; i++) {
        if (header_is_valid(parse_header(buf + i), max_packet_bytes))
            return i;
    }
    return len - HEADER_BYTES + 1;
}

static ssize_t read_retry(int fd, uint8_t *buf, size_t len)
{
    ssize_t rc;

    do {
        rc = read(fd, buf, len);
    } while (rc < 0 && errno == EINTR && !stop_requested);

    return rc;
}

static void usage(const char *prog)
{
    fprintf(stderr,
            "usage: %s [-d device] [-p packet_bytes] [-s read_bytes] [-r reads] [-n packets] [-E] [-v]\n"
            "\n"
            "  -d  XDMA C2H device, default: %s\n"
            "  -p  maximum packet bytes, default: %u\n"
            "  -s  bytes requested per read(), default: %u; use a packet-size multiple\n"
            "  -r  stop after this many read() calls, default: %u, 0 means unlimited\n"
            "  -n  stop after this many packets, default: unlimited\n"
            "  -E  enable XDMA EOP flush mode; useful for packet-boundary debugging\n"
            "  -v  print every read() size\n",
            prog, DEVICE_DEFAULT, PACKET_BYTES_DEFAULT,
            READ_BYTES_DEFAULT, READ_COUNT_DEFAULT);
}

static void print_read_error(size_t requested)
{
    if (errno == XDMA_ERESTARTSYS) {
        fprintf(stderr,
                "read timeout from XDMA C2H stream while requesting %zu bytes.\n"
                "This usually means the selected /dev/xdma*_c2h_* channel did not "
                "produce enough AXIS data before the driver timeout.\n",
                requested);
        return;
    }

    fprintf(stderr, "read failed: rc=-1 errno=%d (%s)\n",
            errno, strerror(errno));
}

static void dump_bad_header_sample(const uint8_t *p, size_t len,
                                   uint64_t bad_headers, uint64_t reads,
                                   uint64_t packets)
{
    size_t i;
    size_t dump_len = len < 16 ? len : 16;

    if (bad_headers > BAD_HEADER_DUMP_LIMIT)
        return;

    fprintf(stderr,
            "bad header sample #%" PRIu64 " at read=%" PRIu64
            " packet=%" PRIu64 " bytes:",
            bad_headers, reads, packets);
    for (i = 0; i < dump_len; i++)
        fprintf(stderr, " %02x", p[i]);
    fprintf(stderr, "\n");
}

static size_t align_up_size(size_t value, size_t align)
{
    return ((value + align - 1) / align) * align;
}

static double elapsed_sec(struct timespec start, struct timespec end)
{
    return (double)(end.tv_sec - start.tv_sec) +
           (double)(end.tv_nsec - start.tv_nsec) / 1000000000.0;
}

int main(int argc, char **argv)
{
    const char *device = DEVICE_DEFAULT;
    uint32_t packet_bytes = PACKET_BYTES_DEFAULT;
    size_t read_bytes = READ_BYTES_DEFAULT;
    size_t packet_stride = HOST_PACKET_STRIDE_DEFAULT;
    uint64_t read_limit = READ_COUNT_DEFAULT;
    uint64_t packet_limit = 0;
    uint8_t *rx = NULL;
    uint8_t *stash = NULL;
    size_t stash_len = 0;
    size_t stash_cap;
    int read_bytes_set = 0;
    int packet_stride_set = 0;
    int eop_flush = EOP_FLUSH_DEFAULT;
    int verbose = VERBOSE_DEFAULT;
    uint64_t reads = 0;
    uint64_t odd_reads = 0;
    uint64_t packets = 0;
    uint64_t bytes = 0;
    uint64_t host_bytes = 0;
    uint64_t bad_headers = 0;
    uint64_t sync_drops = 0;
    uint64_t seq_errors = 0;
    uint64_t lost_packets = 0;
    uint16_t expected_seq = 0;
    int have_seq = 0;
    int have_start_time = 0;
    int fd = -1;
    int opt;
    struct timespec ts_start;
    struct timespec ts_end;

    while ((opt = getopt(argc, argv, "d:p:s:r:n:S:EFvh")) != -1) {
        switch (opt) {
        case 'd':
            device = optarg;
            break;
        case 'p':
            packet_bytes = (uint32_t)strtoul(optarg, NULL, 0);
            break;
        case 's':
            read_bytes = (size_t)strtoull(optarg, NULL, 0);
            read_bytes_set = 1;
            break;
        case 'S':
            packet_stride = (size_t)strtoull(optarg, NULL, 0);
            packet_stride_set = 1;
            break;
        case 'r':
            read_limit = strtoull(optarg, NULL, 0);
            break;
        case 'n':
            packet_limit = strtoull(optarg, NULL, 0);
            break;
        case 'E':
            eop_flush = 1;
            break;
        case 'F':
            eop_flush = 0;
            break;
        case 'v':
            verbose = 1;
            break;
        case 'h':
        default:
            usage(argv[0]);
            return opt == 'h' ? 0 : 1;
        }
    }

    if (packet_bytes < HEADER_BYTES + TIMESTAMP_BYTES || read_bytes == 0) {
        fprintf(stderr, "invalid packet_bytes or read_bytes\n");
        return 1;
    }

    if (!eop_flush && !packet_stride_set)
        packet_stride = align_up_size(packet_bytes, 4096);

    if (eop_flush && !read_bytes_set)
        read_bytes = packet_bytes;
    else if (!eop_flush && !read_bytes_set)
        read_bytes = packet_stride * READ_PACKETS_DEFAULT;

    if (packet_stride < packet_bytes)
        packet_stride = packet_bytes;

    if (eop_flush && read_bytes != packet_bytes) {
        fprintf(stderr,
                "warning: EOP flush mode is for packet-boundary debugging; "
                "read_bytes=%zu, packet_bytes=%u. Use -s %u for one-packet reads.\n",
                read_bytes, packet_bytes, packet_bytes);
    }

    if (!eop_flush && (read_bytes % packet_stride) != 0) {
        fprintf(stderr,
                "warning: read_bytes=%zu is not a multiple of packet_stride=%zu; "
                "this can split a host packet slot at the XDMA transfer boundary.\n",
                read_bytes, packet_stride);
    } else if (eop_flush && (read_bytes % packet_bytes) != 0) {
        fprintf(stderr,
                "warning: read_bytes=%zu is not a multiple of packet_bytes=%u.\n",
                read_bytes, packet_bytes);
    }

    if (!eop_flush && read_bytes > XDMA_CHAR_XFER_BYTES_MAX) {
        fprintf(stderr,
                "warning: read_bytes=%zu exceeds the XDMA char-driver single-transfer "
                "chunk (%u bytes). This path may split a streaming transfer and lose "
                "packets between chunks. Try -s $((20480*50)).\n",
                read_bytes, XDMA_CHAR_XFER_BYTES_MAX);
    }

    stash_cap = read_bytes + packet_bytes;

    if (posix_memalign((void **)&rx, 4096, read_bytes) != 0 ||
        posix_memalign((void **)&stash, 4096, stash_cap) != 0) {
        fprintf(stderr, "failed to allocate DMA buffers\n");
        free(rx);
        free(stash);
        return 1;
    }

    signal(SIGINT, on_signal);
    signal(SIGTERM, on_signal);

    fd = open(device, O_RDWR | (eop_flush ? O_TRUNC : 0));
    if (fd < 0) {
        perror("open");
        free(rx);
        free(stash);
        return 1;
    }

    printf("reading %zu bytes per read from %s, packet max %u bytes, packet_stride=%zu, "
           "read_limit=%" PRIu64 ", eop_flush=%s, verbose=%s\n",
           read_bytes, device, packet_bytes, packet_stride, read_limit,
           eop_flush ? "on" : "off", verbose ? "on" : "off");

    while (!stop_requested &&
           (read_limit == 0 || reads < read_limit) &&
           (packet_limit == 0 || packets < packet_limit)) {
        ssize_t rc = read_retry(fd, rx, read_bytes);
        size_t copy_bytes;
        size_t expected_read_bytes;
        size_t read_slots;
        size_t off = 0;

        if (rc < 0) {
            print_read_error(read_bytes);
            break;
        }
        reads++;
        if (rc == 0)
            continue;

        if (!have_start_time) {
            clock_gettime(CLOCK_MONOTONIC, &ts_start);
            have_start_time = 1;
        }

        read_slots = eop_flush ? 1 : read_bytes / packet_stride;
        expected_read_bytes = eop_flush ? read_bytes : read_slots * packet_bytes;
        copy_bytes = (size_t)rc;

        if (stop_requested && (size_t)rc != expected_read_bytes) {
            fprintf(stderr,
                    "discarding interrupted final read=%" PRIu64
                    " actual recv size:%zd expected:%zu\n",
                    reads, rc, expected_read_bytes);
            odd_reads++;
            break;
        }

        if (!eop_flush) {
            size_t valid_slots = ((size_t)rc + packet_bytes - 1) / packet_bytes;

            copy_bytes = valid_slots * packet_stride;
            if (copy_bytes > read_bytes)
                copy_bytes = read_bytes;
        }

        if ((size_t)rc != expected_read_bytes) {
            odd_reads++;
            fprintf(stderr, "read=%" PRIu64 " actual recv size:%zd expected:%zu\n",
                    reads, rc, expected_read_bytes);
        } else if (verbose) {
            printf("read=%" PRIu64 " actual recv size:%zd\n", reads, rc);
        }

        if (stash_len + copy_bytes > stash_cap) {
            fprintf(stderr, "stash overflow, dropping %zu buffered bytes\n", stash_len);
            stash_len = 0;
        }

        memcpy(stash + stash_len, rx, copy_bytes);
        stash_len += copy_bytes;

        while (stash_len - off >= HEADER_BYTES) {
            struct fnic_header h = parse_header(stash + off);
            uint64_t timestamp;
            size_t advance;

            if (!header_is_valid(h, packet_bytes)) {
                size_t skip = find_next_header(stash + off, stash_len - off,
                                               packet_bytes);
                if (!have_seq) {
                    sync_drops++;
                } else {
                    bad_headers++;
                    dump_bad_header_sample(stash + off, stash_len - off,
                                           bad_headers, reads, packets);
                }
                off += skip;
                continue;
            }

            if (stash_len - off < h.length)
                break;

            advance = eop_flush ? h.length : packet_stride;
            if (!eop_flush && stash_len - off < advance)
                break;

            timestamp = load_le64(stash + off + HEADER_BYTES);

            if (have_seq) {
                uint16_t seq_delta = (uint16_t)(h.seq - expected_seq);

                if (seq_delta != 0) {
                    fprintf(stderr,
                            "seq jump: expected=%u got=%u lost=%u before_packet=%" PRIu64 "\n",
                            expected_seq, h.seq, seq_delta, packets);
                    lost_packets += seq_delta;
                    seq_errors++;
                }
            }
            expected_seq = (uint16_t)(h.seq + 1u);
            have_seq = 1;

            packets++;
            bytes += h.length;
            host_bytes += advance;

            if ((packets & 0x3ffu) == 0 || packets == 1) {
                printf("packet=%" PRIu64 " seq=%u sid=%u len=%u timestamp=%" PRIu64
                       " total_bytes=%" PRIu64 " bad_headers=%" PRIu64
                       " sync_drops=%" PRIu64 " seq_jumps=%" PRIu64
                       " lost_packets=%" PRIu64 "\n",
                       packets, h.seq, h.sid, h.length, timestamp, bytes,
                       bad_headers, sync_drops, seq_errors, lost_packets);
                fflush(stdout);
            }

            off += advance;
            if (packet_limit != 0 && packets >= packet_limit)
                break;
        }

        if (off != 0) {
            stash_len -= off;
            memmove(stash, stash + off, stash_len);
        }
    }

    clock_gettime(CLOCK_MONOTONIC, &ts_end);
    if (have_start_time) {
        double sec = elapsed_sec(ts_start, ts_end);
        double mib_s = (double)bytes / (1024.0 * 1024.0) / sec;
        double gbit_s = (double)bytes * 8.0 / 1000000000.0 / sec;
        double host_mib_s = (double)host_bytes / (1024.0 * 1024.0) / sec;
        double host_gbit_s = (double)host_bytes * 8.0 / 1000000000.0 / sec;

        printf("done: reads=%" PRIu64 " odd_reads=%" PRIu64
               " packets=%" PRIu64 " bytes=%" PRIu64
               " bad_headers=%" PRIu64 " sync_drops=%" PRIu64
               " seq_jumps=%" PRIu64
               " lost_packets=%" PRIu64 "\n",
               reads, odd_reads, packets, bytes, bad_headers, sync_drops, seq_errors,
               lost_packets);
        printf("bandwidth: elapsed=%.3f sec payload=%.2f MiB/s %.2f Gbit/s"
               " host_stride=%.2f MiB/s %.2f Gbit/s\n",
               sec, mib_s, gbit_s, host_mib_s, host_gbit_s);
    } else {
        printf("done: reads=%" PRIu64 " odd_reads=%" PRIu64
               " packets=%" PRIu64 " bytes=%" PRIu64
               " bad_headers=%" PRIu64 " sync_drops=%" PRIu64
               " seq_jumps=%" PRIu64
               " lost_packets=%" PRIu64 "\n",
               reads, odd_reads, packets, bytes, bad_headers, sync_drops, seq_errors,
               lost_packets);
    }

    close(fd);
    free(rx);
    free(stash);
    return 0;
}
