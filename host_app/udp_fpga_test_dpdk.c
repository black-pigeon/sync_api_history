#define _GNU_SOURCE

#include <arpa/inet.h>
#include <errno.h>
#include <getopt.h>
#include <inttypes.h>
#include <limits.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include <rte_arp.h>
#include <rte_byteorder.h>
#include <rte_eal.h>
#include <rte_ether.h>
#include <rte_ethdev.h>
#include <rte_ip.h>
#include <rte_mbuf.h>
#include <rte_udp.h>

#define DEFAULT_PCI_ADDR "0000:01:00.0"
#define DEFAULT_LOCAL_IP "192.168.10.1"
#define DEFAULT_FPGA_IP "192.168.10.2"
#define DEFAULT_FPGA_PORT 49153
#define DEFAULT_LOCAL_PORT 49154
#define DEFAULT_PAYLOAD_SIZE 256
#define DEFAULT_COUNT 1
#define DEFAULT_TIMEOUT_MS 1000
#define DEFAULT_BENCH_DURATION_MS 5000
#define DEFAULT_REPORT_MS 1000
#define DEFAULT_MTU 9000
#define DEFAULT_NUM_MBUFS 16384
#define DEFAULT_RX_DESC 2048
#define DEFAULT_TX_DESC 2048
#define DEFAULT_MEM_CHANNELS 4
#define DEFAULT_CORELIST "1-2"
#define DEFAULT_RX_BURST 128
#define DEFAULT_TX_BURST 128
#define ARP_TIMEOUT_MS 1000
#define ADVERTISE_SETTLE_US 10000
#define MAX_RX_BURST 256
#define MAX_TX_BURST 256

#define TEST_MAGIC 0x46554450u
#define TEST_VERSION 1u
#define TEST_HEADER_SIZE 28u

#define CHDR_NET_WORD_BYTES 64u
#define CHDR_PROTO_VER 0x0100u
#define CHDR_PKT_TYPE_MGMT 0u
#define CHDR_PKT_TYPE_DATA 6u
#define CHDR_MGMT_WIDTH_512 3u
#define CHDR_MGMT_OP_ADVERTISE 1u
#define CHDR_SINK_DST_EPID 0x4000u
#define CHDR_SOURCE_CTRL_EPID 0x4001u
#define CHDR_RETURN_EPID 0x1234u
#define SOURCE_CTRL_MAGIC 0x53524345u
#define SOURCE_CTRL_VERSION 1u
#define SOURCE_CTRL_CMD_START 1u
#define SOURCE_CTRL_CMD_STOP 2u

enum test_mode {
    MODE_LOOP = 0,
    MODE_SINK,
    MODE_SOURCE
};

struct config {
    char pci_addr[32];
    char corelist[64];
    char local_ip_str[INET_ADDRSTRLEN];
    char remote_ip_str[INET_ADDRSTRLEN];
    char remote_mac_str[18];
    uint32_t local_ip;
    uint32_t remote_ip;
    uint16_t remote_port;
    uint16_t local_port;
    size_t payload_size;
    uint64_t count;
    uint64_t duration_ms;
    int timeout_ms;
    int report_ms;
    int bench;
    uint16_t mtu;
    unsigned num_mbufs;
    uint16_t rx_desc;
    uint16_t tx_desc;
    int mem_channels;
    enum test_mode mode;
    uint16_t rx_burst;
    uint16_t tx_burst;
    int bench_full_verify;
    int udp_checksum;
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

struct dpdk_ctx {
    uint16_t port_id;
    struct rte_mempool* mbuf_pool;
    struct rte_ether_addr local_mac;
    struct rte_ether_addr remote_mac;
    int remote_mac_known;
    uint32_t mbuf_data_room;
};

static volatile sig_atomic_t g_stop = 0;

static void on_signal(int signo)
{
    (void)signo;
    g_stop = 1;
}

static void usage(const char* prog)
{
    fprintf(stderr,
        "用法:\n"
        "  sudo %s [选项]\n"
        "\n"
        "说明:\n"
        "  这是一个单口 DPDK 版 100GbE CHDR 测试工具。\n"
        "  可用于 3 种模式：\n"
        "    loop   : 兼容旧回环 bitstream\n"
        "    sink   : 主机只发送，FPGA 只接收并丢弃\n"
        "    source : 主机先发 advertise/start，FPGA 主动持续回送测试流\n"
        "\n"
        "选项:\n"
        "  --mode <loop|sink|source>\n"
        "                         测试模式，默认 loop\n"
        "  --pci-addr <bdf>        DPDK 网卡 PCI 地址，默认 %s\n"
        "  --corelist <list>       DPDK EAL corelist，默认 %s\n"
        "  --mem-channels <n>      DPDK EAL 内存通道数，默认 %d\n"
        "  --local-ip <ip>         本机 100G 口 IP，默认 %s\n"
        "  --remote-ip <ip>        FPGA IP，默认 %s\n"
        "  --remote-mac <mac>      FPGA MAC，可选；不填则先发 ARP 学习\n"
        "  --remote-port <port>    FPGA UDP 端口，默认 %u\n"
        "  --local-port <port>     本地接收 UDP 端口，默认 %u\n"
        "  --payload-size <bytes>  测试负载字节数，默认 %u\n"
        "  --count <n>             功能测试回环次数，默认 %u\n"
        "  --bench                 连续收发带宽测试模式\n"
        "  --duration-ms <ms>      带宽测试持续时间，默认 %u\n"
        "  --report-ms <ms>        带宽测试统计周期，默认 %u\n"
        "  --timeout-ms <ms>       回包超时，默认 %u\n"
        "  --mtu <bytes>           网卡 MTU，默认 %u\n"
        "  --num-mbufs <n>         mbuf pool 数量，默认 %u\n"
        "  --rxd <n>               RX descriptor 数量，默认 %u\n"
        "  --txd <n>               TX descriptor 数量，默认 %u\n"
        "  --rx-burst <n>          RX burst 大小，默认 %u\n"
        "  --tx-burst <n>          TX burst 大小，默认 %u\n"
        "  --udp-checksum          发送 UDP checksum，默认关闭以提升性能\n"
        "  --full-verify           bench 模式也做完整 payload 校验\n"
        "  -h, --help              显示帮助\n"
        "\n"
        "固定测试参数:\n"
        "  sink EPID: 0x%04x\n"
        "  source ctrl EPID: 0x%04x\n"
        "  回包 EPID: 0x%04x\n"
        "  网络 CHDR 宽度: 512-bit\n",
        prog,
        DEFAULT_PCI_ADDR,
        DEFAULT_CORELIST,
        DEFAULT_MEM_CHANNELS,
        DEFAULT_LOCAL_IP,
        DEFAULT_FPGA_IP,
        DEFAULT_FPGA_PORT,
        DEFAULT_LOCAL_PORT,
        DEFAULT_PAYLOAD_SIZE,
        DEFAULT_COUNT,
        DEFAULT_BENCH_DURATION_MS,
        DEFAULT_REPORT_MS,
        DEFAULT_TIMEOUT_MS,
        DEFAULT_MTU,
        DEFAULT_NUM_MBUFS,
        DEFAULT_RX_DESC,
        DEFAULT_TX_DESC,
        DEFAULT_RX_BURST,
        DEFAULT_TX_BURST,
        CHDR_SINK_DST_EPID,
        CHDR_SOURCE_CTRL_EPID,
        CHDR_RETURN_EPID);
}

static const char* mode_to_str(enum test_mode mode)
{
    switch (mode) {
    case MODE_SINK:
        return "sink";
    case MODE_SOURCE:
        return "source";
    case MODE_LOOP:
    default:
        return "loop";
    }
}

static int parse_mode(const char* text, enum test_mode* mode)
{
    if (strcmp(text, "loop") == 0) {
        *mode = MODE_LOOP;
        return 0;
    }
    if (strcmp(text, "sink") == 0) {
        *mode = MODE_SINK;
        return 0;
    }
    if (strcmp(text, "source") == 0) {
        *mode = MODE_SOURCE;
        return 0;
    }
    return -1;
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

static int parse_u64(const char* text, uint64_t* value)
{
    char* end = NULL;
    unsigned long long parsed;

    errno  = 0;
    parsed = strtoull(text, &end, 0);
    if (errno != 0 || end == text || *end != '\0') {
        return -1;
    }

    *value = (uint64_t)parsed;
    return 0;
}

static int parse_u16(const char* text, uint16_t* value)
{
    uint64_t parsed;

    if (parse_u64(text, &parsed) != 0 || parsed > 0xffffu) {
        return -1;
    }

    *value = (uint16_t)parsed;
    return 0;
}

static int parse_size_arg(const char* text, size_t* value)
{
    uint64_t parsed;

    if (parse_u64(text, &parsed) != 0) {
        return -1;
    }

    *value = (size_t)parsed;
    return 0;
}

static void write_be16(uint8_t* p, uint16_t v)
{
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)(v & 0xffu);
}

static void write_be32(uint8_t* p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)((v >> 16) & 0xffu);
    p[2] = (uint8_t)((v >> 8) & 0xffu);
    p[3] = (uint8_t)(v & 0xffu);
}

static void write_be64(uint8_t* p, uint64_t v)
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

static void write_le64(uint8_t* p, uint64_t v)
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

static uint16_t read_be16(const uint8_t* p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | (uint16_t)p[1]);
}

static uint32_t read_be32(const uint8_t* p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8)
           | (uint32_t)p[3];
}

static uint64_t read_be64(const uint8_t* p)
{
    return ((uint64_t)p[0] << 56) | ((uint64_t)p[1] << 48) | ((uint64_t)p[2] << 40)
           | ((uint64_t)p[3] << 32) | ((uint64_t)p[4] << 24) | ((uint64_t)p[5] << 16)
           | ((uint64_t)p[6] << 8) | (uint64_t)p[7];
}

static uint64_t read_le64(const uint8_t* p)
{
    return ((uint64_t)p[7] << 56) | ((uint64_t)p[6] << 48) | ((uint64_t)p[5] << 40)
           | ((uint64_t)p[4] << 32) | ((uint64_t)p[3] << 24) | ((uint64_t)p[2] << 16)
           | ((uint64_t)p[1] << 8) | (uint64_t)p[0];
}

static void fill_pattern(uint8_t* payload, size_t payload_len, uint64_t seq)
{
    size_t i;

    for (i = 0; i < payload_len; ++i) {
        payload[i] = (uint8_t)((seq + i) & 0xffu);
    }
}

static int check_pattern(const uint8_t* payload, size_t payload_len, uint64_t seq)
{
    size_t i;

    for (i = 0; i < payload_len; ++i) {
        if (payload[i] != (uint8_t)((seq + i) & 0xffu)) {
            return -1;
        }
    }

    return 0;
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
    return ((uint64_t)(vc & 0x3fu) << 58) | ((uint64_t)(eob & 0x1u) << 57)
           | ((uint64_t)(eov & 0x1u) << 56) | ((uint64_t)(pkt_type & 0x7u) << 53)
           | ((uint64_t)(num_mdata & 0x1fu) << 48) | ((uint64_t)seq_num << 32)
           | ((uint64_t)length << 16) | (uint64_t)dst_epid;
}

static uint64_t chdr_build_mgmt_header(
    uint16_t proto_ver, uint8_t chdr_w, uint16_t num_hops, uint16_t src_epid)
{
    return ((uint64_t)proto_ver << 48) | ((uint64_t)(chdr_w & 0x7u) << 45)
           | ((uint64_t)(num_hops & 0x03ffu) << 16) | (uint64_t)src_epid;
}

static uint64_t chdr_build_mgmt_op(uint64_t op_payload, uint8_t op_code, uint8_t ops_pending)
{
    return ((op_payload & 0xffffffffffffull) << 16) | ((uint64_t)op_code << 8)
           | (uint64_t)ops_pending;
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

static size_t build_test_payload(uint8_t* buf, size_t payload_len, uint64_t seq)
{
    write_be32(buf + 0, TEST_MAGIC);
    write_be16(buf + 4, TEST_VERSION);
    write_be16(buf + 6, (uint16_t)TEST_HEADER_SIZE);
    write_be32(buf + 8, (uint32_t)payload_len);
    write_be64(buf + 12, seq);
    write_be64(buf + 20, now_ns());
    fill_pattern(buf + TEST_HEADER_SIZE, payload_len, seq);
    return TEST_HEADER_SIZE + payload_len;
}

static size_t build_chdr_advertise_512(uint8_t* buf)
{
    const size_t packet_len = 3u * CHDR_NET_WORD_BYTES;

    memset(buf, 0, packet_len);
    write_le64(
        buf + 0, chdr_build_header(0, 0, 0, CHDR_PKT_TYPE_MGMT, 0, 0, (uint16_t)packet_len, 0));
    write_le64(buf + CHDR_NET_WORD_BYTES,
        chdr_build_mgmt_header(CHDR_PROTO_VER, CHDR_MGMT_WIDTH_512, 1, CHDR_RETURN_EPID));
    write_le64(buf + 2u * CHDR_NET_WORD_BYTES, chdr_build_mgmt_op(0, CHDR_MGMT_OP_ADVERTISE, 0));
    return packet_len;
}

static size_t build_chdr_data_packet_512(
    uint8_t* buf, size_t payload_len, uint64_t seq, uint16_t dst_epid)
{
    size_t inner_len = build_test_payload(buf + CHDR_NET_WORD_BYTES, payload_len, seq);
    size_t packet_len = CHDR_NET_WORD_BYTES + inner_len;

    write_le64(buf + 0,
        chdr_build_header(0,
            0,
            0,
            CHDR_PKT_TYPE_DATA,
            0,
            (uint16_t)seq,
            (uint16_t)packet_len,
            dst_epid));
    memset(buf + 8, 0, CHDR_NET_WORD_BYTES - 8);
    return packet_len;
}

static size_t build_chdr_sink_bench_packet_512(uint8_t* buf, size_t payload_len, uint16_t dst_epid)
{
    const size_t inner_len = TEST_HEADER_SIZE + payload_len;
    const size_t packet_len = CHDR_NET_WORD_BYTES + inner_len;

    memset(buf, 0, packet_len);
    write_le64(buf + 0,
        chdr_build_header(0, 0, 0, CHDR_PKT_TYPE_DATA, 0, 0, (uint16_t)packet_len, dst_epid));
    memset(buf + 8, 0, CHDR_NET_WORD_BYTES - 8);
    return packet_len;
}

static size_t build_source_ctrl_packet_512(
    uint8_t* buf, uint16_t ctrl_cmd, size_t payload_len, uint64_t packet_limit)
{
    const size_t packet_len = CHDR_NET_WORD_BYTES + TEST_HEADER_SIZE;

    memset(buf, 0, 2u * CHDR_NET_WORD_BYTES);
    write_le64(buf + 0,
        chdr_build_header(0,
            0,
            0,
            CHDR_PKT_TYPE_DATA,
            0,
            0,
            (uint16_t)packet_len,
            CHDR_SOURCE_CTRL_EPID));
    memset(buf + 8, 0, CHDR_NET_WORD_BYTES - 8);

    write_be32(buf + CHDR_NET_WORD_BYTES + 0, SOURCE_CTRL_MAGIC);
    write_be16(buf + CHDR_NET_WORD_BYTES + 4, SOURCE_CTRL_VERSION);
    write_be16(buf + CHDR_NET_WORD_BYTES + 6, ctrl_cmd);
    write_be32(buf + CHDR_NET_WORD_BYTES + 8, (uint32_t)payload_len);
    write_be64(buf + CHDR_NET_WORD_BYTES + 12, packet_limit);
    write_be64(buf + CHDR_NET_WORD_BYTES + 20, 0);
    return packet_len;
}

static int handle_rx_payload(const uint8_t* packet,
    size_t packet_len,
    uint64_t* seq_out,
    int verify_payload,
    char* errbuf,
    size_t errbuf_len)
{
    uint16_t test_hdr_len;
    uint32_t test_payload_len;
    uint64_t test_seq;
    uint64_t chdr_header;

    if (packet_len < CHDR_NET_WORD_BYTES + TEST_HEADER_SIZE) {
        snprintf(errbuf, errbuf_len, "回包过短: %zu", packet_len);
        return -1;
    }

    chdr_header = read_le64(packet);
    if (chdr_get_pkt_type(chdr_header) != CHDR_PKT_TYPE_DATA
        || chdr_get_num_mdata(chdr_header) != 0
        || chdr_get_dst_epid(chdr_header) != CHDR_RETURN_EPID) {
        snprintf(errbuf, errbuf_len, "CHDR 头非法");
        return -1;
    }

    if (read_be32(packet + CHDR_NET_WORD_BYTES + 0) != TEST_MAGIC
        || read_be16(packet + CHDR_NET_WORD_BYTES + 4) != TEST_VERSION) {
        snprintf(errbuf, errbuf_len, "测试头 magic/version 不匹配");
        return -1;
    }

    test_hdr_len     = read_be16(packet + CHDR_NET_WORD_BYTES + 6);
    test_payload_len = read_be32(packet + CHDR_NET_WORD_BYTES + 8);
    test_seq         = read_be64(packet + CHDR_NET_WORD_BYTES + 12);

    if (test_hdr_len != TEST_HEADER_SIZE
        || packet_len != CHDR_NET_WORD_BYTES + test_hdr_len + test_payload_len) {
        snprintf(errbuf, errbuf_len, "测试头或长度非法");
        return -1;
    }

    if (chdr_get_seq_num(chdr_header) != (uint16_t)test_seq
        || chdr_get_length(chdr_header) != packet_len) {
        snprintf(errbuf, errbuf_len, "CHDR seq/length 不匹配");
        return -1;
    }

    if (verify_payload) {
        if (check_pattern(packet + CHDR_NET_WORD_BYTES + test_hdr_len, test_payload_len, test_seq)
            != 0) {
            snprintf(errbuf, errbuf_len, "测试负载 pattern 校验失败");
            return -1;
        }
    }

    *seq_out = test_seq;
    return 0;
}

static int parse_ipv4(const char* text, uint32_t* value)
{
    struct in_addr addr;

    if (inet_pton(AF_INET, text, &addr) != 1) {
        return -1;
    }

    *value = addr.s_addr;
    return 0;
}

static int parse_mac_addr(const char* text, struct rte_ether_addr* mac)
{
    unsigned int b[6];

    if (sscanf(text, "%2x:%2x:%2x:%2x:%2x:%2x",
            &b[0], &b[1], &b[2], &b[3], &b[4], &b[5])
        != 6) {
        return -1;
    }

    for (int i = 0; i < 6; ++i) {
        mac->addr_bytes[i] = (uint8_t)b[i];
    }
    return 0;
}

static void mac_to_str(const struct rte_ether_addr* mac, char* buf, size_t len)
{
    snprintf(buf, len, "%02x:%02x:%02x:%02x:%02x:%02x", mac->addr_bytes[0],
        mac->addr_bytes[1], mac->addr_bytes[2], mac->addr_bytes[3], mac->addr_bytes[4],
        mac->addr_bytes[5]);
}

static void parse_args(int argc, char** argv, struct config* cfg)
{
    static const struct option long_opts[] = {
        {"mode", required_argument, NULL, 19},
        {"pci-addr", required_argument, NULL, 1},
        {"corelist", required_argument, NULL, 2},
        {"mem-channels", required_argument, NULL, 3},
        {"local-ip", required_argument, NULL, 4},
        {"remote-ip", required_argument, NULL, 5},
        {"remote-mac", required_argument, NULL, 6},
        {"remote-port", required_argument, NULL, 7},
        {"local-port", required_argument, NULL, 8},
        {"payload-size", required_argument, NULL, 9},
        {"count", required_argument, NULL, 10},
        {"bench", no_argument, NULL, 11},
        {"duration-ms", required_argument, NULL, 12},
        {"report-ms", required_argument, NULL, 13},
        {"timeout-ms", required_argument, NULL, 14},
        {"mtu", required_argument, NULL, 15},
        {"num-mbufs", required_argument, NULL, 16},
        {"rxd", required_argument, NULL, 17},
        {"txd", required_argument, NULL, 18},
        {"rx-burst", required_argument, NULL, 20},
        {"tx-burst", required_argument, NULL, 21},
        {"full-verify", no_argument, NULL, 22},
        {"udp-checksum", no_argument, NULL, 23},
        {"help", no_argument, NULL, 'h'},
        {0, 0, 0, 0}
    };
    int opt;
    int count_set    = 0;
    int duration_set = 0;

    memset(cfg, 0, sizeof(*cfg));
    snprintf(cfg->pci_addr, sizeof(cfg->pci_addr), "%s", DEFAULT_PCI_ADDR);
    snprintf(cfg->corelist, sizeof(cfg->corelist), "%s", DEFAULT_CORELIST);
    snprintf(cfg->local_ip_str, sizeof(cfg->local_ip_str), "%s", DEFAULT_LOCAL_IP);
    snprintf(cfg->remote_ip_str, sizeof(cfg->remote_ip_str), "%s", DEFAULT_FPGA_IP);
    cfg->mode         = MODE_LOOP;
    cfg->remote_port  = DEFAULT_FPGA_PORT;
    cfg->local_port   = DEFAULT_LOCAL_PORT;
    cfg->payload_size = DEFAULT_PAYLOAD_SIZE;
    cfg->count        = DEFAULT_COUNT;
    cfg->duration_ms  = 0;
    cfg->timeout_ms   = DEFAULT_TIMEOUT_MS;
    cfg->report_ms    = DEFAULT_REPORT_MS;
    cfg->mtu          = DEFAULT_MTU;
    cfg->num_mbufs    = DEFAULT_NUM_MBUFS;
    cfg->rx_desc      = DEFAULT_RX_DESC;
    cfg->tx_desc      = DEFAULT_TX_DESC;
    cfg->mem_channels = DEFAULT_MEM_CHANNELS;
    cfg->rx_burst     = DEFAULT_RX_BURST;
    cfg->tx_burst     = DEFAULT_TX_BURST;
    cfg->udp_checksum = 0;

    while ((opt = getopt_long(argc, argv, "h", long_opts, NULL)) != -1) {
        switch (opt) {
        case 'h':
            usage(argv[0]);
            exit(EXIT_SUCCESS);
        case 19:
            if (parse_mode(optarg, &cfg->mode) != 0) {
                fprintf(stderr, "非法 mode: %s\n", optarg);
                exit(EXIT_FAILURE);
            }
            break;
        case 1:
            snprintf(cfg->pci_addr, sizeof(cfg->pci_addr), "%s", optarg);
            break;
        case 2:
            snprintf(cfg->corelist, sizeof(cfg->corelist), "%s", optarg);
            break;
        case 3: {
            uint64_t tmp;
            if (parse_u64(optarg, &tmp) != 0 || tmp == 0 || tmp > INT_MAX) {
                fprintf(stderr, "非法 mem-channels: %s\n", optarg);
                exit(EXIT_FAILURE);
            }
            cfg->mem_channels = (int)tmp;
            break;
        }
        case 4:
            snprintf(cfg->local_ip_str, sizeof(cfg->local_ip_str), "%s", optarg);
            break;
        case 5:
            snprintf(cfg->remote_ip_str, sizeof(cfg->remote_ip_str), "%s", optarg);
            break;
        case 6:
            snprintf(cfg->remote_mac_str, sizeof(cfg->remote_mac_str), "%s", optarg);
            break;
        case 7:
            if (parse_u16(optarg, &cfg->remote_port) != 0) {
                fprintf(stderr, "非法 remote-port: %s\n", optarg);
                exit(EXIT_FAILURE);
            }
            break;
        case 8:
            if (parse_u16(optarg, &cfg->local_port) != 0) {
                fprintf(stderr, "非法 local-port: %s\n", optarg);
                exit(EXIT_FAILURE);
            }
            break;
        case 9:
            if (parse_size_arg(optarg, &cfg->payload_size) != 0) {
                fprintf(stderr, "非法 payload-size: %s\n", optarg);
                exit(EXIT_FAILURE);
            }
            break;
        case 10:
            if (parse_u64(optarg, &cfg->count) != 0 || cfg->count == 0) {
                fprintf(stderr, "非法 count: %s\n", optarg);
                exit(EXIT_FAILURE);
            }
            count_set = 1;
            break;
        case 11:
            cfg->bench = 1;
            break;
        case 12:
            if (parse_u64(optarg, &cfg->duration_ms) != 0) {
                fprintf(stderr, "非法 duration-ms: %s\n", optarg);
                exit(EXIT_FAILURE);
            }
            duration_set = 1;
            break;
        case 13: {
            uint64_t tmp;
            if (parse_u64(optarg, &tmp) != 0 || tmp == 0 || tmp > INT_MAX) {
                fprintf(stderr, "非法 report-ms: %s\n", optarg);
                exit(EXIT_FAILURE);
            }
            cfg->report_ms = (int)tmp;
            break;
        }
        case 14: {
            uint64_t tmp;
            if (parse_u64(optarg, &tmp) != 0 || tmp > INT_MAX) {
                fprintf(stderr, "非法 timeout-ms: %s\n", optarg);
                exit(EXIT_FAILURE);
            }
            cfg->timeout_ms = (int)tmp;
            break;
        }
        case 15: {
            uint64_t tmp;
            if (parse_u64(optarg, &tmp) != 0 || tmp < 1500 || tmp > UINT16_MAX) {
                fprintf(stderr, "非法 mtu: %s\n", optarg);
                exit(EXIT_FAILURE);
            }
            cfg->mtu = (uint16_t)tmp;
            break;
        }
        case 16: {
            uint64_t tmp;
            if (parse_u64(optarg, &tmp) != 0 || tmp < 1024 || tmp > UINT_MAX) {
                fprintf(stderr, "非法 num-mbufs: %s\n", optarg);
                exit(EXIT_FAILURE);
            }
            cfg->num_mbufs = (unsigned)tmp;
            break;
        }
        case 17: {
            uint64_t tmp;
            if (parse_u64(optarg, &tmp) != 0 || tmp < 64 || tmp > UINT16_MAX) {
                fprintf(stderr, "非法 rxd: %s\n", optarg);
                exit(EXIT_FAILURE);
            }
            cfg->rx_desc = (uint16_t)tmp;
            break;
        }
        case 18: {
            uint64_t tmp;
            if (parse_u64(optarg, &tmp) != 0 || tmp < 64 || tmp > UINT16_MAX) {
                fprintf(stderr, "非法 txd: %s\n", optarg);
                exit(EXIT_FAILURE);
            }
            cfg->tx_desc = (uint16_t)tmp;
            break;
        }
        case 20: {
            uint64_t tmp;
            if (parse_u64(optarg, &tmp) != 0 || tmp == 0 || tmp > MAX_RX_BURST) {
                fprintf(stderr, "非法 rx-burst: %s\n", optarg);
                exit(EXIT_FAILURE);
            }
            cfg->rx_burst = (uint16_t)tmp;
            break;
        }
        case 21: {
            uint64_t tmp;
            if (parse_u64(optarg, &tmp) != 0 || tmp == 0 || tmp > MAX_TX_BURST) {
                fprintf(stderr, "非法 tx-burst: %s\n", optarg);
                exit(EXIT_FAILURE);
            }
            cfg->tx_burst = (uint16_t)tmp;
            break;
        }
        case 22:
            cfg->bench_full_verify = 1;
            break;
        case 23:
            cfg->udp_checksum = 1;
            break;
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

    if (parse_ipv4(cfg->local_ip_str, &cfg->local_ip) != 0) {
        fprintf(stderr, "非法 local-ip: %s\n", cfg->local_ip_str);
        exit(EXIT_FAILURE);
    }
    if (parse_ipv4(cfg->remote_ip_str, &cfg->remote_ip) != 0) {
        fprintf(stderr, "非法 remote-ip: %s\n", cfg->remote_ip_str);
        exit(EXIT_FAILURE);
    }

    const size_t max_payload = (size_t)cfg->mtu - sizeof(struct rte_ether_hdr)
                               - sizeof(struct rte_ipv4_hdr) - sizeof(struct rte_udp_hdr)
                               - CHDR_NET_WORD_BYTES - TEST_HEADER_SIZE;
    if (cfg->payload_size > max_payload) {
        fprintf(stderr, "payload-size 最大为 %zu (当前 MTU=%u)\n", max_payload, cfg->mtu);
        exit(EXIT_FAILURE);
    }
}

static void print_config(const struct config* cfg)
{
    fprintf(stdout,
        "配置: mode=%s pci=%s corelist=%s local=%s:%u remote=%s:%u remote_mac=%s payload=%zu "
        "count=%" PRIu64 " duration_ms=%" PRIu64 " timeout_ms=%d report_ms=%d mtu=%u "
        "mbufs=%u rxd=%u txd=%u rx_burst=%u tx_burst=%u bench=%s full_verify=%s udp_cksum=%s\n",
        mode_to_str(cfg->mode),
        cfg->pci_addr,
        cfg->corelist,
        cfg->local_ip_str,
        cfg->local_port,
        cfg->remote_ip_str,
        cfg->remote_port,
        cfg->remote_mac_str[0] ? cfg->remote_mac_str : "(arp)",
        cfg->payload_size,
        cfg->count,
        cfg->duration_ms,
        cfg->timeout_ms,
        cfg->report_ms,
        cfg->mtu,
        cfg->num_mbufs,
        cfg->rx_desc,
        cfg->tx_desc,
        cfg->rx_burst,
        cfg->tx_burst,
        cfg->bench ? "yes" : "no",
        cfg->bench_full_verify ? "yes" : "no",
        cfg->udp_checksum ? "yes" : "no");
}

static void update_rx_seq_stats(struct bench_stats* stats, uint64_t seq)
{
    if (!stats->seen_seq) {
        stats->expected_seq = seq + 1;
        stats->seen_seq     = 1;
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

static void print_bench_report(
    const struct bench_stats* stats, uint64_t start_ns, uint64_t last_report_ns)
{
    uint64_t cur_ns = now_ns();
    double total_s  = (double)(cur_ns - start_ns) / 1e9;
    double window_s = (double)(cur_ns - last_report_ns) / 1e9;
    static uint64_t last_tx_packets = 0;
    static uint64_t last_tx_bytes   = 0;
    static uint64_t last_rx_packets = 0;
    static uint64_t last_rx_bytes   = 0;
    uint64_t window_tx_packets      = stats->tx_packets - last_tx_packets;
    uint64_t window_tx_bytes        = stats->tx_bytes - last_tx_bytes;
    uint64_t window_rx_packets      = stats->rx_packets - last_rx_packets;
    uint64_t window_rx_bytes        = stats->rx_bytes - last_rx_bytes;
    double tx_mbps = window_s > 0.0 ? ((double)window_tx_bytes * 8.0) / window_s / 1e6 : 0.0;
    double rx_mbps = window_s > 0.0 ? ((double)window_rx_bytes * 8.0) / window_s / 1e6 : 0.0;
    double tx_pps  = window_s > 0.0 ? (double)window_tx_packets / window_s : 0.0;
    double rx_pps  = window_s > 0.0 ? (double)window_rx_packets / window_s : 0.0;

    fprintf(stdout,
        "[bench-dpdk] t=%.3f s, tx=%" PRIu64 " pkt/%" PRIu64 " B, rx=%" PRIu64
        " pkt/%" PRIu64
        " B, tx_rate=%.3f Mbit/s, rx_rate=%.3f Mbit/s, tx_pps=%.0f, rx_pps=%.0f, "
        "lost=%" PRIu64 ", ooo=%" PRIu64 ", bad=%" PRIu64 "\n",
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
    last_tx_bytes   = stats->tx_bytes;
    last_rx_packets = stats->rx_packets;
    last_rx_bytes   = stats->rx_bytes;
}

static uint32_t calc_mbuf_data_room(const struct config* cfg)
{
    const uint32_t frame_bytes = (uint32_t)cfg->mtu + (uint32_t)sizeof(struct rte_ether_hdr)
                                 + (uint32_t)RTE_ETHER_CRC_LEN + 256u;
    const uint32_t data_room = (uint32_t)RTE_PKTMBUF_HEADROOM + frame_bytes;

    return data_room > RTE_MBUF_DEFAULT_BUF_SIZE ? data_room : RTE_MBUF_DEFAULT_BUF_SIZE;
}

static uint16_t find_port_id_by_name(const char* name)
{
    uint16_t port_id;
    char port_name[RTE_ETH_NAME_MAX_LEN];

    RTE_ETH_FOREACH_DEV(port_id)
    {
        if (rte_eth_dev_get_name_by_port(port_id, port_name) == 0 && strcmp(port_name, name) == 0) {
            return port_id;
        }
    }

    return RTE_MAX_ETHPORTS;
}

static void dpdk_init(struct dpdk_ctx* ctx, const struct config* cfg)
{
    char mem_channels_str[16];
    char* eal_argv[8];
    int eal_argc = 0;
    int rc;
    struct rte_eth_conf port_conf;
    uint16_t actual_mtu = 0;

    snprintf(mem_channels_str, sizeof(mem_channels_str), "%d", cfg->mem_channels);
    eal_argv[eal_argc++] = (char*)"udp_fpga_test_dpdk";
    eal_argv[eal_argc++] = (char*)"-l";
    eal_argv[eal_argc++] = (char*)cfg->corelist;
    eal_argv[eal_argc++] = (char*)"-n";
    eal_argv[eal_argc++] = mem_channels_str;
    eal_argv[eal_argc++] = (char*)"-a";
    eal_argv[eal_argc++] = (char*)cfg->pci_addr;
    eal_argv[eal_argc++] = (char*)"--iova-mode=pa";

    rc = rte_eal_init(eal_argc, eal_argv);
    if (rc < 0) {
        rte_exit(EXIT_FAILURE, "rte_eal_init failed\n");
    }

    ctx->port_id = find_port_id_by_name(cfg->pci_addr);
    if (ctx->port_id == RTE_MAX_ETHPORTS) {
        rte_exit(EXIT_FAILURE, "未找到 DPDK 端口: %s\n", cfg->pci_addr);
    }

    memset(&port_conf, 0, sizeof(port_conf));
#if defined(RTE_ETH_RX_OFFLOAD_JUMBO_FRAME)
    port_conf.rxmode.offloads |= RTE_ETH_RX_OFFLOAD_JUMBO_FRAME;
#elif defined(DEV_RX_OFFLOAD_JUMBO_FRAME)
    port_conf.rxmode.offloads |= DEV_RX_OFFLOAD_JUMBO_FRAME;
#endif
#if RTE_VER_YEAR > 21 || (RTE_VER_YEAR == 21 && RTE_VER_MONTH == 11)
    port_conf.rxmode.mtu = cfg->mtu;
#else
    port_conf.rxmode.max_rx_pkt_len =
        (uint32_t)cfg->mtu + (uint32_t)sizeof(struct rte_ether_hdr) + (uint32_t)RTE_ETHER_CRC_LEN;
#endif
    rc = rte_eth_dev_configure(ctx->port_id, 1, 1, &port_conf);
    if (rc != 0) {
        rte_exit(EXIT_FAILURE, "rte_eth_dev_configure failed: %d\n", rc);
    }

    rc = rte_eth_dev_set_mtu(ctx->port_id, cfg->mtu);
    if (rc != 0) {
        fprintf(stderr, "警告: 设置 MTU=%u 失败，继续使用当前 MTU\n", cfg->mtu);
    }

    ctx->mbuf_data_room = calc_mbuf_data_room(cfg);
    ctx->mbuf_pool = rte_pktmbuf_pool_create("udp_fpga_test_dpdk_pool", cfg->num_mbufs, 256, 0,
        ctx->mbuf_data_room, rte_socket_id());
    if (!ctx->mbuf_pool) {
        rte_exit(EXIT_FAILURE, "rte_pktmbuf_pool_create failed (data_room=%u)\n",
            ctx->mbuf_data_room);
    }

    rc = rte_eth_rx_queue_setup(
        ctx->port_id, 0, cfg->rx_desc, rte_eth_dev_socket_id(ctx->port_id), NULL, ctx->mbuf_pool);
    if (rc != 0) {
        rte_exit(EXIT_FAILURE, "rte_eth_rx_queue_setup failed: %d\n", rc);
    }

    rc = rte_eth_tx_queue_setup(
        ctx->port_id, 0, cfg->tx_desc, rte_eth_dev_socket_id(ctx->port_id), NULL);
    if (rc != 0) {
        rte_exit(EXIT_FAILURE, "rte_eth_tx_queue_setup failed: %d\n", rc);
    }

    rc = rte_eth_dev_start(ctx->port_id);
    if (rc != 0) {
        rte_exit(EXIT_FAILURE, "rte_eth_dev_start failed: %d\n", rc);
    }

    rte_eth_macaddr_get(ctx->port_id, &ctx->local_mac);
    if (rte_eth_dev_get_mtu(ctx->port_id, &actual_mtu) == 0) {
        fprintf(stdout, "DPDK 端口实际 MTU: %u, mbuf_data_room=%u\n", actual_mtu, ctx->mbuf_data_room);
        fflush(stdout);
    }
}

static void dpdk_close(struct dpdk_ctx* ctx)
{
    rte_eth_dev_stop(ctx->port_id);
    rte_eth_dev_close(ctx->port_id);
}

static uint16_t build_udp_frame_template(const struct dpdk_ctx* ctx,
    const struct config* cfg,
    const struct rte_ether_addr* dst_mac,
    const uint8_t* payload,
    uint16_t payload_len,
    uint8_t* frame_buf)
{
    uint16_t total_len = (uint16_t)(sizeof(struct rte_ether_hdr) + sizeof(struct rte_ipv4_hdr)
        + sizeof(struct rte_udp_hdr) + payload_len);
    struct rte_ether_hdr* eth = (struct rte_ether_hdr*)frame_buf;
    struct rte_ipv4_hdr* ip   = (struct rte_ipv4_hdr*)(eth + 1);
    struct rte_udp_hdr* udp   = (struct rte_udp_hdr*)(ip + 1);

    rte_ether_addr_copy(dst_mac, &eth->dst_addr);
    rte_ether_addr_copy(&ctx->local_mac, &eth->src_addr);
    eth->ether_type = rte_cpu_to_be_16(RTE_ETHER_TYPE_IPV4);

    memset(ip, 0, sizeof(*ip));
    ip->version_ihl    = RTE_IPV4_VHL_DEF;
    ip->type_of_service = 0;
    ip->total_length   = rte_cpu_to_be_16(
        (uint16_t)(sizeof(struct rte_ipv4_hdr) + sizeof(struct rte_udp_hdr) + payload_len));
    ip->packet_id      = 0;
    ip->fragment_offset = 0;
    ip->time_to_live   = 64;
    ip->next_proto_id  = IPPROTO_UDP;
    ip->src_addr       = cfg->local_ip;
    ip->dst_addr       = cfg->remote_ip;
    ip->hdr_checksum   = rte_ipv4_cksum(ip);

    udp->src_port    = rte_cpu_to_be_16(cfg->local_port);
    udp->dst_port    = rte_cpu_to_be_16(cfg->remote_port);
    udp->dgram_len   = rte_cpu_to_be_16((uint16_t)(sizeof(struct rte_udp_hdr) + payload_len));
    udp->dgram_cksum = 0;

    memcpy((uint8_t*)(udp + 1), payload, payload_len);
    if (cfg->udp_checksum) {
        udp->dgram_cksum = rte_ipv4_udptcp_cksum(ip, udp);
    }

    return total_len;
}

static struct rte_mbuf* alloc_frame_mbuf(
    struct dpdk_ctx* ctx, const uint8_t* frame_buf, uint16_t frame_len)
{
    struct rte_mbuf* mbuf = rte_pktmbuf_alloc(ctx->mbuf_pool);
    uint8_t* data;

    if (!mbuf) {
        fprintf(stderr, "mbuf 分配失败，请尝试增大 --num-mbufs\n");
        return NULL;
    }

    data = (uint8_t*)rte_pktmbuf_append(mbuf, frame_len);
    if (!data) {
        fprintf(stderr, "mbuf data room 不足: total_len=%u data_room=%u\n", frame_len,
            ctx->mbuf_data_room);
        rte_pktmbuf_free(mbuf);
        return NULL;
    }

    memcpy(data, frame_buf, frame_len);
    return mbuf;
}

static struct rte_mbuf* alloc_udp_mbuf(struct dpdk_ctx* ctx, const struct config* cfg,
    const struct rte_ether_addr* dst_mac, const uint8_t* payload, uint16_t payload_len)
{
    struct rte_mbuf* mbuf = rte_pktmbuf_alloc(ctx->mbuf_pool);
    uint16_t total_len    = (uint16_t)(sizeof(struct rte_ether_hdr) + sizeof(struct rte_ipv4_hdr)
        + sizeof(struct rte_udp_hdr) + payload_len);
    uint8_t* data;
    struct rte_ether_hdr* eth;
    struct rte_ipv4_hdr* ip;
    struct rte_udp_hdr* udp;

    if (!mbuf) {
        fprintf(stderr, "mbuf 分配失败，请尝试增大 --num-mbufs\n");
        return NULL;
    }

    data = (uint8_t*)rte_pktmbuf_append(mbuf, total_len);
    if (!data) {
        fprintf(stderr,
            "mbuf data room 不足: total_len=%u data_room=%u mtu=%u payload=%u\n",
            total_len,
            ctx->mbuf_data_room,
            cfg->mtu,
            payload_len);
        rte_pktmbuf_free(mbuf);
        return NULL;
    }

    eth = (struct rte_ether_hdr*)data;
    ip  = (struct rte_ipv4_hdr*)(eth + 1);
    udp = (struct rte_udp_hdr*)(ip + 1);

    rte_ether_addr_copy(dst_mac, &eth->dst_addr);
    rte_ether_addr_copy(&ctx->local_mac, &eth->src_addr);
    eth->ether_type = rte_cpu_to_be_16(RTE_ETHER_TYPE_IPV4);

    memset(ip, 0, sizeof(*ip));
    ip->version_ihl   = RTE_IPV4_VHL_DEF;
    ip->type_of_service = 0;
    ip->total_length  = rte_cpu_to_be_16((uint16_t)(sizeof(struct rte_ipv4_hdr)
        + sizeof(struct rte_udp_hdr) + payload_len));
    ip->packet_id     = 0;
    ip->fragment_offset = 0;
    ip->time_to_live  = 64;
    ip->next_proto_id = IPPROTO_UDP;
    ip->src_addr      = cfg->local_ip;
    ip->dst_addr      = cfg->remote_ip;
    ip->hdr_checksum  = rte_ipv4_cksum(ip);

    udp->src_port    = rte_cpu_to_be_16(cfg->local_port);
    udp->dst_port    = rte_cpu_to_be_16(cfg->remote_port);
    udp->dgram_len   = rte_cpu_to_be_16((uint16_t)(sizeof(struct rte_udp_hdr) + payload_len));
    udp->dgram_cksum = 0;

    memcpy((uint8_t*)(udp + 1), payload, payload_len);
    if (cfg->udp_checksum) {
        udp->dgram_cksum = rte_ipv4_udptcp_cksum(ip, udp);
    }

    return mbuf;
}

static int tx_single_packet(struct dpdk_ctx* ctx, struct rte_mbuf* mbuf)
{
    struct rte_mbuf* pkts[1];

    pkts[0] = mbuf;
    if (rte_eth_tx_burst(ctx->port_id, 0, pkts, 1) != 1) {
        rte_pktmbuf_free(mbuf);
        return -1;
    }

    return 0;
}

static int send_arp_request(struct dpdk_ctx* ctx, const struct config* cfg)
{
    struct rte_mbuf* mbuf = rte_pktmbuf_alloc(ctx->mbuf_pool);
    struct rte_ether_hdr* eth;
    struct rte_arp_hdr* arp;
    uint8_t* data;

    if (!mbuf) {
        return -1;
    }

    data = (uint8_t*)rte_pktmbuf_append(
        mbuf, sizeof(struct rte_ether_hdr) + sizeof(struct rte_arp_hdr));
    if (!data) {
        rte_pktmbuf_free(mbuf);
        return -1;
    }

    eth = (struct rte_ether_hdr*)data;
    arp = (struct rte_arp_hdr*)(eth + 1);

    memset(eth->dst_addr.addr_bytes, 0xff, RTE_ETHER_ADDR_LEN);
    rte_ether_addr_copy(&ctx->local_mac, &eth->src_addr);
    eth->ether_type = rte_cpu_to_be_16(RTE_ETHER_TYPE_ARP);

    memset(arp, 0, sizeof(*arp));
    arp->arp_hardware = rte_cpu_to_be_16(RTE_ARP_HRD_ETHER);
    arp->arp_protocol = rte_cpu_to_be_16(RTE_ETHER_TYPE_IPV4);
    arp->arp_hlen     = RTE_ETHER_ADDR_LEN;
    arp->arp_plen     = sizeof(uint32_t);
    arp->arp_opcode   = rte_cpu_to_be_16(RTE_ARP_OP_REQUEST);
    rte_ether_addr_copy(&ctx->local_mac, &arp->arp_data.arp_sha);
    arp->arp_data.arp_sip = cfg->local_ip;
    memset(&arp->arp_data.arp_tha, 0, sizeof(arp->arp_data.arp_tha));
    arp->arp_data.arp_tip = cfg->remote_ip;

    return tx_single_packet(ctx, mbuf);
}

static int arp_resolve(struct dpdk_ctx* ctx, const struct config* cfg)
{
    struct rte_mbuf* rx_pkts[MAX_RX_BURST];
    uint64_t start_ns = now_ns();

    if (send_arp_request(ctx, cfg) != 0) {
        fprintf(stderr, "发送 ARP 请求失败\n");
        return -1;
    }

    while ((now_ns() - start_ns) < (uint64_t)ARP_TIMEOUT_MS * 1000000ull && !g_stop) {
        uint16_t n = rte_eth_rx_burst(ctx->port_id, 0, rx_pkts, cfg->rx_burst);

        for (uint16_t i = 0; i < n; ++i) {
            struct rte_mbuf* mbuf       = rx_pkts[i];
            struct rte_ether_hdr* eth   = rte_pktmbuf_mtod(mbuf, struct rte_ether_hdr*);
            if (eth->ether_type == rte_cpu_to_be_16(RTE_ETHER_TYPE_ARP)) {
                struct rte_arp_hdr* arp = (struct rte_arp_hdr*)(eth + 1);
                if (arp->arp_opcode == rte_cpu_to_be_16(RTE_ARP_OP_REPLY)
                    && arp->arp_data.arp_sip == cfg->remote_ip) {
                    rte_ether_addr_copy(&arp->arp_data.arp_sha, &ctx->remote_mac);
                    ctx->remote_mac_known = 1;
                    rte_pktmbuf_free(mbuf);
                    for (++i; i < n; ++i) {
                        rte_pktmbuf_free(rx_pkts[i]);
                    }
                    return 0;
                }
            }
            rte_pktmbuf_free(mbuf);
        }

        usleep(1000);
    }

    return -1;
}

static int packet_matches_rx(const struct config* cfg, struct rte_mbuf* mbuf, const uint8_t** payload,
    uint16_t* payload_len)
{
    struct rte_ether_hdr* eth;
    struct rte_ipv4_hdr* ip;
    struct rte_udp_hdr* udp;

    if (rte_pktmbuf_data_len(mbuf)
        < sizeof(struct rte_ether_hdr) + sizeof(struct rte_ipv4_hdr) + sizeof(struct rte_udp_hdr)) {
        return 0;
    }

    eth = rte_pktmbuf_mtod(mbuf, struct rte_ether_hdr*);
    if (eth->ether_type != rte_cpu_to_be_16(RTE_ETHER_TYPE_IPV4)) {
        return 0;
    }

    ip = (struct rte_ipv4_hdr*)(eth + 1);
    if (ip->next_proto_id != IPPROTO_UDP || ip->dst_addr != cfg->local_ip) {
        return 0;
    }

    udp = (struct rte_udp_hdr*)(ip + 1);
    if (udp->dst_port != rte_cpu_to_be_16(cfg->local_port)) {
        return 0;
    }

    *payload_len = (uint16_t)(rte_be_to_cpu_16(udp->dgram_len) - sizeof(struct rte_udp_hdr));
    *payload     = (const uint8_t*)(udp + 1);
    return 1;
}

static int receive_expected_seq(
    struct dpdk_ctx* ctx, const struct config* cfg, uint64_t expect_seq)
{
    uint64_t start_ns = now_ns();
    struct rte_mbuf* rx_pkts[MAX_RX_BURST];

    while ((now_ns() - start_ns) < (uint64_t)cfg->timeout_ms * 1000000ull && !g_stop) {
        uint16_t n = rte_eth_rx_burst(ctx->port_id, 0, rx_pkts, cfg->rx_burst);

        for (uint16_t i = 0; i < n; ++i) {
            const uint8_t* payload = NULL;
            uint16_t payload_len   = 0;
            struct rte_mbuf* mbuf  = rx_pkts[i];
            char errbuf[256];
            uint64_t seq;

            if (!packet_matches_rx(cfg, mbuf, &payload, &payload_len)) {
                rte_pktmbuf_free(mbuf);
                continue;
            }

            if (handle_rx_payload(payload, payload_len, &seq, 1, errbuf, sizeof(errbuf)) != 0) {
                fprintf(stderr, "忽略异常回包: %s\n", errbuf);
                rte_pktmbuf_free(mbuf);
                continue;
            }

            rte_pktmbuf_free(mbuf);
            if (seq != expect_seq) {
                fprintf(stderr, "收到非预期回包: got=%" PRIu64 " expect=%" PRIu64 "\n", seq,
                    expect_seq);
                return -1;
            }
            return 0;
        }

        usleep(1000);
    }

    return -1;
}

static void ensure_remote_mac(struct dpdk_ctx* ctx, const struct config* cfg)
{
    if (ctx->remote_mac_known) {
        return;
    }

    if (cfg->remote_mac_str[0]) {
        if (parse_mac_addr(cfg->remote_mac_str, &ctx->remote_mac) != 0) {
            fprintf(stderr, "非法 remote-mac: %s\n", cfg->remote_mac_str);
            exit(EXIT_FAILURE);
        }
        ctx->remote_mac_known = 1;
        return;
    }

    if (arp_resolve(ctx, cfg) != 0) {
        fprintf(stderr, "ARP 学习失败，请确认 FPGA 端链路/IP 正常，或显式指定 --remote-mac\n");
        exit(EXIT_FAILURE);
    }
}

static void send_advertise(struct dpdk_ctx* ctx, const struct config* cfg, uint8_t* payload)
{
    size_t len = build_chdr_advertise_512(payload);
    struct rte_mbuf* mbuf = alloc_udp_mbuf(ctx, cfg, &ctx->remote_mac, payload, (uint16_t)len);

    if (!mbuf || tx_single_packet(ctx, mbuf) != 0) {
        fprintf(stderr, "发送 advertise 失败\n");
        exit(EXIT_FAILURE);
    }

    fprintf(stdout, "已发送 advertise: bytes=%zu src_epid=0x%04x local_port=%u\n", len,
        CHDR_RETURN_EPID, cfg->local_port);
    fflush(stdout);
}

static void send_source_ctrl(struct dpdk_ctx* ctx,
    const struct config* cfg,
    uint16_t ctrl_cmd,
    size_t payload_len,
    uint64_t packet_limit,
    uint8_t* payload)
{
    size_t len = build_source_ctrl_packet_512(payload, ctrl_cmd, payload_len, packet_limit);
    struct rte_mbuf* mbuf = alloc_udp_mbuf(ctx, cfg, &ctx->remote_mac, payload, (uint16_t)len);

    if (!mbuf || tx_single_packet(ctx, mbuf) != 0) {
        fprintf(stderr, "发送 source 控制包失败: cmd=%u\n", ctrl_cmd);
        exit(EXIT_FAILURE);
    }

    fprintf(stdout,
        "已发送 source 控制: cmd=%s payload=%zu packet_limit=%" PRIu64 " bytes=%zu\n",
        ctrl_cmd == SOURCE_CTRL_CMD_START ? "start" : "stop",
        payload_len,
        packet_limit,
        len);
    fflush(stdout);
}

static void print_tx_bench_report(
    const struct bench_stats* stats, uint64_t start_ns, uint64_t last_report_ns)
{
    uint64_t cur_ns = now_ns();
    double total_s  = (double)(cur_ns - start_ns) / 1e9;
    double window_s = (double)(cur_ns - last_report_ns) / 1e9;
    static uint64_t last_tx_packets = 0;
    static uint64_t last_tx_bytes   = 0;
    uint64_t window_tx_packets      = stats->tx_packets - last_tx_packets;
    uint64_t window_tx_bytes        = stats->tx_bytes - last_tx_bytes;
    double tx_mbps = window_s > 0.0 ? ((double)window_tx_bytes * 8.0) / window_s / 1e6 : 0.0;
    double tx_pps  = window_s > 0.0 ? (double)window_tx_packets / window_s : 0.0;

    fprintf(stdout,
        "[bench-dpdk-tx] t=%.3f s, tx=%" PRIu64 " pkt/%" PRIu64
        " B, tx_rate=%.3f Mbit/s, tx_pps=%.0f\n",
        total_s,
        stats->tx_packets,
        stats->tx_bytes,
        tx_mbps,
        tx_pps);
    fflush(stdout);

    last_tx_packets = stats->tx_packets;
    last_tx_bytes   = stats->tx_bytes;
}

static void print_rx_bench_report(
    const struct bench_stats* stats, uint64_t start_ns, uint64_t last_report_ns)
{
    uint64_t cur_ns = now_ns();
    double total_s  = (double)(cur_ns - start_ns) / 1e9;
    double window_s = (double)(cur_ns - last_report_ns) / 1e9;
    static uint64_t last_rx_packets = 0;
    static uint64_t last_rx_bytes   = 0;
    uint64_t window_rx_packets      = stats->rx_packets - last_rx_packets;
    uint64_t window_rx_bytes        = stats->rx_bytes - last_rx_bytes;
    double rx_mbps = window_s > 0.0 ? ((double)window_rx_bytes * 8.0) / window_s / 1e6 : 0.0;
    double rx_pps  = window_s > 0.0 ? (double)window_rx_packets / window_s : 0.0;

    fprintf(stdout,
        "[bench-dpdk-rx] t=%.3f s, rx=%" PRIu64 " pkt/%" PRIu64
        " B, rx_rate=%.3f Mbit/s, rx_pps=%.0f, lost=%" PRIu64
        ", ooo=%" PRIu64 ", bad=%" PRIu64 "\n",
        total_s,
        stats->rx_packets,
        stats->rx_bytes,
        rx_mbps,
        rx_pps,
        stats->rx_lost_packets,
        stats->rx_out_of_order,
        stats->rx_bad_packets);
    fflush(stdout);

    last_rx_packets = stats->rx_packets;
    last_rx_bytes   = stats->rx_bytes;
}

static void run_loop_test(struct dpdk_ctx* ctx, const struct config* cfg)
{
    uint8_t payload[CHDR_NET_WORD_BYTES * 4 + TEST_HEADER_SIZE + 16384];
    uint64_t success_count = 0;
    char macbuf[32];

    mac_to_str(&ctx->local_mac, macbuf, sizeof(macbuf));
    fprintf(stdout, "DPDK 端口已启动: port=%u local_mac=%s\n", ctx->port_id, macbuf);

    ensure_remote_mac(ctx, cfg);
    mac_to_str(&ctx->remote_mac, macbuf, sizeof(macbuf));
    fprintf(stdout, "远端 MAC: %s\n", macbuf);

    send_advertise(ctx, cfg, payload);

    usleep(ADVERTISE_SETTLE_US);

    for (uint64_t seq = 0; !g_stop && seq < cfg->count; ++seq) {
        size_t len = build_chdr_data_packet_512(payload, cfg->payload_size, seq, CHDR_SINK_DST_EPID);
        struct rte_mbuf* mbuf = alloc_udp_mbuf(ctx, cfg, &ctx->remote_mac, payload, (uint16_t)len);

        if (!mbuf) {
            fprintf(stderr, "发送 data 失败: seq=%" PRIu64 "，构包失败\n", seq);
            break;
        }
        if (tx_single_packet(ctx, mbuf) != 0) {
            fprintf(stderr, "发送 data 失败: seq=%" PRIu64 "，TX burst 失败\n", seq);
            break;
        }

        fprintf(stdout, "已发送 data: seq=%" PRIu64 " bytes=%zu dst_epid=0x%04x\n", seq, len,
            CHDR_SINK_DST_EPID);
        fflush(stdout);

        if (receive_expected_seq(ctx, cfg, seq) != 0) {
            fprintf(stderr, "timeout: seq=%" PRIu64 ", %d ms 内未收到回包\n", seq, cfg->timeout_ms);
            break;
        }

        fprintf(stdout, "收到回包: seq=%" PRIu64 "\n", seq);
        fflush(stdout);
        success_count++;
    }

    fprintf(stdout, "结束: success=%" PRIu64 "/%" PRIu64 "\n", success_count, cfg->count);
}

static void handle_rx_burst_for_bench(struct dpdk_ctx* ctx, const struct config* cfg,
    struct bench_stats* stats, uint64_t* last_rx_ns)
{
    struct rte_mbuf* rx_pkts[MAX_RX_BURST];
    uint16_t n = rte_eth_rx_burst(ctx->port_id, 0, rx_pkts, cfg->rx_burst);

    for (uint16_t i = 0; i < n; ++i) {
        const uint8_t* payload = NULL;
        uint16_t payload_len   = 0;
        char errbuf[256];
        uint64_t seq;

        if (!packet_matches_rx(cfg, rx_pkts[i], &payload, &payload_len)) {
            rte_pktmbuf_free(rx_pkts[i]);
            continue;
        }

        if (handle_rx_payload(
                payload, payload_len, &seq, cfg->bench_full_verify, errbuf, sizeof(errbuf))
            != 0) {
            stats->rx_bad_packets++;
            rte_pktmbuf_free(rx_pkts[i]);
            continue;
        }

        stats->rx_packets++;
        stats->rx_bytes += payload_len + sizeof(struct rte_udp_hdr) + sizeof(struct rte_ipv4_hdr)
                           + sizeof(struct rte_ether_hdr);
        update_rx_seq_stats(stats, seq);
        *last_rx_ns = now_ns();
        rte_pktmbuf_free(rx_pkts[i]);
    }
}

static void run_bench_test(struct dpdk_ctx* ctx, const struct config* cfg)
{
    uint8_t payload[CHDR_NET_WORD_BYTES * 4 + TEST_HEADER_SIZE + 16384];
    struct bench_stats stats;
    uint64_t start_ns;
    uint64_t last_report_ns;
    uint64_t last_rx_ns;
    uint64_t seq = 0;
    uint64_t duration_ns = cfg->duration_ms ? cfg->duration_ms * 1000000ull : 0;
    int stop_sending = 0;

    memset(&stats, 0, sizeof(stats));

    ensure_remote_mac(ctx, cfg);
    send_advertise(ctx, cfg, payload);

    usleep(ADVERTISE_SETTLE_US);
    start_ns       = now_ns();
    last_report_ns = start_ns;
    last_rx_ns     = start_ns;

    while (!g_stop) {
        uint64_t cur_ns = now_ns();

        if (!stop_sending) {
            if ((cfg->count != 0 && seq >= cfg->count)
                || (duration_ns != 0 && cur_ns - start_ns >= duration_ns)) {
                stop_sending = 1;
            }
        }

        if (!stop_sending) {
            struct rte_mbuf* tx_pkts[MAX_TX_BURST];
            uint16_t tx_count = 0;

            while (tx_count < cfg->tx_burst && !g_stop) {
                size_t len =
                    build_chdr_data_packet_512(payload, cfg->payload_size, seq, CHDR_SINK_DST_EPID);
                struct rte_mbuf* mbuf =
                    alloc_udp_mbuf(ctx, cfg, &ctx->remote_mac, payload, (uint16_t)len);
                if (!mbuf) {
                    fprintf(stderr,
                        "停止发送: seq=%" PRIu64 "，构包失败，请检查 MTU 和 mbuf_data_room\n",
                        seq);
                    stop_sending = 1;
                    g_stop = 1;
                    break;
                }
                tx_pkts[tx_count++] = mbuf;
                seq++;
                if (cfg->count != 0 && seq >= cfg->count) {
                    stop_sending = 1;
                    break;
                }
            }

            if (tx_count > 0) {
                uint16_t sent = rte_eth_tx_burst(ctx->port_id, 0, tx_pkts, tx_count);
                for (uint16_t i = sent; i < tx_count; ++i) {
                    rte_pktmbuf_free(tx_pkts[i]);
                }
                for (uint16_t i = 0; i < sent; ++i) {
                    stats.tx_packets++;
                    stats.tx_bytes += tx_pkts[i]->pkt_len;
                }
            }
        }

        handle_rx_burst_for_bench(ctx, cfg, &stats, &last_rx_ns);

        cur_ns = now_ns();
        if (cur_ns - last_report_ns >= (uint64_t)cfg->report_ms * 1000000ull) {
            print_bench_report(&stats, start_ns, last_report_ns);
            last_report_ns = cur_ns;
        }

        if (stop_sending && stats.rx_packets >= stats.tx_packets) {
            break;
        }
        if (stop_sending && cfg->timeout_ms >= 0
            && cur_ns - last_rx_ns >= (uint64_t)cfg->timeout_ms * 1000000ull) {
            break;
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
}

static void run_sink_test(struct dpdk_ctx* ctx, const struct config* cfg)
{
    uint8_t payload[CHDR_NET_WORD_BYTES * 4 + TEST_HEADER_SIZE + 16384];
    uint8_t frame_template[16384];
    uint16_t frame_template_len = 0;
    size_t sink_template_len;
    struct bench_stats stats;
    uint64_t start_ns;
    uint64_t last_report_ns;
    uint64_t seq = 0;
    uint64_t duration_ns = cfg->duration_ms ? cfg->duration_ms * 1000000ull : 0;

    memset(&stats, 0, sizeof(stats));
    ensure_remote_mac(ctx, cfg);
    sink_template_len = build_chdr_sink_bench_packet_512(payload, cfg->payload_size, CHDR_SINK_DST_EPID);
    frame_template_len = build_udp_frame_template(
        ctx, cfg, &ctx->remote_mac, payload, (uint16_t)sink_template_len, frame_template);

    if (!cfg->bench) {
        uint64_t success = 0;

        for (seq = 0; !g_stop && seq < cfg->count; ++seq) {
            size_t len = build_chdr_data_packet_512(payload, cfg->payload_size, seq, CHDR_SINK_DST_EPID);
            struct rte_mbuf* mbuf =
                alloc_udp_mbuf(ctx, cfg, &ctx->remote_mac, payload, (uint16_t)len);

            if (!mbuf || tx_single_packet(ctx, mbuf) != 0) {
                fprintf(stderr, "发送 sink data 失败: seq=%" PRIu64 "\n", seq);
                break;
            }

            fprintf(stdout, "已发送 sink data: seq=%" PRIu64 " bytes=%zu dst_epid=0x%04x\n", seq, len,
                CHDR_SINK_DST_EPID);
            fflush(stdout);
            success++;
        }

        fprintf(stdout, "结束: success=%" PRIu64 "/%" PRIu64 "\n", success, cfg->count);
        return;
    }

    start_ns       = now_ns();
    last_report_ns = start_ns;

    while (!g_stop) {
        uint64_t cur_ns = now_ns();
        struct rte_mbuf* tx_pkts[MAX_TX_BURST];
        uint16_t tx_count = 0;

        if ((cfg->count != 0 && seq >= cfg->count)
            || (duration_ns != 0 && cur_ns - start_ns >= duration_ns)) {
            break;
        }

        while (tx_count < cfg->tx_burst && !g_stop) {
            struct rte_mbuf* mbuf = alloc_frame_mbuf(ctx, frame_template, frame_template_len);

            if (!mbuf) {
                fprintf(stderr, "停止发送 sink data: seq=%" PRIu64 "\n", seq);
                g_stop = 1;
                break;
            }

            tx_pkts[tx_count++] = mbuf;
            seq++;
            if (cfg->count != 0 && seq >= cfg->count) {
                break;
            }
        }

        if (tx_count > 0) {
            uint16_t sent = rte_eth_tx_burst(ctx->port_id, 0, tx_pkts, tx_count);
            for (uint16_t i = sent; i < tx_count; ++i) {
                rte_pktmbuf_free(tx_pkts[i]);
            }
            for (uint16_t i = 0; i < sent; ++i) {
                stats.tx_packets++;
                stats.tx_bytes += tx_pkts[i]->pkt_len;
            }
        }

        cur_ns = now_ns();
        if (cur_ns - last_report_ns >= (uint64_t)cfg->report_ms * 1000000ull) {
            print_tx_bench_report(&stats, start_ns, last_report_ns);
            last_report_ns = cur_ns;
        }
    }

    print_tx_bench_report(&stats, start_ns, last_report_ns);
    fprintf(stdout, "结束: tx=%" PRIu64 " pkt/%" PRIu64 " B\n", stats.tx_packets, stats.tx_bytes);
}

static void run_source_test(struct dpdk_ctx* ctx, const struct config* cfg)
{
    uint8_t payload[CHDR_NET_WORD_BYTES * 4 + TEST_HEADER_SIZE + 16384];
    struct bench_stats stats;
    uint64_t start_ns;
    uint64_t last_report_ns;
    uint64_t last_rx_ns;
    uint64_t duration_ns = cfg->duration_ms ? cfg->duration_ms * 1000000ull : 0;
    uint64_t packet_limit = (cfg->bench && cfg->count == 0) ? 0 : cfg->count;
    int stop_sent = 0;

    memset(&stats, 0, sizeof(stats));
    ensure_remote_mac(ctx, cfg);
    send_advertise(ctx, cfg, payload);
    usleep(ADVERTISE_SETTLE_US);
    send_source_ctrl(ctx, cfg, SOURCE_CTRL_CMD_START, cfg->payload_size, packet_limit, payload);

    if (!cfg->bench) {
        uint64_t success = 0;

        for (uint64_t seq = 0; !g_stop && seq < cfg->count; ++seq) {
            if (receive_expected_seq(ctx, cfg, seq) != 0) {
                fprintf(stderr, "source timeout: seq=%" PRIu64 "\n", seq);
                break;
            }
            fprintf(stdout, "收到 source data: seq=%" PRIu64 "\n", seq);
            fflush(stdout);
            success++;
        }

        send_source_ctrl(ctx, cfg, SOURCE_CTRL_CMD_STOP, 0, 0, payload);
        fprintf(stdout, "结束: success=%" PRIu64 "/%" PRIu64 "\n", success, cfg->count);
        return;
    }

    start_ns       = now_ns();
    last_report_ns = start_ns;
    last_rx_ns     = start_ns;

    while (!g_stop) {
        uint64_t cur_ns = now_ns();

        handle_rx_burst_for_bench(ctx, cfg, &stats, &last_rx_ns);

        cur_ns = now_ns();
        if (cur_ns - last_report_ns >= (uint64_t)cfg->report_ms * 1000000ull) {
            print_rx_bench_report(&stats, start_ns, last_report_ns);
            last_report_ns = cur_ns;
        }

        if (!stop_sent) {
            if ((cfg->count != 0 && stats.rx_packets >= cfg->count)
                || (duration_ns != 0 && cur_ns - start_ns >= duration_ns)) {
                send_source_ctrl(ctx, cfg, SOURCE_CTRL_CMD_STOP, 0, 0, payload);
                stop_sent = 1;
            }
        } else if (cfg->timeout_ms >= 0
            && cur_ns - last_rx_ns >= (uint64_t)cfg->timeout_ms * 1000000ull) {
            break;
        }
    }

    if (!stop_sent) {
        send_source_ctrl(ctx, cfg, SOURCE_CTRL_CMD_STOP, 0, 0, payload);
    }

    print_rx_bench_report(&stats, start_ns, last_report_ns);
    fprintf(stdout,
        "结束: rx=%" PRIu64 " pkt/%" PRIu64 " B, lost=%" PRIu64 ", ooo=%" PRIu64 ", bad=%" PRIu64
        "\n",
        stats.rx_packets,
        stats.rx_bytes,
        stats.rx_lost_packets,
        stats.rx_out_of_order,
        stats.rx_bad_packets);
}

int main(int argc, char** argv)
{
    struct config cfg;
    struct sigaction sa;
    struct dpdk_ctx ctx;

    memset(&ctx, 0, sizeof(ctx));
    parse_args(argc, argv, &cfg);
    print_config(&cfg);

    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = on_signal;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    dpdk_init(&ctx, &cfg);

    if (cfg.mode == MODE_SINK) {
        run_sink_test(&ctx, &cfg);
    } else if (cfg.mode == MODE_SOURCE) {
        run_source_test(&ctx, &cfg);
    } else if (cfg.bench) {
        run_bench_test(&ctx, &cfg);
    } else {
        run_loop_test(&ctx, &cfg);
    }

    dpdk_close(&ctx);
    return 0;
}
