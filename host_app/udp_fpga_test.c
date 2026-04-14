#define _GNU_SOURCE

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <getopt.h>
#include <inttypes.h>
#include <limits.h>
#include <net/if.h>
#include <netinet/in.h>
#include <poll.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#define DEFAULT_FPGA_IP "192.168.10.2"
#define DEFAULT_FPGA_PORT 49153
#define DEFAULT_LOCAL_PORT 49154
#define DEFAULT_PAYLOAD_SIZE 256
#define DEFAULT_COUNT 1
#define DEFAULT_TIMEOUT_MS 1000
#define DEFAULT_BENCH_DURATION_MS 5000
#define DEFAULT_REPORT_MS 1000
#define DEFAULT_SOCKET_BUF (4 * 1024 * 1024)
#define ADVERTISE_SETTLE_US 10000
#define MAX_UDP_DATAGRAM 65507

#define TEST_MAGIC 0x46554450u
#define TEST_VERSION 1u
#define TEST_HEADER_SIZE 28u

#define CHDR_NET_WORD_BYTES 64u
#define CHDR_PROTO_VER 0x0100u
#define CHDR_PKT_TYPE_MGMT 0u
#define CHDR_PKT_TYPE_DATA 6u
#define CHDR_MGMT_WIDTH_512 3u
#define CHDR_MGMT_OP_ADVERTISE 1u
#define CHDR_LOOP_MATCH_EPID 0x4000u
#define CHDR_LOOP_RETURN_EPID 0x1234u

struct config {
    char remote_ip[INET_ADDRSTRLEN];
    char local_ip[INET_ADDRSTRLEN];
    char bind_dev[IFNAMSIZ];
    uint16_t remote_port;
    uint16_t local_port;
    size_t payload_size;
    uint64_t count;
    uint64_t duration_ms;
    int timeout_ms;
    int report_ms;
    int socket_buf_bytes;
    int bench;
};

struct bench_stats {
    uint64_t tx_packets;
    uint64_t tx_bytes;
    uint64_t rx_packets;
    uint64_t rx_bytes;
    uint64_t rx_bad_packets;
    uint64_t rx_lost_packets;
    uint64_t rx_out_of_order;
    uint64_t expected_seq;
    int seen_seq;
};

static volatile sig_atomic_t g_stop = 0;

static void on_signal(int signo)
{
    (void)signo;
    g_stop = 1;
}

static void usage(const char *prog)
{
    fprintf(stderr,
        "用法:\n"
        "  %s [选项]\n"
        "\n"
        "默认行为:\n"
        "  1. 向 FPGA 发送一个 512-bit CHDR advertise 包\n"
        "  2. 再发送一个或多个 512-bit CHDR data 包\n"
        "  3. 等待 FPGA 经 E2V/V2E 回环后返回结果\n"
        "\n"
        "选项:\n"
        "  --remote-ip <ip>        FPGA IP，默认 192.168.10.2\n"
        "  --remote-port <port>    FPGA UDP 端口，默认 49153\n"
        "  --local-ip <ip>         本地绑定 IP，默认不显式绑定\n"
        "  --local-port <port>     本地接收端口，默认 49154\n"
        "  --payload-size <bytes>  测试负载字节数，默认 256\n"
        "  --count <n>             回环次数，默认 1\n"
        "  --bench                 连续收发带宽测试模式\n"
        "  --duration-ms <ms>      带宽测试持续时间，默认 5000\n"
        "  --report-ms <ms>        带宽测试统计周期，默认 1000\n"
        "  --timeout-ms <ms>       每次等待回包超时，默认 1000\n"
        "  --bind-dev <ifname>     绑定网卡，例如 enp65s0f0\n"
        "  --socket-buf <bytes>    socket 缓冲，默认 4194304\n"
        "  -h, --help              显示帮助\n"
        "\n"
        "固定测试参数:\n"
        "  匹配 EPID: 0x%04x\n"
        "  回包 EPID: 0x%04x\n"
        "  网络 CHDR 宽度: 512-bit\n",
        prog, CHDR_LOOP_MATCH_EPID, CHDR_LOOP_RETURN_EPID);
}

static uint64_t now_ns(void)
{
    struct timespec ts;

    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        perror("clock_gettime");
        exit(EXIT_FAILURE);
    }

    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

static int parse_u64(const char *text, uint64_t *value)
{
    char *end = NULL;
    unsigned long long parsed;

    errno = 0;
    parsed = strtoull(text, &end, 0);
    if (errno != 0 || end == text || *end != '\0') {
        return -1;
    }

    *value = (uint64_t)parsed;
    return 0;
}

static int parse_u16(const char *text, uint16_t *value)
{
    uint64_t parsed;

    if (parse_u64(text, &parsed) != 0 || parsed > 0xffffu) {
        return -1;
    }

    *value = (uint16_t)parsed;
    return 0;
}

static int parse_size_arg(const char *text, size_t *value)
{
    uint64_t parsed;

    if (parse_u64(text, &parsed) != 0) {
        return -1;
    }

    *value = (size_t)parsed;
    return 0;
}

static void write_be16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)(v & 0xffu);
}

static void write_be32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)((v >> 16) & 0xffu);
    p[2] = (uint8_t)((v >> 8) & 0xffu);
    p[3] = (uint8_t)(v & 0xffu);
}

static void write_be64(uint8_t *p, uint64_t v)
{
    p[0] = (uint8_t)(v >> 56);
    p[1] = (uint8_t)((v >> 48) & 0xffu);
    p[2] = (uint8_t)((v >> 40) & 0xffu);
    p[3] = (uint8_t)((v >> 32) & 0xffu);
    p[4] = (uint8_t)((v >> 24) & 0xffu);
    p[5] = (uint8_t)((v >> 16) & 0xffu);
    p[6] = (uint8_t)((v >> 8) & 0xffu);
    p[7] = (uint8_t)(v & 0xffu);
}

static void write_le64(uint8_t *p, uint64_t v)
{
    p[0] = (uint8_t)(v & 0xffu);
    p[1] = (uint8_t)((v >> 8) & 0xffu);
    p[2] = (uint8_t)((v >> 16) & 0xffu);
    p[3] = (uint8_t)((v >> 24) & 0xffu);
    p[4] = (uint8_t)((v >> 32) & 0xffu);
    p[5] = (uint8_t)((v >> 40) & 0xffu);
    p[6] = (uint8_t)((v >> 48) & 0xffu);
    p[7] = (uint8_t)(v >> 56);
}

static uint16_t read_be16(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | (uint16_t)p[1]);
}

static uint32_t read_be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) |
           ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) |
           (uint32_t)p[3];
}

static uint64_t read_be64(const uint8_t *p)
{
    return ((uint64_t)p[0] << 56) |
           ((uint64_t)p[1] << 48) |
           ((uint64_t)p[2] << 40) |
           ((uint64_t)p[3] << 32) |
           ((uint64_t)p[4] << 24) |
           ((uint64_t)p[5] << 16) |
           ((uint64_t)p[6] << 8) |
           (uint64_t)p[7];
}

static uint64_t read_le64(const uint8_t *p)
{
    return ((uint64_t)p[7] << 56) |
           ((uint64_t)p[6] << 48) |
           ((uint64_t)p[5] << 40) |
           ((uint64_t)p[4] << 32) |
           ((uint64_t)p[3] << 24) |
           ((uint64_t)p[2] << 16) |
           ((uint64_t)p[1] << 8) |
           (uint64_t)p[0];
}

static void fill_pattern(uint8_t *payload, size_t payload_len, uint64_t seq)
{
    size_t i;

    for (i = 0; i < payload_len; ++i) {
        payload[i] = (uint8_t)((seq + i) & 0xffu);
    }
}

static int check_pattern(const uint8_t *payload, size_t payload_len, uint64_t seq)
{
    size_t i;

    for (i = 0; i < payload_len; ++i) {
        if (payload[i] != (uint8_t)((seq + i) & 0xffu)) {
            return -1;
        }
    }

    return 0;
}

static size_t build_test_payload(uint8_t *buf, size_t cap, size_t payload_len, uint64_t seq)
{
    if (TEST_HEADER_SIZE + payload_len > cap) {
        fprintf(stderr, "payload-size 超过发送缓存\n");
        exit(EXIT_FAILURE);
    }

    write_be32(buf + 0, TEST_MAGIC);
    write_be16(buf + 4, TEST_VERSION);
    write_be16(buf + 6, (uint16_t)TEST_HEADER_SIZE);
    write_be32(buf + 8, (uint32_t)payload_len);
    write_be64(buf + 12, seq);
    write_be64(buf + 20, now_ns());
    fill_pattern(buf + TEST_HEADER_SIZE, payload_len, seq);
    return TEST_HEADER_SIZE + payload_len;
}

static uint64_t chdr_build_header(uint8_t vc,
                                  uint8_t eob,
                                  uint8_t eov,
                                  uint8_t pkt_type,
                                  uint8_t num_mdata,
                                  uint16_t seq_num,
                                  uint16_t length,
                                  uint16_t dst_epid)
{
    return ((uint64_t)(vc & 0x3fu) << 58) |
           ((uint64_t)(eob & 0x1u) << 57) |
           ((uint64_t)(eov & 0x1u) << 56) |
           ((uint64_t)(pkt_type & 0x7u) << 53) |
           ((uint64_t)(num_mdata & 0x1fu) << 48) |
           ((uint64_t)seq_num << 32) |
           ((uint64_t)length << 16) |
           (uint64_t)dst_epid;
}

static uint64_t chdr_build_mgmt_header(uint16_t proto_ver,
                                       uint8_t chdr_w,
                                       uint16_t num_hops,
                                       uint16_t src_epid)
{
    return ((uint64_t)proto_ver << 48) |
           ((uint64_t)(chdr_w & 0x7u) << 45) |
           ((uint64_t)(num_hops & 0x03ffu) << 16) |
           (uint64_t)src_epid;
}

static uint64_t chdr_build_mgmt_op(uint64_t op_payload, uint8_t op_code, uint8_t ops_pending)
{
    return ((op_payload & 0xffffffffffffull) << 16) |
           ((uint64_t)op_code << 8) |
           (uint64_t)ops_pending;
}

static uint8_t chdr_get_pkt_type(uint64_t header)
{
    return (uint8_t)((header >> 53) & 0x7u);
}

static uint8_t chdr_get_num_mdata(uint64_t header)
{
    return (uint8_t)((header >> 48) & 0x1fu);
}

static uint16_t chdr_get_seq_num(uint64_t header)
{
    return (uint16_t)((header >> 32) & 0xffffu);
}

static uint16_t chdr_get_length(uint64_t header)
{
    return (uint16_t)((header >> 16) & 0xffffu);
}

static uint16_t chdr_get_dst_epid(uint64_t header)
{
    return (uint16_t)(header & 0xffffu);
}

static size_t build_chdr_advertise_512(uint8_t *buf, size_t cap)
{
    const size_t packet_len = 3u * CHDR_NET_WORD_BYTES;

    if (cap < packet_len) {
        fprintf(stderr, "advertise 缓冲区不足\n");
        exit(EXIT_FAILURE);
    }

    memset(buf, 0, packet_len);
    // CHDR words are serialized little-endian on the UDP payload path.
    write_le64(buf + 0, chdr_build_header(0, 0, 0, CHDR_PKT_TYPE_MGMT, 0, 0, (uint16_t)packet_len, 0));
    write_le64(buf + CHDR_NET_WORD_BYTES,
               chdr_build_mgmt_header(CHDR_PROTO_VER, CHDR_MGMT_WIDTH_512, 1, CHDR_LOOP_RETURN_EPID));
    write_le64(buf + 2u * CHDR_NET_WORD_BYTES,
               chdr_build_mgmt_op(0, CHDR_MGMT_OP_ADVERTISE, 0));
    return packet_len;
}

static size_t build_chdr_loop_packet_512(uint8_t *buf, size_t cap, size_t payload_len, uint64_t seq)
{
    size_t inner_len;
    size_t packet_len;

    if (cap < CHDR_NET_WORD_BYTES) {
        fprintf(stderr, "CHDR 缓冲区不足\n");
        exit(EXIT_FAILURE);
    }

    memset(buf, 0, cap);
    inner_len = build_test_payload(buf + CHDR_NET_WORD_BYTES, cap - CHDR_NET_WORD_BYTES, payload_len, seq);
    packet_len = CHDR_NET_WORD_BYTES + inner_len;
    if (packet_len > 0xffffu) {
        fprintf(stderr, "CHDR 包长度超过 65535 字节\n");
        exit(EXIT_FAILURE);
    }

    write_le64(buf + 0, chdr_build_header(0,
                                          0,
                                          0,
                                          CHDR_PKT_TYPE_DATA,
                                          0,
                                          (uint16_t)seq,
                                          (uint16_t)packet_len,
                                          CHDR_LOOP_MATCH_EPID));
    return packet_len;
}

static void dump_packet_preview(const uint8_t *buf, size_t len)
{
    size_t i;
    size_t preview = len < 128 ? len : 128;

    fprintf(stderr, "前 %zu 字节:", preview);
    for (i = 0; i < preview; ++i) {
        if ((i % 16u) == 0u) {
            fprintf(stderr, "\n  ");
        }
        fprintf(stderr, "%02x ", buf[i]);
    }
    fputc('\n', stderr);
}

static int check_chdr_loop_response(const uint8_t *packet,
                                    size_t packet_len,
                                    uint64_t expected_seq,
                                    char *errbuf,
                                    size_t errbuf_len)
{
    uint64_t chdr_header;
    uint16_t test_hdr_len;
    uint32_t test_payload_len;
    uint64_t test_seq;

    if (packet_len < CHDR_NET_WORD_BYTES + TEST_HEADER_SIZE) {
        snprintf(errbuf, errbuf_len, "回包过短: %zu", packet_len);
        return -1;
    }

    chdr_header = read_le64(packet);
    if (chdr_get_pkt_type(chdr_header) != CHDR_PKT_TYPE_DATA) {
        snprintf(errbuf, errbuf_len, "CHDR pkt_type 不是 DATA: %u", chdr_get_pkt_type(chdr_header));
        return -1;
    }
    if (chdr_get_num_mdata(chdr_header) != 0) {
        snprintf(errbuf, errbuf_len, "CHDR num_mdata 不是 0: %u", chdr_get_num_mdata(chdr_header));
        return -1;
    }
    if (chdr_get_dst_epid(chdr_header) != CHDR_LOOP_RETURN_EPID) {
        snprintf(errbuf, errbuf_len, "CHDR dst_epid 不是 0x%04x: 0x%04x",
                 CHDR_LOOP_RETURN_EPID, chdr_get_dst_epid(chdr_header));
        return -1;
    }
    if (chdr_get_seq_num(chdr_header) != (uint16_t)expected_seq) {
        snprintf(errbuf, errbuf_len, "CHDR seq 不匹配: got=%u expect=%u",
                 chdr_get_seq_num(chdr_header), (uint16_t)expected_seq);
        return -1;
    }
    if (chdr_get_length(chdr_header) != packet_len) {
        snprintf(errbuf, errbuf_len, "CHDR length 不匹配: got=%u actual=%zu",
                 chdr_get_length(chdr_header), packet_len);
        return -1;
    }

    if (read_be32(packet + CHDR_NET_WORD_BYTES + 0) != TEST_MAGIC ||
        read_be16(packet + CHDR_NET_WORD_BYTES + 4) != TEST_VERSION) {
        snprintf(errbuf, errbuf_len, "测试头 magic/version 不匹配");
        return -1;
    }

    test_hdr_len = read_be16(packet + CHDR_NET_WORD_BYTES + 6);
    test_payload_len = read_be32(packet + CHDR_NET_WORD_BYTES + 8);
    test_seq = read_be64(packet + CHDR_NET_WORD_BYTES + 12);

    if (test_hdr_len != TEST_HEADER_SIZE) {
        snprintf(errbuf, errbuf_len, "测试头长度不匹配: %u", test_hdr_len);
        return -1;
    }
    if (packet_len != CHDR_NET_WORD_BYTES + test_hdr_len + test_payload_len) {
        snprintf(errbuf, errbuf_len, "测试负载长度不匹配: total=%zu hdr=%u payload=%u",
                 packet_len, test_hdr_len, test_payload_len);
        return -1;
    }
    if (test_seq != expected_seq) {
        snprintf(errbuf, errbuf_len, "测试 seq 不匹配: got=%" PRIu64 " expect=%" PRIu64,
                 test_seq, expected_seq);
        return -1;
    }
    if (check_pattern(packet + CHDR_NET_WORD_BYTES + test_hdr_len, test_payload_len, test_seq) != 0) {
        snprintf(errbuf, errbuf_len, "测试负载 pattern 校验失败");
        return -1;
    }

    return 0;
}

static void parse_args(int argc, char **argv, struct config *cfg)
{
    static const struct option long_opts[] = {
        {"remote-ip", required_argument, NULL, 1},
        {"remote-port", required_argument, NULL, 2},
        {"local-ip", required_argument, NULL, 3},
        {"local-port", required_argument, NULL, 4},
        {"payload-size", required_argument, NULL, 5},
        {"count", required_argument, NULL, 6},
        {"timeout-ms", required_argument, NULL, 7},
        {"bind-dev", required_argument, NULL, 8},
        {"socket-buf", required_argument, NULL, 9},
        {"bench", no_argument, NULL, 10},
        {"duration-ms", required_argument, NULL, 11},
        {"report-ms", required_argument, NULL, 12},
        {"help", no_argument, NULL, 'h'},
        {0, 0, 0, 0}
    };
    int opt;
    int count_set = 0;
    int duration_set = 0;

    memset(cfg, 0, sizeof(*cfg));
    snprintf(cfg->remote_ip, sizeof(cfg->remote_ip), "%s", DEFAULT_FPGA_IP);
    cfg->remote_port = DEFAULT_FPGA_PORT;
    cfg->local_port = DEFAULT_LOCAL_PORT;
    cfg->payload_size = DEFAULT_PAYLOAD_SIZE;
    cfg->count = DEFAULT_COUNT;
    cfg->duration_ms = 0;
    cfg->timeout_ms = DEFAULT_TIMEOUT_MS;
    cfg->report_ms = DEFAULT_REPORT_MS;
    cfg->socket_buf_bytes = DEFAULT_SOCKET_BUF;

    while ((opt = getopt_long(argc, argv, "h", long_opts, NULL)) != -1) {
        switch (opt) {
        case 'h':
            usage(argv[0]);
            exit(EXIT_SUCCESS);
        case 1:
            snprintf(cfg->remote_ip, sizeof(cfg->remote_ip), "%s", optarg);
            break;
        case 2:
            if (parse_u16(optarg, &cfg->remote_port) != 0) {
                fprintf(stderr, "非法 remote-port: %s\n", optarg);
                exit(EXIT_FAILURE);
            }
            break;
        case 3:
            snprintf(cfg->local_ip, sizeof(cfg->local_ip), "%s", optarg);
            break;
        case 4:
            if (parse_u16(optarg, &cfg->local_port) != 0) {
                fprintf(stderr, "非法 local-port: %s\n", optarg);
                exit(EXIT_FAILURE);
            }
            break;
        case 5:
            if (parse_size_arg(optarg, &cfg->payload_size) != 0) {
                fprintf(stderr, "非法 payload-size: %s\n", optarg);
                exit(EXIT_FAILURE);
            }
            break;
        case 6:
            if (parse_u64(optarg, &cfg->count) != 0 || cfg->count == 0) {
                fprintf(stderr, "非法 count: %s\n", optarg);
                exit(EXIT_FAILURE);
            }
            count_set = 1;
            break;
        case 7: {
            uint64_t tmp;
            if (parse_u64(optarg, &tmp) != 0 || tmp > INT32_MAX) {
                fprintf(stderr, "非法 timeout-ms: %s\n", optarg);
                exit(EXIT_FAILURE);
            }
            cfg->timeout_ms = (int)tmp;
            break;
        }
        case 8:
            snprintf(cfg->bind_dev, sizeof(cfg->bind_dev), "%s", optarg);
            break;
        case 9: {
            uint64_t tmp;
            if (parse_u64(optarg, &tmp) != 0 || tmp > INT32_MAX) {
                fprintf(stderr, "非法 socket-buf: %s\n", optarg);
                exit(EXIT_FAILURE);
            }
            cfg->socket_buf_bytes = (int)tmp;
            break;
        }
        case 10:
            cfg->bench = 1;
            break;
        case 11:
            if (parse_u64(optarg, &cfg->duration_ms) != 0) {
                fprintf(stderr, "非法 duration-ms: %s\n", optarg);
                exit(EXIT_FAILURE);
            }
            duration_set = 1;
            break;
        case 12: {
            uint64_t tmp;
            if (parse_u64(optarg, &tmp) != 0 || tmp == 0 || tmp > INT32_MAX) {
                fprintf(stderr, "非法 report-ms: %s\n", optarg);
                exit(EXIT_FAILURE);
            }
            cfg->report_ms = (int)tmp;
            break;
        }
        default:
            usage(argv[0]);
            exit(EXIT_FAILURE);
        }
    }

    if (cfg->bench) {
        if (!count_set) {
            cfg->count = 0;
        }
        if (!duration_set) {
            cfg->duration_ms = DEFAULT_BENCH_DURATION_MS;
        }
    }

    if (cfg->payload_size > MAX_UDP_DATAGRAM - CHDR_NET_WORD_BYTES - TEST_HEADER_SIZE) {
        fprintf(stderr, "payload-size 最大为 %d\n",
                MAX_UDP_DATAGRAM - (int)CHDR_NET_WORD_BYTES - (int)TEST_HEADER_SIZE);
        exit(EXIT_FAILURE);
    }
}

static void set_socket_buffers(int fd, int bytes)
{
    if (bytes <= 0) {
        return;
    }

    if (setsockopt(fd, SOL_SOCKET, SO_SNDBUF, &bytes, sizeof(bytes)) != 0) {
        perror("setsockopt(SO_SNDBUF)");
    }
    if (setsockopt(fd, SOL_SOCKET, SO_RCVBUF, &bytes, sizeof(bytes)) != 0) {
        perror("setsockopt(SO_RCVBUF)");
    }
}

static void bind_to_device_if_needed(int fd, const char *ifname)
{
#ifdef SO_BINDTODEVICE
    if (ifname[0] == '\0') {
        return;
    }

    if (setsockopt(fd, SOL_SOCKET, SO_BINDTODEVICE, ifname, (socklen_t)(strlen(ifname) + 1)) != 0) {
        perror("setsockopt(SO_BINDTODEVICE)");
    }
#else
    (void)fd;
    (void)ifname;
#endif
}

static void make_sockaddr(const char *ip, uint16_t port, struct sockaddr_in *addr)
{
    memset(addr, 0, sizeof(*addr));
    addr->sin_family = AF_INET;
    addr->sin_port = htons(port);

    if (ip[0] == '\0') {
        addr->sin_addr.s_addr = htonl(INADDR_ANY);
        return;
    }

    if (inet_pton(AF_INET, ip, &addr->sin_addr) != 1) {
        fprintf(stderr, "非法 IPv4 地址: %s\n", ip);
        exit(EXIT_FAILURE);
    }
}

static int create_udp_socket(const struct config *cfg, const struct sockaddr_in *bind_addr)
{
    int fd;
    int enable = 1;

    fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(enable)) != 0) {
        perror("setsockopt(SO_REUSEADDR)");
    }

    set_socket_buffers(fd, cfg->socket_buf_bytes);
    bind_to_device_if_needed(fd, cfg->bind_dev);

    if (bind(fd, (const struct sockaddr *)bind_addr, sizeof(*bind_addr)) != 0) {
        perror("bind");
        close(fd);
        exit(EXIT_FAILURE);
    }

    return fd;
}

static void set_nonblocking(int fd)
{
    int flags = fcntl(fd, F_GETFL, 0);

    if (flags < 0) {
        perror("fcntl(F_GETFL)");
        exit(EXIT_FAILURE);
    }
    if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) != 0) {
        perror("fcntl(F_SETFL)");
        exit(EXIT_FAILURE);
    }
}

static void print_config(const struct config *cfg)
{
    fprintf(stdout,
        "配置: remote=%s:%u local=%s:%u payload=%zu count=%" PRIu64
        " duration_ms=%" PRIu64 " timeout_ms=%d report_ms=%d bench=%s bind_dev=%s\n",
        cfg->remote_ip,
        cfg->remote_port,
        cfg->local_ip[0] ? cfg->local_ip : "0.0.0.0",
        cfg->local_port,
        cfg->payload_size,
        cfg->count,
        cfg->duration_ms,
        cfg->timeout_ms,
        cfg->report_ms,
        cfg->bench ? "yes" : "no",
        cfg->bind_dev[0] ? cfg->bind_dev : "-");
}

static void update_rx_seq_stats(struct bench_stats *stats, uint64_t seq)
{
    if (!stats->seen_seq) {
        stats->expected_seq = seq + 1;
        stats->seen_seq = 1;
        return;
    }

    if (seq == stats->expected_seq) {
        stats->expected_seq++;
        return;
    }

    if (seq > stats->expected_seq) {
        stats->rx_lost_packets += seq - stats->expected_seq;
        stats->expected_seq = seq + 1;
        return;
    }

    stats->rx_out_of_order++;
}

static void print_bench_report(const struct bench_stats *stats,
                               uint64_t start_ns,
                               uint64_t last_report_ns)
{
    uint64_t cur_ns = now_ns();
    double total_s = (double)(cur_ns - start_ns) / 1e9;
    double window_s = (double)(cur_ns - last_report_ns) / 1e9;
    static uint64_t last_tx_packets = 0;
    static uint64_t last_tx_bytes = 0;
    static uint64_t last_rx_packets = 0;
    static uint64_t last_rx_bytes = 0;
    uint64_t window_tx_packets = stats->tx_packets - last_tx_packets;
    uint64_t window_tx_bytes = stats->tx_bytes - last_tx_bytes;
    uint64_t window_rx_packets = stats->rx_packets - last_rx_packets;
    uint64_t window_rx_bytes = stats->rx_bytes - last_rx_bytes;
    double tx_mbps = window_s > 0.0 ? ((double)window_tx_bytes * 8.0) / window_s / 1e6 : 0.0;
    double rx_mbps = window_s > 0.0 ? ((double)window_rx_bytes * 8.0) / window_s / 1e6 : 0.0;
    double tx_pps = window_s > 0.0 ? (double)window_tx_packets / window_s : 0.0;
    double rx_pps = window_s > 0.0 ? (double)window_rx_packets / window_s : 0.0;

    fprintf(stdout,
            "[bench] t=%.3f s, tx=%" PRIu64 " pkt/%" PRIu64 " B, rx=%" PRIu64 " pkt/%" PRIu64
            " B, tx_rate=%.3f Mbit/s, rx_rate=%.3f Mbit/s, tx_pps=%.0f, rx_pps=%.0f, lost=%" PRIu64
            ", ooo=%" PRIu64 ", bad=%" PRIu64 "\n",
            total_s,
            stats->tx_packets,
            stats->tx_bytes,
            stats->rx_packets,
            stats->rx_bytes,
            tx_mbps,
            rx_mbps,
            tx_pps,
            rx_pps,
            stats->rx_lost_packets,
            stats->rx_out_of_order,
            stats->rx_bad_packets);
    fflush(stdout);

    last_tx_packets = stats->tx_packets;
    last_tx_bytes = stats->tx_bytes;
    last_rx_packets = stats->rx_packets;
    last_rx_bytes = stats->rx_bytes;
}

static int handle_rx_packet(const uint8_t *rx_packet,
                            size_t got,
                            uint64_t *seq_out,
                            char *errbuf,
                            size_t errbuf_len)
{
    uint16_t test_hdr_len;
    uint32_t test_payload_len;
    uint64_t test_seq;
    uint64_t chdr_header;

    if (got < CHDR_NET_WORD_BYTES + TEST_HEADER_SIZE) {
        snprintf(errbuf, errbuf_len, "回包过短: %zu", got);
        return -1;
    }

    chdr_header = read_le64(rx_packet);
    if (chdr_get_pkt_type(chdr_header) != CHDR_PKT_TYPE_DATA ||
        chdr_get_num_mdata(chdr_header) != 0 ||
        chdr_get_dst_epid(chdr_header) != CHDR_LOOP_RETURN_EPID) {
        snprintf(errbuf, errbuf_len, "CHDR 头非法");
        return -1;
    }
    if (read_be32(rx_packet + CHDR_NET_WORD_BYTES + 0) != TEST_MAGIC ||
        read_be16(rx_packet + CHDR_NET_WORD_BYTES + 4) != TEST_VERSION) {
        snprintf(errbuf, errbuf_len, "测试头 magic/version 不匹配");
        return -1;
    }

    test_hdr_len = read_be16(rx_packet + CHDR_NET_WORD_BYTES + 6);
    test_payload_len = read_be32(rx_packet + CHDR_NET_WORD_BYTES + 8);
    test_seq = read_be64(rx_packet + CHDR_NET_WORD_BYTES + 12);

    if (test_hdr_len != TEST_HEADER_SIZE ||
        got != CHDR_NET_WORD_BYTES + test_hdr_len + test_payload_len) {
        snprintf(errbuf, errbuf_len, "测试头或长度非法");
        return -1;
    }
    if (check_pattern(rx_packet + CHDR_NET_WORD_BYTES + test_hdr_len, test_payload_len, test_seq) != 0) {
        snprintf(errbuf, errbuf_len, "测试负载 pattern 校验失败");
        return -1;
    }

    *seq_out = test_seq;
    return 0;
}

static void run_loop_test(const struct config *cfg)
{
    int fd;
    struct sockaddr_in local_addr;
    struct sockaddr_in remote_addr;
    struct sockaddr_in peer_addr;
    socklen_t peer_addr_len;
    struct pollfd pfd;
    uint8_t tx_packet[MAX_UDP_DATAGRAM];
    uint8_t rx_packet[MAX_UDP_DATAGRAM];
    uint8_t advertise_packet[3u * CHDR_NET_WORD_BYTES];
    uint64_t seq = 0;
    uint64_t success_count = 0;

    make_sockaddr(cfg->local_ip, cfg->local_port, &local_addr);
    make_sockaddr(cfg->remote_ip, cfg->remote_port, &remote_addr);
    fd = create_udp_socket(cfg, &local_addr);

    memset(&pfd, 0, sizeof(pfd));
    pfd.fd = fd;
    pfd.events = POLLIN;

    {
        size_t advertise_len = build_chdr_advertise_512(advertise_packet, sizeof(advertise_packet));
        ssize_t sent = sendto(fd,
                              advertise_packet,
                              advertise_len,
                              0,
                              (const struct sockaddr *)&remote_addr,
                              sizeof(remote_addr));
        if (sent < 0) {
            perror("sendto(advertise)");
            close(fd);
            exit(EXIT_FAILURE);
        }

        fprintf(stdout,
                "已发送 advertise: bytes=%zu src_epid=0x%04x local_port=%u\n",
                advertise_len,
                CHDR_LOOP_RETURN_EPID,
                cfg->local_port);
        fflush(stdout);
    }

    usleep(ADVERTISE_SETTLE_US);

    while (!g_stop && seq < cfg->count) {
        size_t tx_len = build_chdr_loop_packet_512(tx_packet, sizeof(tx_packet), cfg->payload_size, seq);
        ssize_t sent = sendto(fd,
                              tx_packet,
                              tx_len,
                              0,
                              (const struct sockaddr *)&remote_addr,
                              sizeof(remote_addr));
        if (sent < 0) {
            perror("sendto(data)");
            break;
        }

        fprintf(stdout,
                "已发送 data: seq=%" PRIu64 " bytes=%zu dst_epid=0x%04x\n",
                seq,
                tx_len,
                CHDR_LOOP_MATCH_EPID);
        fflush(stdout);

        {
            int poll_rc = poll(&pfd, 1, cfg->timeout_ms);
            if (poll_rc < 0) {
                if (errno == EINTR && g_stop) {
                    break;
                }
                perror("poll");
                break;
            }
            if (poll_rc == 0) {
                fprintf(stderr, "timeout: seq=%" PRIu64 ", %d ms 内未收到回包\n",
                        seq, cfg->timeout_ms);
                break;
            }
        }

        peer_addr_len = sizeof(peer_addr);
        {
            ssize_t got = recvfrom(fd,
                                   rx_packet,
                                   sizeof(rx_packet),
                                   0,
                                   (struct sockaddr *)&peer_addr,
                                   &peer_addr_len);
            char errbuf[256];

            if (got < 0) {
                perror("recvfrom");
                break;
            }

            if (check_chdr_loop_response(rx_packet, (size_t)got, seq, errbuf, sizeof(errbuf)) != 0) {
                fprintf(stderr, "回包校验失败: seq=%" PRIu64 ", %s\n", seq, errbuf);
                dump_packet_preview(rx_packet, (size_t)got);
                break;
            }

            fprintf(stdout,
                    "收到回包: seq=%" PRIu64 " bytes=%zd from=%s:%u\n",
                    seq,
                    got,
                    inet_ntoa(peer_addr.sin_addr),
                    ntohs(peer_addr.sin_port));
            fflush(stdout);
        }

        success_count++;
        seq++;
    }

    fprintf(stdout,
            "结束: success=%" PRIu64 "/%" PRIu64 "\n",
            success_count,
            cfg->count);
    fflush(stdout);

    close(fd);
}

static void run_bench_test(const struct config *cfg)
{
    int fd;
    struct sockaddr_in local_addr;
    struct sockaddr_in remote_addr;
    struct sockaddr_in peer_addr;
    socklen_t peer_addr_len;
    struct pollfd pfd;
    uint8_t tx_packet[MAX_UDP_DATAGRAM];
    uint8_t rx_packet[MAX_UDP_DATAGRAM];
    uint8_t advertise_packet[3u * CHDR_NET_WORD_BYTES];
    struct bench_stats stats;
    uint64_t seq = 0;
    uint64_t start_ns;
    uint64_t last_report_ns;
    uint64_t last_rx_ns;
    uint64_t duration_ns = cfg->duration_ms ? cfg->duration_ms * 1000000ull : 0;
    int stop_sending = 0;

    memset(&stats, 0, sizeof(stats));
    make_sockaddr(cfg->local_ip, cfg->local_port, &local_addr);
    make_sockaddr(cfg->remote_ip, cfg->remote_port, &remote_addr);
    fd = create_udp_socket(cfg, &local_addr);
    set_nonblocking(fd);

    memset(&pfd, 0, sizeof(pfd));
    pfd.fd = fd;
    pfd.events = POLLIN | POLLOUT;

    {
        size_t advertise_len = build_chdr_advertise_512(advertise_packet, sizeof(advertise_packet));
        ssize_t sent = sendto(fd,
                              advertise_packet,
                              advertise_len,
                              0,
                              (const struct sockaddr *)&remote_addr,
                              sizeof(remote_addr));
        if (sent < 0) {
            perror("sendto(advertise)");
            close(fd);
            exit(EXIT_FAILURE);
        }
        fprintf(stdout,
                "已发送 advertise: bytes=%zu src_epid=0x%04x local_port=%u\n",
                advertise_len,
                CHDR_LOOP_RETURN_EPID,
                cfg->local_port);
        fflush(stdout);
    }

    usleep(ADVERTISE_SETTLE_US);
    start_ns = now_ns();
    last_report_ns = start_ns;
    last_rx_ns = start_ns;

    while (!g_stop) {
        uint64_t cur_ns = now_ns();
        int did_work = 0;
        int i;

        if (!stop_sending) {
            if ((cfg->count != 0 && seq >= cfg->count) ||
                (duration_ns != 0 && cur_ns - start_ns >= duration_ns)) {
                stop_sending = 1;
            }
        }

        if (!stop_sending) {
            for (i = 0; i < 64 && !g_stop; ++i) {
                size_t tx_len = build_chdr_loop_packet_512(tx_packet, sizeof(tx_packet), cfg->payload_size, seq);
                ssize_t sent = sendto(fd,
                                      tx_packet,
                                      tx_len,
                                      MSG_DONTWAIT,
                                      (const struct sockaddr *)&remote_addr,
                                      sizeof(remote_addr));
                if (sent < 0) {
                    if (errno == EAGAIN || errno == EWOULDBLOCK) {
                        break;
                    }
                    perror("sendto(data)");
                    g_stop = 1;
                    break;
                }
                stats.tx_packets++;
                stats.tx_bytes += (uint64_t)sent;
                seq++;
                did_work = 1;
                if (cfg->count != 0 && seq >= cfg->count) {
                    stop_sending = 1;
                    break;
                }
            }
        }

        for (i = 0; i < 64 && !g_stop; ++i) {
            ssize_t got;
            char errbuf[256];
            uint64_t rx_seq;

            peer_addr_len = sizeof(peer_addr);
            got = recvfrom(fd,
                           rx_packet,
                           sizeof(rx_packet),
                           MSG_DONTWAIT,
                           (struct sockaddr *)&peer_addr,
                           &peer_addr_len);
            if (got < 0) {
                if (errno == EAGAIN || errno == EWOULDBLOCK) {
                    break;
                }
                perror("recvfrom");
                g_stop = 1;
                break;
            }

            if (handle_rx_packet(rx_packet, (size_t)got, &rx_seq, errbuf, sizeof(errbuf)) != 0) {
                stats.rx_bad_packets++;
                fprintf(stderr, "忽略异常回包: %s\n", errbuf);
                continue;
            }

            stats.rx_packets++;
            stats.rx_bytes += (uint64_t)got;
            update_rx_seq_stats(&stats, rx_seq);
            last_rx_ns = now_ns();
            did_work = 1;
        }

        cur_ns = now_ns();
        if (cur_ns - last_report_ns >= (uint64_t)cfg->report_ms * 1000000ull) {
            print_bench_report(&stats, start_ns, last_report_ns);
            last_report_ns = cur_ns;
        }

        if (stop_sending && stats.rx_packets >= stats.tx_packets) {
            break;
        }
        if (stop_sending && cfg->timeout_ms >= 0 &&
            cur_ns - last_rx_ns >= (uint64_t)cfg->timeout_ms * 1000000ull) {
            break;
        }

        if (!did_work) {
            int wait_ms = cfg->report_ms;
            if (wait_ms > 20) {
                wait_ms = 20;
            }
            if (poll(&pfd, 1, wait_ms) < 0 && errno != EINTR) {
                perror("poll");
                break;
            }
        }
    }

    print_bench_report(&stats, start_ns, last_report_ns);
    fprintf(stdout,
            "结束: tx=%" PRIu64 " pkt/%" PRIu64 " B, rx=%" PRIu64 " pkt/%" PRIu64
            " B, lost=%" PRIu64 ", ooo=%" PRIu64 ", bad=%" PRIu64 "\n",
            stats.tx_packets,
            stats.tx_bytes,
            stats.rx_packets,
            stats.rx_bytes,
            stats.rx_lost_packets,
            stats.rx_out_of_order,
            stats.rx_bad_packets);
    fflush(stdout);

    close(fd);
}

int main(int argc, char **argv)
{
    struct config cfg;
    struct sigaction sa;

    parse_args(argc, argv, &cfg);

    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = on_signal;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    print_config(&cfg);
    if (cfg.bench) {
        run_bench_test(&cfg);
    } else {
        run_loop_test(&cfg);
    }
    return 0;
}
