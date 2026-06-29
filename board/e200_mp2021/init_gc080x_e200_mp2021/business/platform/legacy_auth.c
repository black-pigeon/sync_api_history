#include "legacy_auth.h"

#include "md5.h"

#include <stdio.h>
#include <string.h>

#define LEGACY_AUTH_PASSWORD_OFFSET (32u * 10u)
#define LEGACY_AUTH_VERSION_OFFSET  (10u * 10u)

static void legacy_auth_make_password(uint64_t dna,
                                      uint8_t password[LEGACY_AUTH_SERIAL_LEN])
{
    static const char hex[] = "0123456789abcdef";
    char dna_text[17];
    uint8_t digest[16];
    MD5_CTX ctx;
    size_t i;

    snprintf(dna_text, sizeof(dna_text), "%llx", (unsigned long long)dna);

    MD5Init(&ctx);
    MD5Update(&ctx, (unsigned char *)dna_text, (unsigned int)strlen(dna_text));
    MD5Final(&ctx, digest);

    for (i = 0u; i < sizeof(digest); ++i) {
        password[i * 2u] = (uint8_t)hex[(digest[i] >> 4) & 0x0fu];
        password[i * 2u + 1u] = (uint8_t)hex[digest[i] & 0x0fu];
    }
}

static int legacy_auth_eeprom_is_blank(const uint8_t *data, size_t len)
{
    size_t i;
    int all_zero = 1;
    int all_ff = 1;

    for (i = 0u; i < len; ++i) {
        if (data[i] != 0u) {
            all_zero = 0;
        }
        if (data[i] != 0xffu) {
            all_ff = 0;
        }
    }

    return all_zero || all_ff;
}

int legacy_auth_check(axi_sdr_ctrl *sdr_ctrl,
                      uint8_t serial[LEGACY_AUTH_SERIAL_LEN],
                      uint8_t version[LEGACY_AUTH_VERSION_LEN])
{
    uint8_t stored_password[LEGACY_AUTH_SERIAL_LEN];
    uint8_t expected_password[LEGACY_AUTH_SERIAL_LEN];
    uint64_t dna;

    if (sdr_ctrl == NULL || serial == NULL || version == NULL) {
        return 0;
    }

    memset(serial, 0, LEGACY_AUTH_SERIAL_LEN);
    memset(version, 0, LEGACY_AUTH_VERSION_LEN);

    dna = axi_sdr_ctrl_get_dna(sdr_ctrl);
    if (dna == 0ull) {
        fprintf(stderr, "legacy auth: invalid FPGA DNA\n");
        return 0;
    }

    if (axi_sdr_ctrl_eeprom_read(sdr_ctrl,
                                 (uint16_t)LEGACY_AUTH_PASSWORD_OFFSET,
                                 (uint8_t)LEGACY_AUTH_SERIAL_LEN,
                                 stored_password) != 0) {
        fprintf(stderr, "legacy auth: EEPROM password read failed\n");
        return 0;
    }

    if (legacy_auth_eeprom_is_blank(stored_password, sizeof(stored_password))) {
        fprintf(stderr, "legacy auth: EEPROM password is blank\n");
        return 0;
    }

    legacy_auth_make_password(dna, expected_password);
    if (memcmp(stored_password, expected_password, LEGACY_AUTH_SERIAL_LEN) != 0) {
        fprintf(stderr, "legacy auth: password mismatch\n");
        return 0;
    }

    memcpy(serial, stored_password, LEGACY_AUTH_SERIAL_LEN);
    if (axi_sdr_ctrl_eeprom_read(sdr_ctrl,
                                 (uint16_t)LEGACY_AUTH_VERSION_OFFSET,
                                 (uint8_t)LEGACY_AUTH_VERSION_LEN,
                                 version) != 0) {
        memset(version, 0, LEGACY_AUTH_VERSION_LEN);
    }

    printf("legacy auth: passed, FPGA DNA=0x%016llX\n",
           (unsigned long long)dna);
    return 1;
}

int legacy_auth_program(axi_sdr_ctrl *sdr_ctrl,
                        const uint8_t version[LEGACY_AUTH_VERSION_LEN],
                        uint8_t serial[LEGACY_AUTH_SERIAL_LEN])
{
    uint8_t password[LEGACY_AUTH_SERIAL_LEN];
    uint64_t dna;

    if (sdr_ctrl == NULL) {
        return -1;
    }

    dna = axi_sdr_ctrl_get_dna(sdr_ctrl);
    if (dna == 0ull) {
        fprintf(stderr, "legacy auth: invalid FPGA DNA\n");
        return -1;
    }

    legacy_auth_make_password(dna, password);
    if (axi_sdr_ctrl_eeprom_write(sdr_ctrl,
                                  (uint16_t)LEGACY_AUTH_PASSWORD_OFFSET,
                                  (uint8_t)LEGACY_AUTH_SERIAL_LEN,
                                  password) != 0) {
        fprintf(stderr, "legacy auth: EEPROM password write failed\n");
        return -1;
    }

    if (version != NULL &&
        axi_sdr_ctrl_eeprom_write(sdr_ctrl,
                                  (uint16_t)LEGACY_AUTH_VERSION_OFFSET,
                                  (uint8_t)LEGACY_AUTH_VERSION_LEN,
                                  version) != 0) {
        fprintf(stderr, "legacy auth: EEPROM version write failed\n");
        return -1;
    }

    if (serial != NULL) {
        memcpy(serial, password, LEGACY_AUTH_SERIAL_LEN);
    }

    printf("legacy auth: programmed, FPGA DNA=0x%016llX\n",
           (unsigned long long)dna);
    return 0;
}
