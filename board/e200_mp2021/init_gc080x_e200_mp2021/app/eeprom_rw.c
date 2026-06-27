#include "../include/axi_sdr_ctrl.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int eeprom_read(axi_sdr_ctrl *sdr_ctrl, uint16_t offset, uint8_t *data, uint8_t len)
{
    return axi_sdr_ctrl_eeprom_read(sdr_ctrl, offset, len, data);
}

static int eeprom_write(axi_sdr_ctrl *sdr_ctrl,
                        uint16_t offset,
                        const uint8_t *data,
                        uint8_t len)
{
    return axi_sdr_ctrl_eeprom_write(sdr_ctrl, offset, len, data);
}

int main(int argc, char *argv[])
{
    axi_sdr_ctrl sdr_ctrl;
    unsigned long offset_ul;
    uint16_t offset;

    if (argc < 4) {
        printf("Usage:\n");
        printf("  %s read  <offset> <length>\n", argv[0]);
        printf("  %s write <offset> <string>\n", argv[0]);
        return 1;
    }

    if (axi_sdr_ctrl_init(&sdr_ctrl, AXI_SDR_CTRL_BASE_ADDR, AXI_SDR_CTRL_RANGE) < 0) {
        fprintf(stderr, "axi_sdr_ctrl_init failed\r\n");
        return 1;
    }

    offset_ul = strtoul(argv[2], NULL, 0);
    if (offset_ul > 0xFFFFu) {
        fprintf(stderr, "offset out of range\r\n");
        axi_sdr_ctrl_exit(&sdr_ctrl);
        return 1;
    }
    offset = (uint16_t)offset_ul;

    if (strcmp(argv[1], "read") == 0) {
        unsigned long len_ul = strtoul(argv[3], NULL, 0);
        uint8_t *buf;
        size_t len;

        if (len_ul == 0ul || len_ul > 0xFFu) {
            fprintf(stderr, "length out of range (1-255)\r\n");
            axi_sdr_ctrl_exit(&sdr_ctrl);
            return 1;
        }

        len = (size_t)len_ul;
        buf = (uint8_t *)malloc(len + 1u);
        if (buf == NULL) {
            fprintf(stderr, "malloc failed\r\n");
            axi_sdr_ctrl_exit(&sdr_ctrl);
            return 1;
        }

        if (eeprom_read(&sdr_ctrl, offset, buf, (uint8_t)len) == 0) {
            buf[len] = '\0';
            printf("%.*s \n", (int)len, (const char *)buf);
        } else {
            fprintf(stderr, "EEPROM read failed\r\n");
            free(buf);
            axi_sdr_ctrl_exit(&sdr_ctrl);
            return 1;
        }

        free(buf);
    } else if (strcmp(argv[1], "write") == 0) {
        const char *data = argv[3];
        size_t len = strlen(data);

        if (len == 0u || len > 0xFFu) {
            fprintf(stderr, "string length out of range (1-255)\r\n");
            axi_sdr_ctrl_exit(&sdr_ctrl);
            return 1;
        }

        if (eeprom_write(&sdr_ctrl, offset, (const uint8_t *)data, (uint8_t)len) == 0) {
            printf("Write success\n");
        } else {
            fprintf(stderr, "EEPROM write failed\r\n");
            axi_sdr_ctrl_exit(&sdr_ctrl);
            return 1;
        }
    } else {
        fprintf(stderr, "Unknown command: %s\n", argv[1]);
        axi_sdr_ctrl_exit(&sdr_ctrl);
        return 1;
    }

    axi_sdr_ctrl_exit(&sdr_ctrl);
    return 0;
}
