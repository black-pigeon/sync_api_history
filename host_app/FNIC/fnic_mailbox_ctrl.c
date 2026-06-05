#define _DEFAULT_SOURCE

#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define DEFAULT_H2C_DEV "/dev/xdma0_h2c_0"
#define DEFAULT_C2H_DEV "/dev/xdma0_c2h_0"
#define MAGIC_CTRL 0x5501u
#define MAGIC_RESP 0x5502u
#define PACKET_BYTES 32u

#define STATUS_OK 0x0000u

#define CMD_NOP         0x0000u
#define CMD_GET_VERSION 0x0001u
#define CMD_WRITE_REG   0x0002u
#define CMD_READ_REG    0x0003u
#define CMD_SET_RX_FREQ 0x0100u
#define CMD_GET_RX_FREQ 0x0101u
#define CMD_SET_TX_FREQ 0x0102u
#define CMD_GET_TX_FREQ 0x0103u
#define CMD_PING        0x7f01u

#define FLAG_READ  0x01u
#define FLAG_WRITE 0x02u

#define DEFAULT_TARGET 0x10u
#define DEFAULT_SID 0x01u
#define DEFAULT_SEQ 0x0001u
#define DEFAULT_TIMEOUT_MS 3000

struct ctrl_packet {
    uint16_t seq;
    uint8_t sid;
    uint64_t timestamp;
    uint16_t cmd_id;
    uint8_t flags;
    uint8_t target;
    uint32_t arg0;
    uint32_t arg1;
    uint32_t arg2;
};

struct resp_packet {
    uint16_t magic;
    uint16_t seq;
    uint8_t sid;
    uint32_t length;
    uint64_t timestamp;
    uint16_t cmd_id;
    uint16_t status;
    uint32_t value0;
    uint32_t value1;
    uint32_t value2;
};

struct options {
    const char *h2c_dev;
    const char *c2h_dev;
    uint8_t target;
    uint8_t sid;
    uint16_t seq;
    int timeout_ms;
    int verbose;
    int no_response;
};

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

static void store_le64(uint8_t *p, uint64_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
    p[4] = (uint8_t)(v >> 32);
    p[5] = (uint8_t)(v >> 40);
    p[6] = (uint8_t)(v >> 48);
    p[7] = (uint8_t)(v >> 56);
}

static void write_ctrl_packet(uint8_t *buf, const struct ctrl_packet *pkt)
{
    uint64_t header;

    memset(buf, 0, PACKET_BYTES);
    header = ((uint64_t)MAGIC_CTRL << 48) |
             ((uint64_t)pkt->seq << 32) |
             ((uint64_t)pkt->sid << 24) |
             PACKET_BYTES;
    store_le64(buf + 0, header);
    store_le64(buf + 8, pkt->timestamp);
    buf[16] = (uint8_t)pkt->cmd_id;
    buf[17] = (uint8_t)(pkt->cmd_id >> 8);
    buf[18] = pkt->flags;
    buf[19] = pkt->target;
    buf[20] = (uint8_t)pkt->arg0;
    buf[21] = (uint8_t)(pkt->arg0 >> 8);
    buf[22] = (uint8_t)(pkt->arg0 >> 16);
    buf[23] = (uint8_t)(pkt->arg0 >> 24);
    buf[24] = (uint8_t)pkt->arg1;
    buf[25] = (uint8_t)(pkt->arg1 >> 8);
    buf[26] = (uint8_t)(pkt->arg1 >> 16);
    buf[27] = (uint8_t)(pkt->arg1 >> 24);
    buf[28] = (uint8_t)pkt->arg2;
    buf[29] = (uint8_t)(pkt->arg2 >> 8);
    buf[30] = (uint8_t)(pkt->arg2 >> 16);
    buf[31] = (uint8_t)(pkt->arg2 >> 24);
}

static struct resp_packet parse_resp_packet(const uint8_t *buf)
{
    uint64_t header = load_le64(buf + 0);
    struct resp_packet pkt;

    pkt.magic = (uint16_t)((header >> 48) & 0xffffu);
    pkt.seq = (uint16_t)((header >> 32) & 0xffffu);
    pkt.sid = (uint8_t)((header >> 24) & 0xffu);
    pkt.length = (uint32_t)(header & 0x00ffffffu);
    pkt.timestamp = load_le64(buf + 8);
    pkt.cmd_id = (uint16_t)(buf[16] | ((uint16_t)buf[17] << 8));
    pkt.status = (uint16_t)(buf[18] | ((uint16_t)buf[19] << 8));
    pkt.value0 = (uint32_t)buf[20] |
                 ((uint32_t)buf[21] << 8) |
                 ((uint32_t)buf[22] << 16) |
                 ((uint32_t)buf[23] << 24);
    pkt.value1 = (uint32_t)buf[24] |
                 ((uint32_t)buf[25] << 8) |
                 ((uint32_t)buf[26] << 16) |
                 ((uint32_t)buf[27] << 24);
    pkt.value2 = (uint32_t)buf[28] |
                 ((uint32_t)buf[29] << 8) |
                 ((uint32_t)buf[30] << 16) |
                 ((uint32_t)buf[31] << 24);
    return pkt;
}

static void dump_bytes(const char *label, const uint8_t *buf, size_t len)
{
    size_t i;

    printf("%s", label);
    for (i = 0; i < len; i++)
        printf(" %02x", buf[i]);
    printf("\n");
}

static int parse_u64(const char *s, uint64_t max, uint64_t *value)
{
    char *end = NULL;
    unsigned long long v;

    errno = 0;
    v = strtoull(s, &end, 0);
    if (errno || !end || *end != '\0' || v > max)
        return -1;
    *value = (uint64_t)v;
    return 0;
}

static int parse_u32_arg(const char *s, uint32_t *value)
{
    uint64_t v;

    if (parse_u64(s, 0xffffffffu, &v) != 0)
        return -1;
    *value = (uint32_t)v;
    return 0;
}

static int parse_u16_arg(const char *s, uint16_t *value)
{
    uint64_t v;

    if (parse_u64(s, 0xffffu, &v) != 0)
        return -1;
    *value = (uint16_t)v;
    return 0;
}

static int parse_u8_arg(const char *s, uint8_t *value)
{
    uint64_t v;

    if (parse_u64(s, 0xffu, &v) != 0)
        return -1;
    *value = (uint8_t)v;
    return 0;
}

static int write_full(int fd, const uint8_t *buf, size_t len)
{
    size_t done = 0;

    while (done < len) {
        ssize_t rc = write(fd, buf + done, len - done);
        if (rc < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        if (rc == 0) {
            errno = EIO;
            return -1;
        }
        done += (size_t)rc;
    }
    return 0;
}

static int read_full_timeout(int fd, uint8_t *buf, size_t len, int timeout_ms)
{
    size_t done = 0;

    while (done < len) {
        struct pollfd pfd;
        int prc;
        ssize_t rc;

        pfd.fd = fd;
        pfd.events = POLLIN;
        pfd.revents = 0;
        prc = poll(&pfd, 1, timeout_ms);
        if (prc < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        if (prc == 0) {
            errno = ETIMEDOUT;
            return -1;
        }
        if (pfd.revents & (POLLERR | POLLHUP | POLLNVAL)) {
            errno = EIO;
            return -1;
        }

        rc = read(fd, buf + done, len - done);
        if (rc < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        if (rc == 0) {
            errno = EIO;
            return -1;
        }
        done += (size_t)rc;
    }
    return 0;
}

static const char *status_name(uint16_t status)
{
    switch (status) {
    case 0x0000: return "OK";
    case 0x0001: return "BAD_MAGIC";
    case 0x0002: return "BAD_LENGTH";
    case 0x0003: return "BAD_CMD";
    case 0x0004: return "BAD_SID";
    case 0x0005: return "BUSY";
    case 0x0006: return "DENIED";
    case 0x0007: return "TIMEOUT";
    default: return "UNKNOWN";
    }
}

static void usage(const char *prog)
{
    fprintf(stderr,
            "usage: %s [options] <command> [args]\n"
            "\n"
            "options:\n"
            "  --h2c <dev>          CTRL H2C device, default %s\n"
            "  --c2h <dev>          RESP C2H device, default %s\n"
            "  --base <prefix>      use <prefix>_h2c_0 and <prefix>_c2h_0\n"
            "  --target <n>         target id, default 0x%02x (SDR_GLOBAL/T510 path)\n"
            "  --sid <n>            stream/endpoint id, default 0x%02x\n"
            "  --seq <n>            16-bit sequence id, default 0x%04x\n"
            "  --timeout-ms <n>     response poll timeout, default %d\n"
            "  --no-response        only write CTRL packet\n"
            "  -v, --verbose        dump raw CTRL/RESP bytes\n"
            "  -h, --help           show this help\n"
            "\n"
            "commands:\n"
            "  ping [echo32]                 send T510 mailbox PING, default echo 0x12345678\n"
            "  get-version                   send GET_VERSION\n"
            "  read-reg <addr32>             send READ_REG\n"
            "  write-reg <addr32> <value64>  send WRITE_REG\n"
            "  get-rx-freq                   send T510 GET_RX_FREQ\n"
            "  set-rx-freq <hz64>            send T510 SET_RX_FREQ\n"
            "  get-tx-freq                   send T510 GET_TX_FREQ\n"
            "  set-tx-freq <hz64>            send T510 SET_TX_FREQ\n"
            "  raw <cmd16> [arg0] [arg1] [arg2] [flags]\n"
            "\n"
            "examples:\n"
            "  sudo %s ping --target 0x10\n"
            "  sudo %s get-version --target 0x00\n"
            "  sudo %s read-reg 0x00010000 --target 0x00\n",
            prog, DEFAULT_H2C_DEV, DEFAULT_C2H_DEV,
            DEFAULT_TARGET, DEFAULT_SID, DEFAULT_SEQ, DEFAULT_TIMEOUT_MS,
            prog, prog, prog);
}

static int take_arg(int argc, char **argv, int *i, const char **out)
{
    if (*i + 1 >= argc) {
        fprintf(stderr, "%s needs a value\n", argv[*i]);
        return -1;
    }
    *out = argv[++(*i)];
    return 0;
}

static int parse_cli(int argc, char **argv, struct options *opt,
                     const char **cmd, const char **cmd_args, int *cmd_argc)
{
    int i;
    char *base_h2c = NULL;
    char *base_c2h = NULL;

    *cmd = NULL;
    *cmd_argc = 0;
    for (i = 1; i < argc; i++) {
        const char *arg = argv[i];
        const char *value;

        if (strcmp(arg, "-h") == 0 || strcmp(arg, "--help") == 0) {
            usage(argv[0]);
            exit(0);
        } else if (strcmp(arg, "-v") == 0 || strcmp(arg, "--verbose") == 0) {
            opt->verbose = 1;
        } else if (strcmp(arg, "--no-response") == 0) {
            opt->no_response = 1;
        } else if (strcmp(arg, "--h2c") == 0) {
            if (take_arg(argc, argv, &i, &opt->h2c_dev) != 0)
                return -1;
        } else if (strcmp(arg, "--c2h") == 0) {
            if (take_arg(argc, argv, &i, &opt->c2h_dev) != 0)
                return -1;
        } else if (strcmp(arg, "--base") == 0) {
            size_t len;
            if (take_arg(argc, argv, &i, &value) != 0)
                return -1;
            len = strlen(value);
            base_h2c = malloc(len + sizeof("_h2c_0"));
            base_c2h = malloc(len + sizeof("_c2h_0"));
            if (!base_h2c || !base_c2h) {
                fprintf(stderr, "malloc failed\n");
                free(base_h2c);
                free(base_c2h);
                return -1;
            }
            sprintf(base_h2c, "%s_h2c_0", value);
            sprintf(base_c2h, "%s_c2h_0", value);
            opt->h2c_dev = base_h2c;
            opt->c2h_dev = base_c2h;
        } else if (strcmp(arg, "--target") == 0) {
            if (take_arg(argc, argv, &i, &value) != 0 ||
                parse_u8_arg(value, &opt->target) != 0) {
                fprintf(stderr, "invalid --target\n");
                return -1;
            }
        } else if (strcmp(arg, "--sid") == 0) {
            if (take_arg(argc, argv, &i, &value) != 0 ||
                parse_u8_arg(value, &opt->sid) != 0) {
                fprintf(stderr, "invalid --sid\n");
                return -1;
            }
        } else if (strcmp(arg, "--seq") == 0) {
            if (take_arg(argc, argv, &i, &value) != 0 ||
                parse_u16_arg(value, &opt->seq) != 0) {
                fprintf(stderr, "invalid --seq\n");
                return -1;
            }
        } else if (strcmp(arg, "--timeout-ms") == 0) {
            uint64_t v;
            if (take_arg(argc, argv, &i, &value) != 0 ||
                parse_u64(value, 600000u, &v) != 0) {
                fprintf(stderr, "invalid --timeout-ms\n");
                return -1;
            }
            opt->timeout_ms = (int)v;
        } else if (arg[0] == '-' && arg[1] != '\0') {
            fprintf(stderr, "unknown option: %s\n", arg);
            return -1;
        } else if (!*cmd) {
            *cmd = arg;
        } else {
            if (*cmd_argc >= 8) {
                fprintf(stderr, "too many command arguments\n");
                return -1;
            }
            cmd_args[(*cmd_argc)++] = arg;
        }
    }

    if (!*cmd) {
        usage(argv[0]);
        return -1;
    }
    return 0;
}

static int build_command(const char *cmd, const char **args, int argc,
                         const struct options *opt, struct ctrl_packet *pkt)
{
    uint64_t v;

    memset(pkt, 0, sizeof(*pkt));
    pkt->seq = opt->seq;
    pkt->sid = opt->sid;
    pkt->target = opt->target;

    if (strcmp(cmd, "nop") == 0) {
        pkt->cmd_id = CMD_NOP;
    } else if (strcmp(cmd, "get-version") == 0 || strcmp(cmd, "version") == 0) {
        pkt->cmd_id = CMD_GET_VERSION;
    } else if (strcmp(cmd, "ping") == 0) {
        pkt->cmd_id = CMD_PING;
        pkt->arg0 = 0x12345678u;
        if (argc > 1) {
            fprintf(stderr, "ping accepts at most one echo argument\n");
            return -1;
        }
        if (argc == 1 && parse_u32_arg(args[0], &pkt->arg0) != 0) {
            fprintf(stderr, "invalid ping echo\n");
            return -1;
        }
    } else if (strcmp(cmd, "read-reg") == 0 || strcmp(cmd, "peek") == 0) {
        if (argc != 1 || parse_u32_arg(args[0], &pkt->arg0) != 0) {
            fprintf(stderr, "read-reg needs <addr32>\n");
            return -1;
        }
        pkt->cmd_id = CMD_READ_REG;
        pkt->flags = FLAG_READ;
    } else if (strcmp(cmd, "write-reg") == 0 || strcmp(cmd, "poke") == 0) {
        if (argc != 2 || parse_u32_arg(args[0], &pkt->arg0) != 0 ||
            parse_u64(args[1], UINT64_MAX, &v) != 0) {
            fprintf(stderr, "write-reg needs <addr32> <value64>\n");
            return -1;
        }
        pkt->cmd_id = CMD_WRITE_REG;
        pkt->flags = FLAG_WRITE;
        pkt->arg1 = (uint32_t)v;
        pkt->arg2 = (uint32_t)(v >> 32);
    } else if (strcmp(cmd, "get-rx-freq") == 0) {
        if (argc != 0) {
            fprintf(stderr, "get-rx-freq takes no arguments\n");
            return -1;
        }
        pkt->cmd_id = CMD_GET_RX_FREQ;
        pkt->flags = FLAG_READ;
    } else if (strcmp(cmd, "set-rx-freq") == 0) {
        if (argc != 1 || parse_u64(args[0], UINT64_MAX, &v) != 0) {
            fprintf(stderr, "set-rx-freq needs <hz64>\n");
            return -1;
        }
        pkt->cmd_id = CMD_SET_RX_FREQ;
        pkt->flags = FLAG_WRITE;
        pkt->arg1 = (uint32_t)v;
        pkt->arg2 = (uint32_t)(v >> 32);
    } else if (strcmp(cmd, "get-tx-freq") == 0) {
        if (argc != 0) {
            fprintf(stderr, "get-tx-freq takes no arguments\n");
            return -1;
        }
        pkt->cmd_id = CMD_GET_TX_FREQ;
        pkt->flags = FLAG_READ;
    } else if (strcmp(cmd, "set-tx-freq") == 0) {
        if (argc != 1 || parse_u64(args[0], UINT64_MAX, &v) != 0) {
            fprintf(stderr, "set-tx-freq needs <hz64>\n");
            return -1;
        }
        pkt->cmd_id = CMD_SET_TX_FREQ;
        pkt->flags = FLAG_WRITE;
        pkt->arg1 = (uint32_t)v;
        pkt->arg2 = (uint32_t)(v >> 32);
    } else if (strcmp(cmd, "raw") == 0) {
        if (argc < 1 || argc > 5 || parse_u16_arg(args[0], &pkt->cmd_id) != 0) {
            fprintf(stderr, "raw needs <cmd16> [arg0] [arg1] [arg2] [flags]\n");
            return -1;
        }
        if (argc > 1 && parse_u32_arg(args[1], &pkt->arg0) != 0) {
            fprintf(stderr, "invalid raw arg0\n");
            return -1;
        }
        if (argc > 2 && parse_u32_arg(args[2], &pkt->arg1) != 0) {
            fprintf(stderr, "invalid raw arg1\n");
            return -1;
        }
        if (argc > 3 && parse_u32_arg(args[3], &pkt->arg2) != 0) {
            fprintf(stderr, "invalid raw arg2\n");
            return -1;
        }
        if (argc > 4 && parse_u8_arg(args[4], &pkt->flags) != 0) {
            fprintf(stderr, "invalid raw flags\n");
            return -1;
        }
    } else {
        fprintf(stderr, "unknown command: %s\n", cmd);
        return -1;
    }
    return 0;
}

static void print_response(const struct resp_packet *resp)
{
    uint64_t value64 = ((uint64_t)resp->value1 << 32) | resp->value0;

    printf("resp magic=0x%04x seq=%u sid=%u len=%u timestamp=0x%016" PRIx64
           " cmd=0x%04x status=0x%04x(%s)"
           " value0=0x%08" PRIx32 " value1=0x%08" PRIx32
           " value2=0x%08" PRIx32 " value64=0x%016" PRIx64 "\n",
           resp->magic, resp->seq, resp->sid, resp->length, resp->timestamp,
           resp->cmd_id, resp->status, status_name(resp->status),
           resp->value0, resp->value1, resp->value2, value64);
}

static int validate_response(const struct ctrl_packet *ctrl,
                             const struct resp_packet *resp)
{
    int ok = 1;

    if (resp->magic != MAGIC_RESP) {
        fprintf(stderr, "bad response magic: got 0x%04x expected 0x%04x\n",
                resp->magic, MAGIC_RESP);
        ok = 0;
    }
    if (resp->length != PACKET_BYTES) {
        fprintf(stderr, "bad response length: got %u expected %u\n",
                resp->length, PACKET_BYTES);
        ok = 0;
    }
    if (resp->seq != ctrl->seq) {
        fprintf(stderr, "bad response seq: got %u expected %u\n",
                resp->seq, ctrl->seq);
        ok = 0;
    }
    if (resp->sid != ctrl->sid) {
        fprintf(stderr, "bad response sid: got %u expected %u\n",
                resp->sid, ctrl->sid);
        ok = 0;
    }
    if (resp->cmd_id != ctrl->cmd_id) {
        fprintf(stderr, "bad response cmd: got 0x%04x expected 0x%04x\n",
                resp->cmd_id, ctrl->cmd_id);
        ok = 0;
    }
    return ok ? 0 : -1;
}

int main(int argc, char **argv)
{
    struct options opt;
    const char *cmd;
    const char *cmd_args[8];
    int cmd_argc;
    struct ctrl_packet ctrl;
    uint8_t *tx = NULL;
    uint8_t *rx = NULL;
    int h2c_fd = -1;
    int c2h_fd = -1;
    int rc = 1;

    opt.h2c_dev = DEFAULT_H2C_DEV;
    opt.c2h_dev = DEFAULT_C2H_DEV;
    opt.target = DEFAULT_TARGET;
    opt.sid = DEFAULT_SID;
    opt.seq = DEFAULT_SEQ;
    opt.timeout_ms = DEFAULT_TIMEOUT_MS;
    opt.verbose = 0;
    opt.no_response = 0;

    if (parse_cli(argc, argv, &opt, &cmd, cmd_args, &cmd_argc) != 0)
        return 1;
    if (build_command(cmd, cmd_args, cmd_argc, &opt, &ctrl) != 0)
        return 1;

    if (posix_memalign((void **)&tx, 4096, 4096) != 0 ||
        posix_memalign((void **)&rx, 4096, 4096) != 0) {
        fprintf(stderr, "posix_memalign failed\n");
        goto out;
    }
    memset(tx, 0, 4096);
    memset(rx, 0, 4096);
    write_ctrl_packet(tx, &ctrl);

    h2c_fd = open(opt.h2c_dev, O_WRONLY);
    if (h2c_fd < 0) {
        fprintf(stderr, "open %s failed: %s\n", opt.h2c_dev, strerror(errno));
        goto out;
    }
    if (!opt.no_response) {
        c2h_fd = open(opt.c2h_dev, O_RDONLY);
        if (c2h_fd < 0) {
            fprintf(stderr, "open %s failed: %s\n", opt.c2h_dev, strerror(errno));
            goto out;
        }
    }

    if (opt.verbose)
        dump_bytes("tx:", tx, PACKET_BYTES);

    printf("send cmd=0x%04x target=0x%02x sid=%u seq=%u via %s\n",
           ctrl.cmd_id, ctrl.target, ctrl.sid, ctrl.seq, opt.h2c_dev);
    if (write_full(h2c_fd, tx, PACKET_BYTES) != 0) {
        fprintf(stderr, "write %s failed: %s\n", opt.h2c_dev, strerror(errno));
        goto out;
    }

    if (opt.no_response) {
        rc = 0;
        goto out;
    }

    printf("wait response from %s timeout=%d ms\n", opt.c2h_dev, opt.timeout_ms);
    if (read_full_timeout(c2h_fd, rx, PACKET_BYTES, opt.timeout_ms) != 0) {
        fprintf(stderr, "read %s failed: %s\n", opt.c2h_dev, strerror(errno));
        goto out;
    }
    if (opt.verbose)
        dump_bytes("rx:", rx, PACKET_BYTES);

    {
        struct resp_packet resp = parse_resp_packet(rx);
        print_response(&resp);
        if (validate_response(&ctrl, &resp) != 0)
            goto out;
        rc = resp.status == STATUS_OK ? 0 : 2;
    }

out:
    if (c2h_fd >= 0)
        close(c2h_fd);
    if (h2c_fd >= 0)
        close(h2c_fd);
    free(rx);
    free(tx);
    return rc;
}
