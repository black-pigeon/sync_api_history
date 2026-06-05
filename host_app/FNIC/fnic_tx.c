#define _DEFAULT_SOURCE

#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <math.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define DEVICE_DEFAULT "/dev/xdma0_h2c_1"
#define MAGIC_TYPE_TX_DATA 0x5504u
#define HEADER_BYTES 8u
#define TIMESTAMP_BYTES 8u
#define PREFIX_BYTES (HEADER_BYTES + TIMESTAMP_BYTES)
#define PACKET_BYTES_DEFAULT 8192u
#define PACKET_COUNT_DEFAULT 1024u
#define BATCH_PACKETS_DEFAULT 32u
#define SID_DEFAULT 0u
#define AMPLITUDE_DEFAULT 12000
#define SAMPLE_RATE_DEFAULT 1000000.0
#define TONE_HZ_DEFAULT 10000.0

static volatile sig_atomic_t stop_requested;

enum tx_mode {
    MODE_ZERO,
    MODE_RAMP,
    MODE_TONE,
    MODE_FILE
};

static void on_signal(int signo)
{
    (void)signo;
    stop_requested = 1;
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

static void store_le32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static void write_header(uint8_t *p, uint16_t seq, uint8_t sid,
                         uint32_t packet_bytes, uint64_t timestamp)
{
    uint64_t raw = ((uint64_t)MAGIC_TYPE_TX_DATA << 48) |
                   ((uint64_t)seq << 32) |
                   ((uint64_t)sid << 24) |
                   ((uint64_t)packet_bytes & 0x00ffffffu);

    store_le64(p, raw);
    store_le64(p + HEADER_BYTES, timestamp);
}

static ssize_t write_retry(int fd, const uint8_t *buf, size_t len)
{
    ssize_t rc;

    do {
        rc = write(fd, buf, len);
    } while (rc < 0 && errno == EINTR && !stop_requested);

    return rc;
}

static int write_full(int fd, const uint8_t *buf, size_t len)
{
    size_t off = 0;

    while (off < len && !stop_requested) {
        ssize_t rc = write_retry(fd, buf + off, len - off);
        if (rc < 0)
            return -1;
        if (rc == 0) {
            errno = EIO;
            return -1;
        }
        off += (size_t)rc;
    }

    return off == len ? 0 : -1;
}

static double elapsed_sec(struct timespec start, struct timespec end)
{
    return (double)(end.tv_sec - start.tv_sec) +
           (double)(end.tv_nsec - start.tv_nsec) / 1000000000.0;
}

static enum tx_mode parse_mode(const char *s)
{
    if (strcmp(s, "zero") == 0)
        return MODE_ZERO;
    if (strcmp(s, "ramp") == 0)
        return MODE_RAMP;
    if (strcmp(s, "tone") == 0)
        return MODE_TONE;
    if (strcmp(s, "file") == 0)
        return MODE_FILE;

    fprintf(stderr, "unknown mode: %s\n", s);
    exit(1);
}

static void usage(const char *prog)
{
    fprintf(stderr,
            "usage: %s [-d device] [-m zero|ramp|tone|file] [-i cs16_file] [-L]\n"
            "          [-p packet_bytes] [-B batch_packets] [-n packets] [-s sid]\n"
            "          [-a amplitude] [-R sample_rate] [-F tone_hz] [-v]\n"
            "\n"
            "  -d  XDMA H2C TX IQ device, default: %s\n"
            "  -m  source mode, default: tone\n"
            "  -i  raw cs16 input file for -m file; each sample is int16 I, int16 Q\n"
            "  -L  loop input file when EOF is reached\n"
            "  -p  packet bytes including 16-byte header/timestamp, default: %u\n"
            "      must be a multiple of 32 and at least 32\n"
            "  -B  complete packets per write(), default: %u\n"
            "  -n  packet count, default: %u, 0 means unlimited until Ctrl-C\n"
            "  -s  SID, default: %u\n"
            "  -a  tone/ramp amplitude, default: %d\n"
            "  -R  sample rate used by tone generator, default: %.0f\n"
            "  -F  tone frequency in Hz, default: %.0f\n"
            "  -v  print per-1024-packet progress\n",
            prog, DEVICE_DEFAULT, PACKET_BYTES_DEFAULT, BATCH_PACKETS_DEFAULT,
            PACKET_COUNT_DEFAULT, SID_DEFAULT, AMPLITUDE_DEFAULT,
            SAMPLE_RATE_DEFAULT, TONE_HZ_DEFAULT);
}

/* zero/ramp/tone are pre-generated once per batch; only packet headers are
 * updated in the hot path so throughput reflects the DMA/Aurora path. */
static void fill_generated_payload(uint8_t *payload, size_t payload_bytes,
                                   enum tx_mode mode, int amplitude,
                                   uint64_t *sample_index)
{
    size_t off;

    for (off = 0; off < payload_bytes; off += 4) {
        int16_t i_sample = 0;
        int16_t q_sample = 0;

        if (mode == MODE_RAMP) {
            uint32_t x = (uint32_t)(*sample_index & 0xffffu);
            i_sample = (int16_t)(x - 32768u);
            q_sample = (int16_t)((x + 16384u) - 32768u);
            if (amplitude > 0 && amplitude < 32767) {
                i_sample = (int16_t)((int32_t)i_sample * amplitude / 32767);
                q_sample = (int16_t)((int32_t)q_sample * amplitude / 32767);
            }
        }

        store_le32(payload + off,
                   ((uint32_t)(uint16_t)q_sample << 16) |
                   (uint32_t)(uint16_t)i_sample);
        (*sample_index)++;
    }
}

static void fill_tone_payload(uint8_t *payload, size_t payload_bytes,
                              const uint32_t *tone_lut,
                              uint32_t tone_phase_inc,
                              uint32_t *tone_phase)
{
    size_t off;

    for (off = 0; off < payload_bytes; off += 4) {
        store_le32(payload + off, tone_lut[*tone_phase >> 16]);
        *tone_phase += tone_phase_inc;
    }
}

static void prepare_generated_batch(uint8_t *batch, uint32_t packet_bytes,
                                    uint32_t batch_packets,
                                    enum tx_mode mode, int amplitude,
                                    const uint32_t *tone_lut,
                                    uint32_t tone_phase_inc)
{
    uint64_t sample_index = 0;
    uint32_t tone_phase = 0;
    uint32_t packet_index;

    memset(batch, 0, (size_t)packet_bytes * batch_packets);

    for (packet_index = 0; packet_index < batch_packets; packet_index++) {
        uint8_t *payload = batch + ((size_t)packet_index * packet_bytes) +
                           PREFIX_BYTES;

        if (mode == MODE_TONE) {
            fill_tone_payload(payload, packet_bytes - PREFIX_BYTES, tone_lut,
                              tone_phase_inc, &tone_phase);
        } else {
            fill_generated_payload(payload, packet_bytes - PREFIX_BYTES, mode,
                                   amplitude, &sample_index);
        }
    }
}

static int fill_file_payload(FILE *fp, uint8_t *payload, size_t payload_bytes,
                             int loop_file)
{
    size_t off = 0;

    while (off < payload_bytes) {
        size_t rc = fread(payload + off, 1, payload_bytes - off, fp);

        off += rc;
        if (off == payload_bytes)
            return 0;
        if (ferror(fp))
            return -1;
        if (!loop_file)
            break;
        clearerr(fp);
        if (fseek(fp, 0, SEEK_SET) != 0)
            return -1;
    }

    memset(payload + off, 0, payload_bytes - off);
    return 1;
}

static uint32_t pack_iq(int16_t i_sample, int16_t q_sample)
{
    return ((uint32_t)(uint16_t)q_sample << 16) |
           (uint32_t)(uint16_t)i_sample;
}

static int build_tone_lut(uint32_t **lut_out, size_t lut_len, int amplitude)
{
    uint32_t *lut;
    size_t i;

    lut = malloc(lut_len * sizeof(*lut));
    if (!lut)
        return -1;

    for (i = 0; i < lut_len; i++) {
        double phase = 2.0 * M_PI * (double)i / (double)lut_len;
        int16_t i_sample = (int16_t)lrint((double)amplitude * cos(phase));
        int16_t q_sample = (int16_t)lrint((double)amplitude * sin(phase));

        lut[i] = pack_iq(i_sample, q_sample);
    }

    *lut_out = lut;
    return 0;
}

int main(int argc, char **argv)
{
    const size_t tone_lut_len = 65536u;
    const char *device = DEVICE_DEFAULT;
    const char *input_path = NULL;
    enum tx_mode mode = MODE_TONE;
    uint32_t packet_bytes = PACKET_BYTES_DEFAULT;
    uint32_t batch_packets = BATCH_PACKETS_DEFAULT;
    uint64_t packet_limit = PACKET_COUNT_DEFAULT;
    uint8_t sid = SID_DEFAULT;
    int amplitude = AMPLITUDE_DEFAULT;
    double sample_rate = SAMPLE_RATE_DEFAULT;
    double tone_hz = TONE_HZ_DEFAULT;
    int loop_file = 0;
    int verbose = 0;
    uint8_t *batch = NULL;
    FILE *input = NULL;
    uint32_t *tone_lut = NULL;
    int fd = -1;
    int opt;
    uint16_t seq = 0;
    uint64_t packets = 0;
    uint64_t samples = 0;
    uint32_t tone_phase_inc = 0;
    uint32_t samples_per_packet;
    struct timespec ts_start;
    struct timespec ts_end;
    int have_start_time = 0;

    while ((opt = getopt(argc, argv, "d:m:i:Lp:B:n:s:a:R:F:vh")) != -1) {
        switch (opt) {
        case 'd':
            device = optarg;
            break;
        case 'm':
            mode = parse_mode(optarg);
            break;
        case 'i':
            input_path = optarg;
            mode = MODE_FILE;
            break;
        case 'L':
            loop_file = 1;
            break;
        case 'p':
            packet_bytes = (uint32_t)strtoul(optarg, NULL, 0);
            break;
        case 'B':
            batch_packets = (uint32_t)strtoul(optarg, NULL, 0);
            break;
        case 'n':
            packet_limit = strtoull(optarg, NULL, 0);
            break;
        case 's':
            sid = (uint8_t)strtoul(optarg, NULL, 0);
            break;
        case 'a':
            amplitude = atoi(optarg);
            break;
        case 'R':
            sample_rate = strtod(optarg, NULL);
            break;
        case 'F':
            tone_hz = strtod(optarg, NULL);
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

    if (packet_bytes < PREFIX_BYTES + 16u || (packet_bytes & 31u) != 0) {
        fprintf(stderr,
                "packet_bytes must be a multiple of 32 and at least 32\n");
        return 1;
    }
    if (packet_bytes > 0x00fffff0u) {
        fprintf(stderr, "packet_bytes exceeds 24-bit FNIC packet length\n");
        return 1;
    }
    if (batch_packets == 0) {
        fprintf(stderr, "batch_packets must be nonzero\n");
        return 1;
    }
    if ((uint64_t)packet_bytes * batch_packets > SIZE_MAX) {
        fprintf(stderr, "batch size is too large\n");
        return 1;
    }
    if (amplitude < 0 || amplitude > 32767) {
        fprintf(stderr, "amplitude must be in range 0..32767\n");
        return 1;
    }
    if (sample_rate <= 0.0) {
        fprintf(stderr, "sample_rate must be positive\n");
        return 1;
    }
    if (mode == MODE_FILE && input_path == NULL) {
        fprintf(stderr, "-m file requires -i <cs16_file>\n");
        return 1;
    }

    samples_per_packet = (packet_bytes - PREFIX_BYTES) / 4u;
    tone_phase_inc = (uint32_t)llround((tone_hz / sample_rate) *
                                       4294967296.0);
    if (mode == MODE_TONE &&
        build_tone_lut(&tone_lut, tone_lut_len, amplitude) != 0) {
        fprintf(stderr, "failed to allocate tone LUT\n");
        return 1;
    }

    if (posix_memalign((void **)&batch, 4096,
                       (size_t)packet_bytes * batch_packets) != 0) {
        fprintf(stderr, "failed to allocate DMA batch buffer\n");
        free(tone_lut);
        return 1;
    }

    if (mode == MODE_FILE) {
        input = fopen(input_path, "rb");
        if (!input) {
            perror("fopen");
            free(batch);
            free(tone_lut);
            return 1;
        }
    }

    if (mode != MODE_FILE)
        prepare_generated_batch(batch, packet_bytes, batch_packets, mode,
                                amplitude, tone_lut, tone_phase_inc);

    signal(SIGINT, on_signal);
    signal(SIGTERM, on_signal);

    fd = open(device, O_WRONLY);
    if (fd < 0) {
        perror("open");
        if (input)
            fclose(input);
        free(batch);
        free(tone_lut);
        return 1;
    }

    printf("writing TX IQ to %s: mode=%s packet_bytes=%u payload_bytes=%u "
           "batch_packets=%u packets=%" PRIu64 " sid=%u\n",
           device,
           mode == MODE_ZERO ? "zero" :
           mode == MODE_RAMP ? "ramp" :
           mode == MODE_TONE ? "tone" : "file",
           packet_bytes, packet_bytes - PREFIX_BYTES, batch_packets,
           packet_limit, sid);

    while (!stop_requested &&
           (packet_limit == 0 || packets < packet_limit)) {
        uint32_t packets_this_batch = batch_packets;
        uint32_t batch_index;
        size_t batch_bytes;
        int stop_after_batch = 0;

        if (packet_limit != 0 &&
            packet_limit - packets < (uint64_t)packets_this_batch)
            packets_this_batch = (uint32_t)(packet_limit - packets);
        batch_bytes = (size_t)packets_this_batch * packet_bytes;

        for (batch_index = 0; batch_index < packets_this_batch; batch_index++) {
            uint8_t *packet = batch + ((size_t)batch_index * packet_bytes);
            int file_status = 0;

            write_header(packet, seq, sid, packet_bytes, samples);

            if (mode == MODE_FILE) {
                memset(packet + PREFIX_BYTES, 0, packet_bytes - PREFIX_BYTES);
                file_status = fill_file_payload(input, packet + PREFIX_BYTES,
                                                packet_bytes - PREFIX_BYTES,
                                                loop_file);
                if (file_status < 0) {
                    perror("read input");
                    stop_after_batch = 1;
                    packets_this_batch = batch_index;
                    batch_bytes = (size_t)packets_this_batch * packet_bytes;
                    break;
                }
            }

            samples += samples_per_packet;

            seq++;
            if (mode == MODE_FILE && file_status > 0 && !loop_file) {
                packets_this_batch = batch_index + 1;
                batch_bytes = (size_t)packets_this_batch * packet_bytes;
                stop_after_batch = 1;
                break;
            }
        }

        if (!have_start_time) {
            clock_gettime(CLOCK_MONOTONIC, &ts_start);
            have_start_time = 1;
        }

        if (batch_bytes == 0)
            break;

        if (write_full(fd, batch, batch_bytes) != 0) {
            if (!stop_requested)
                fprintf(stderr, "write failed: errno=%d (%s)\n",
                        errno, strerror(errno));
            break;
        }

        packets += packets_this_batch;

        if (verbose && ((packets & 0x3ffu) == 0 || packets == 1)) {
            printf("packet=%" PRIu64 " seq=%u samples=%" PRIu64 "\n",
                   packets, (uint16_t)(seq - 1u), samples);
            fflush(stdout);
        }

        if (stop_after_batch)
            break;
    }

    clock_gettime(CLOCK_MONOTONIC, &ts_end);
    if (have_start_time) {
        double sec = elapsed_sec(ts_start, ts_end);
        double mib_s = (double)(packets * packet_bytes) /
                       (1024.0 * 1024.0) / sec;
        double gbit_s = (double)(packets * packet_bytes) * 8.0 /
                        1000000000.0 / sec;

        printf("done: packets=%" PRIu64 " samples=%" PRIu64
               " elapsed=%.3f sec host_write=%.2f MiB/s %.2f Gbit/s\n",
               packets, samples, sec, mib_s, gbit_s);
    } else {
        printf("done: packets=%" PRIu64 " samples=%" PRIu64 "\n",
               packets, samples);
    }

    close(fd);
    if (input)
        fclose(input);
    free(tone_lut);
    free(batch);
    return 0;
}
