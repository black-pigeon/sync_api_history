#include "../include/axi_sdr_ctrl.h"
#include "../include/legacy_auth.h"

#include <stdio.h>
#include <string.h>

static void print_ascii_field(const char *label, const uint8_t *data, size_t len)
{
    size_t i;

    printf("%s", label);
    for (i = 0u; i < len; ++i) {
        putchar((data[i] >= 32u && data[i] <= 126u) ? (int)data[i] : '.');
    }
    putchar('\n');
}

static void print_usage(const char *prog)
{
    printf("Usage:\n");
    printf("  %s check\n", prog);
    printf("  %s lock [version]\n", prog);
    printf("\n");
    printf("version is written as 8 bytes, padded with spaces. Default: E200MP21\n");
}

int main(int argc, char *argv[])
{
    axi_sdr_ctrl sdr_ctrl;
    uint8_t serial[LEGACY_AUTH_SERIAL_LEN];
    uint8_t version[LEGACY_AUTH_VERSION_LEN];
    int ret = 1;

    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }

    if (axi_sdr_ctrl_init(&sdr_ctrl, AXI_SDR_CTRL_BASE_ADDR, AXI_SDR_CTRL_RANGE) < 0) {
        fprintf(stderr, "axi_sdr_ctrl_init failed\n");
        return 1;
    }

    if (strcmp(argv[1], "check") == 0) {
        if (legacy_auth_check(&sdr_ctrl, serial, version)) {
            print_ascii_field("serial:  ", serial, sizeof(serial));
            print_ascii_field("version: ", version, sizeof(version));
            ret = 0;
        }
    } else if (strcmp(argv[1], "lock") == 0) {
        const char *version_arg = (argc >= 3) ? argv[2] : "E200MP21";
        size_t version_len = strlen(version_arg);

        if (version_len > LEGACY_AUTH_VERSION_LEN) {
            fprintf(stderr, "version is too long, max %u bytes\n",
                    (unsigned int)LEGACY_AUTH_VERSION_LEN);
            axi_sdr_ctrl_exit(&sdr_ctrl);
            return 1;
        }

        memset(version, ' ', sizeof(version));
        memcpy(version, version_arg, version_len);

        if (legacy_auth_program(&sdr_ctrl, version, serial) == 0 &&
            legacy_auth_check(&sdr_ctrl, serial, version)) {
            print_ascii_field("serial:  ", serial, sizeof(serial));
            print_ascii_field("version: ", version, sizeof(version));
            ret = 0;
        }
    } else {
        print_usage(argv[0]);
    }

    axi_sdr_ctrl_exit(&sdr_ctrl);
    return ret;
}
