#include "../../include/initial_check.h"

#include <ctype.h>
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define EEPROM_CONTENT_OFFSET 64u
#define EEPROM_DEVICE_ID_OFFSET 256u
#define EEPROM_CONTENT_READ_LEN 128u
#define EEPROM_DEVICE_ID_LEN 64u
#define FORMATTED_TIME_LEN 19u

#define SHA256_BLOCK_SIZE 64u
#define SHA256_DIGEST_SIZE 32u

typedef struct sha256_ctx {
    uint32_t state[8];
    uint64_t bitcount;
    uint8_t buffer[64];
} sha256_ctx_t;

static const uint8_t k_s1[16] = {
    0x12u, 0x35u, 0x91u, 0x09u, 0x02u, 0x65u, 0x73u, 0x45u,
    0x29u, 0x10u, 0xabu, 0xcdu, 0xefu, 0x01u, 0x55u, 0xdfu,
};

static const uint8_t k_s2[16] = {
    0x91u, 0x20u, 0x04u, 0x71u, 0x43u, 0x19u, 0x76u, 0x02u,
    0xabu, 0xbau, 0xccu, 0xddu, 0xefu, 0xfeu, 0x11u, 0x00u,
};

static const uint8_t k_s3[16] = {
    0x4au, 0x9fu, 0x10u, 0x22u, 0x83u, 0x71u, 0x90u, 0xabu,
    0x01u, 0x02u, 0x03u, 0x04u, 0x05u, 0x06u, 0x07u, 0x68u,
};

static const uint32_t k_sha256_k[64] = {
    0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u,
    0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
    0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u,
    0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
    0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu,
    0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
    0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u,
    0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
    0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u,
    0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
    0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u,
    0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
    0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u,
    0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
    0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u,
    0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u,
};

static uint32_t sha256_rotr32(uint32_t value, uint32_t bits)
{
    return (value >> bits) | (value << (32u - bits));
}

static uint32_t sha256_load_be32(const uint8_t *data)
{
    return ((uint32_t)data[0] << 24)
         | ((uint32_t)data[1] << 16)
         | ((uint32_t)data[2] << 8)
         | (uint32_t)data[3];
}

static void sha256_store_be32(uint8_t *out, uint32_t value)
{
    out[0] = (uint8_t)((value >> 24) & 0xffu);
    out[1] = (uint8_t)((value >> 16) & 0xffu);
    out[2] = (uint8_t)((value >> 8) & 0xffu);
    out[3] = (uint8_t)(value & 0xffu);
}

static void sha256_transform(sha256_ctx_t *ctx, const uint8_t block[64])
{
    uint32_t w[64];
    uint32_t a;
    uint32_t b;
    uint32_t c;
    uint32_t d;
    uint32_t e;
    uint32_t f;
    uint32_t g;
    uint32_t h;
    size_t i;

    for (i = 0u; i < 16u; ++i) {
        w[i] = sha256_load_be32(block + (i * 4u));
    }
    for (; i < 64u; ++i) {
        const uint32_t s0 = sha256_rotr32(w[i - 15u], 7u)
                          ^ sha256_rotr32(w[i - 15u], 18u)
                          ^ (w[i - 15u] >> 3u);
        const uint32_t s1 = sha256_rotr32(w[i - 2u], 17u)
                          ^ sha256_rotr32(w[i - 2u], 19u)
                          ^ (w[i - 2u] >> 10u);
        w[i] = w[i - 16u] + s0 + w[i - 7u] + s1;
    }

    a = ctx->state[0];
    b = ctx->state[1];
    c = ctx->state[2];
    d = ctx->state[3];
    e = ctx->state[4];
    f = ctx->state[5];
    g = ctx->state[6];
    h = ctx->state[7];

    for (i = 0u; i < 64u; ++i) {
        const uint32_t s1 = sha256_rotr32(e, 6u)
                          ^ sha256_rotr32(e, 11u)
                          ^ sha256_rotr32(e, 25u);
        const uint32_t ch = (e & f) ^ ((~e) & g);
        const uint32_t temp1 = h + s1 + ch + k_sha256_k[i] + w[i];
        const uint32_t s0 = sha256_rotr32(a, 2u)
                          ^ sha256_rotr32(a, 13u)
                          ^ sha256_rotr32(a, 22u);
        const uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        const uint32_t temp2 = s0 + maj;

        h = g;
        g = f;
        f = e;
        e = d + temp1;
        d = c;
        c = b;
        b = a;
        a = temp1 + temp2;
    }

    ctx->state[0] += a;
    ctx->state[1] += b;
    ctx->state[2] += c;
    ctx->state[3] += d;
    ctx->state[4] += e;
    ctx->state[5] += f;
    ctx->state[6] += g;
    ctx->state[7] += h;
}

static void sha256_init(sha256_ctx_t *ctx)
{
    ctx->state[0] = 0x6a09e667u;
    ctx->state[1] = 0xbb67ae85u;
    ctx->state[2] = 0x3c6ef372u;
    ctx->state[3] = 0xa54ff53au;
    ctx->state[4] = 0x510e527fu;
    ctx->state[5] = 0x9b05688cu;
    ctx->state[6] = 0x1f83d9abu;
    ctx->state[7] = 0x5be0cd19u;
    ctx->bitcount = 0u;
}

static void sha256_update(sha256_ctx_t *ctx, const uint8_t *data, size_t len)
{
    size_t i = 0u;

    while (i < len) {
        const size_t buffer_offset = (size_t)(ctx->bitcount % 64u);
        const size_t space = 64u - buffer_offset;
        const size_t copy_len = (len - i < space) ? (len - i) : space;

        memcpy(ctx->buffer + buffer_offset, data + i, copy_len);
        ctx->bitcount += copy_len;
        i += copy_len;

        if ((ctx->bitcount % 64u) == 0u) {
            sha256_transform(ctx, ctx->buffer);
        }
    }
}

static void sha256_final(sha256_ctx_t *ctx, uint8_t out[32])
{
    const size_t buffer_offset = (size_t)(ctx->bitcount % 64u);
    const uint64_t bitcount_be = ctx->bitcount * 8u;
    size_t i;

    ctx->buffer[buffer_offset] = 0x80u;
    if (buffer_offset >= 56u) {
        memset(ctx->buffer + buffer_offset + 1u, 0, 63u - buffer_offset);
        sha256_transform(ctx, ctx->buffer);
        memset(ctx->buffer, 0, 56u);
    } else {
        memset(ctx->buffer + buffer_offset + 1u, 0, 55u - buffer_offset);
    }

    for (i = 0u; i < 8u; ++i) {
        ctx->buffer[56u + i] = (uint8_t)((bitcount_be >> (56u - (i * 8u))) & 0xffu);
    }
    sha256_transform(ctx, ctx->buffer);

    for (i = 0u; i < 8u; ++i) {
        sha256_store_be32(out + (i * 4u), ctx->state[i]);
    }
}

static void sha256_hash(const uint8_t *data, size_t len, uint8_t out[32])
{
    sha256_ctx_t ctx;

    sha256_init(&ctx);
    sha256_update(&ctx, data, len);
    sha256_final(&ctx, out);
}

static void hmac_sha256(const uint8_t *key,
                        size_t key_len,
                        const uint8_t *data,
                        size_t data_len,
                        uint8_t out[32])
{
    uint8_t key_block[SHA256_BLOCK_SIZE];
    uint8_t inner_pad[SHA256_BLOCK_SIZE];
    uint8_t outer_pad[SHA256_BLOCK_SIZE];
    uint8_t inner_hash[SHA256_DIGEST_SIZE];
    sha256_ctx_t ctx;
    size_t i;

    memset(key_block, 0, sizeof(key_block));
    if (key_len > SHA256_BLOCK_SIZE) {
        sha256_hash(key, key_len, key_block);
        key_len = SHA256_DIGEST_SIZE;
    } else {
        memcpy(key_block, key, key_len);
    }

    for (i = 0u; i < SHA256_BLOCK_SIZE; ++i) {
        inner_pad[i] = (uint8_t)(key_block[i] ^ 0x36u);
        outer_pad[i] = (uint8_t)(key_block[i] ^ 0x5cu);
    }

    sha256_init(&ctx);
    sha256_update(&ctx, inner_pad, SHA256_BLOCK_SIZE);
    sha256_update(&ctx, data, data_len);
    sha256_final(&ctx, inner_hash);

    sha256_init(&ctx);
    sha256_update(&ctx, outer_pad, SHA256_BLOCK_SIZE);
    sha256_update(&ctx, inner_hash, SHA256_DIGEST_SIZE);
    sha256_final(&ctx, out);
}

static uint8_t rol8(uint8_t value, unsigned int bits)
{
    bits &= 7u;
    return (uint8_t)(((value << bits) | (value >> (8u - bits))) & 0xffu);
}

static uint8_t ror8(uint8_t value, unsigned int bits)
{
    bits &= 7u;
    return (uint8_t)(((value >> bits) | (value << (8u - bits))) & 0xffu);
}

static void pack_be64(uint8_t out[8], uint64_t value)
{
    out[0] = (uint8_t)((value >> 56) & 0xffu);
    out[1] = (uint8_t)((value >> 48) & 0xffu);
    out[2] = (uint8_t)((value >> 40) & 0xffu);
    out[3] = (uint8_t)((value >> 32) & 0xffu);
    out[4] = (uint8_t)((value >> 24) & 0xffu);
    out[5] = (uint8_t)((value >> 16) & 0xffu);
    out[6] = (uint8_t)((value >> 8) & 0xffu);
    out[7] = (uint8_t)(value & 0xffu);
}

static void print_hex_bytes(const char *label, const uint8_t *data, size_t len)
{
    static const char hex[] = "0123456789abcdef";
    size_t i;

    printf("%s", label);
    for (i = 0u; i < len; ++i) {
        printf("%c%c", hex[(data[i] >> 4) & 0x0fu], hex[data[i] & 0x0fu]);
    }
    printf("\r\n");
}

static void digest_to_hex(const uint8_t *digest, char *out, size_t out_len)
{
    static const char hex[] = "0123456789abcdef";
    size_t i;

    if (out_len < (SHA256_DIGEST_SIZE * 2u + 1u)) {
        return;
    }

    for (i = 0u; i < SHA256_DIGEST_SIZE; ++i) {
        out[i * 2u] = hex[(digest[i] >> 4) & 0x0fu];
        out[i * 2u + 1u] = hex[digest[i] & 0x0fu];
    }
    out[SHA256_DIGEST_SIZE * 2u] = '\0';
}

static void build_product_secret(const uint8_t *time_bytes,
                                 size_t time_len,
                                 uint8_t word[32])
{
    uint8_t buf[16];
    uint8_t merged[16 + FORMATTED_TIME_LEN];
    size_t i;

    for (i = 0u; i < 16u; ++i) {
        const uint8_t a = k_s1[i];
        const uint8_t b = k_s2[(i * 6u + 2u) % 16u];
        const uint8_t c = k_s3[(i * 4u + 1u) % 16u];
        uint8_t v;

        v = (uint8_t)(a ^ b);
        v = rol8(v, (unsigned int)(i % 8u));
        v = (uint8_t)((v + c + (uint8_t)(i * 9u)) & 0xffu);
        v = ror8(v, (unsigned int)((c ^ (uint8_t)i) & 0x7u));
        v = (uint8_t)(v ^ 0x76u);
        buf[i] = v;
    }

    memcpy(merged, buf, sizeof(buf));
    memcpy(merged + sizeof(buf), time_bytes, time_len);
    sha256_hash(merged, sizeof(buf) + time_len, word);
}

static void make_device_message(uint64_t dna, uint64_t uid, uint8_t msg[39])
{
    static const uint8_t prefix[] = "AUTH-MICROPHASE";

    memcpy(msg, prefix, sizeof(prefix));
    pack_be64(msg + 15, dna);
    pack_be64(msg + 23, uid);
    pack_be64(msg + 31, dna ^ uid);
}

static uint64_t get_fpga_dna(axi_sdr_ctrl *sdr_ctrl)
{
    return axi_sdr_ctrl_get_dna(sdr_ctrl);
}

static uint64_t get_flash_uid(void)
{
    FILE *fp;
    char line[512];
    char *uid_pos;
    char *hex_start;
    unsigned long long uid = 0ull;

    fp = popen("dmesg | grep UIDFINAL | tail -n 1", "r");
    if (fp == NULL) {
        fprintf(stderr, "get_flash_uid: popen failed\r\n");
        return 0ull;
    }

    if (fgets(line, (int)sizeof(line), fp) == NULL) {
        pclose(fp);
        fprintf(stderr, "get_flash_uid: no UIDFINAL line found\r\n");
        return 0ull;
    }
    pclose(fp);

    uid_pos = strstr(line, "UIDFINAL");
    if (uid_pos == NULL) {
        fprintf(stderr, "get_flash_uid: UIDFINAL keyword missing\r\n");
        return 0ull;
    }

    hex_start = uid_pos + strlen("UIDFINAL");
    while (*hex_start != '\0' && !isxdigit((unsigned char)*hex_start)) {
        hex_start++;
    }
    if (*hex_start == '\0') {
        fprintf(stderr, "get_flash_uid: hex value missing\r\n");
        return 0ull;
    }

    errno = 0;
    uid = strtoull(hex_start, NULL, 16);
    if (errno != 0) {
        fprintf(stderr, "get_flash_uid: parse failed\r\n");
        return 0ull;
    }

    printf("FLASH UID: 0x%llX\r\n", uid);
    return (uint64_t)uid;
}

static int parse_rf_version_from_content(const uint8_t *content, size_t len)
{
    size_t i;
    int sep_count = 0;
    size_t meta_start = 0u;

    for (i = 0u; i + 1u < len; ++i) {
        if (content[i] == '*' && content[i + 1u] == '*') {
            sep_count++;
            i++;
            if (sep_count == 2) {
                meta_start = i + 1u;
                break;
            }
        }
    }

    if (sep_count < 2 || meta_start >= len) {
        return -1;
    }

    for (i = meta_start; i < len; ++i) {
        if (content[i] == '-') {
            size_t j = i + 1u;
            int version = 0;

            while (j < len && content[j] >= '0' && content[j] <= '9') {
                version = (version * 10) + (content[j] - '0');
                j++;
            }
            return version;
        }
    }

    return -1;
}

static int generate_device_id(axi_sdr_ctrl *sdr_ctrl,
                              const uint8_t *eeprom_content,
                              const uint8_t *stored_device_id,
                              char device_id[65])
{
    const uint8_t *time_bytes;
    uint8_t word[32];
    uint8_t msg[39];
    uint8_t digest[32];
    uint64_t dna;
    uint64_t uid;

    time_bytes = eeprom_content;

    dna = get_fpga_dna(sdr_ctrl);
    uid = get_flash_uid();
    if (dna == 0ull || uid == 0ull) {
        fprintf(stderr, "generate_device_id: invalid dna/uid\r\n");
        return -1;
    }

    printf("FPGA DNA = 0x%016" PRIx64 "\r\n", dna);

    build_product_secret(time_bytes, FORMATTED_TIME_LEN, word);
    make_device_message(dna, uid, msg);
    print_hex_bytes("build_product_secret(word): ", word, sizeof(word));
    print_hex_bytes("make_device_message(msg): ", msg, sizeof(msg));

    hmac_sha256(word, sizeof(word), msg, sizeof(msg), digest);
    digest_to_hex(digest, device_id, 65u);

    printf("device_id(calc): %s\r\n", device_id);
    printf("device_id(eeprom): %.*s\r\n", EEPROM_DEVICE_ID_LEN, stored_device_id);

    {
        size_t i;

        for (i = 0u; i < EEPROM_DEVICE_ID_LEN; ++i) {
            if ((uint8_t)device_id[i] != stored_device_id[i]) {
                printf("first mismatch index=%zu, eeprom=0x%02X('%c'), calc=0x%02X('%c')\r\n",
                       i,
                       stored_device_id[i],
                       (stored_device_id[i] >= 32 && stored_device_id[i] <= 126)
                           ? (char)stored_device_id[i]
                           : '.',
                       (uint8_t)device_id[i],
                       (device_id[i] >= 32 && device_id[i] <= 126) ? device_id[i] : '.');
                break;
            }
        }
    }

    if (memcmp(device_id + 2, stored_device_id + 2, EEPROM_DEVICE_ID_LEN - 2) != 0) {
        printf("device id mismatch: %.*s != %s\r\n",
               EEPROM_DEVICE_ID_LEN,
               stored_device_id + 2,
               device_id + 2);
        return -1;
    }

    return 0;
}

int check_device_id(axi_sdr_ctrl *sdr_ctrl, int *rf_version)
{
    uint8_t eeprom_content[EEPROM_CONTENT_READ_LEN];
    uint8_t stored_device_id[EEPROM_DEVICE_ID_LEN];
    char device_id[65];
    int parsed_rf_version;

    if (sdr_ctrl == NULL) {
        return 0;
    }

    if (axi_sdr_ctrl_eeprom_read(sdr_ctrl,
                                 (uint16_t)EEPROM_CONTENT_OFFSET,
                                 (uint8_t)EEPROM_CONTENT_READ_LEN,
                                 eeprom_content) != 0) {
        fprintf(stderr, "check_device_id: EEPROM content read failed\r\n");
        return 0;
    }

    if (axi_sdr_ctrl_eeprom_read(sdr_ctrl,
                                 (uint16_t)EEPROM_DEVICE_ID_OFFSET,
                                 (uint8_t)EEPROM_DEVICE_ID_LEN,
                                 stored_device_id) != 0) {
        fprintf(stderr, "check_device_id: EEPROM device_id read failed\r\n");
        return 0;
    }

    parsed_rf_version = parse_rf_version_from_content(eeprom_content,
                                                      EEPROM_CONTENT_READ_LEN);
    if (parsed_rf_version < 0) {
        fprintf(stderr, "check_device_id: rf version parse failed\r\n");
        return 0;
    }

    if (generate_device_id(sdr_ctrl,
                           eeprom_content,
                           stored_device_id,
                           device_id) != 0) {
        return 0;
    }

    if (rf_version != NULL) {
        *rf_version = parsed_rf_version;
    }

    printf("Device authentication passed, RF version: %dG\r\n", parsed_rf_version);
    return 1;
}
