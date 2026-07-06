#include "uoe_net_config.h"

#include <errno.h>
#include <fcntl.h>
#include <mtd/mtd-user.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define UOE_NETCFG_MTD_NAME "uoe-netcfg"
#define UOE_NETCFG_ENV_MTD "E200_UOE_NETCFG_MTD"
#define UOE_NETCFG_EEPROM_OFFSET 0x1F00u
#define UOE_NETCFG_MAGIC 0x554F454Eu
#define UOE_NETCFG_VERSION 1u

typedef struct uoe_netcfg_record
{
    uint32_t magic;
    uint16_t version;
    uint16_t length;
    uint32_t ip;
    uint8_t prefix_len;
    uint8_t reserved0[3];
    uint64_t mac;
    uint8_t reserved1[32];
    uint32_t crc32;
} uoe_netcfg_record_t;

static uint32_t crc32_update(uint32_t crc, const void *data, size_t len)
{
    const uint8_t *bytes = (const uint8_t *)data;
    size_t i;

    crc = ~crc;
    for (i = 0; i < len; i++)
    {
        uint32_t bit;
        crc ^= bytes[i];
        for (bit = 0; bit < 8u; bit++)
        {
            uint32_t mask = 0u - (crc & 1u);
            crc = (crc >> 1) ^ (0xEDB88320u & mask);
        }
    }

    return ~crc;
}

static uint32_t record_crc(const uoe_netcfg_record_t *record)
{
    return crc32_update(0u, record, offsetof(uoe_netcfg_record_t, crc32));
}

bool uoe_net_config_ip_valid(uint32_t ip)
{
    if (ip == 0u || ip == 0xFFFFFFFFu)
    {
        return false;
    }
    if ((ip & 0xFF000000u) == 0x00000000u)
    {
        return false;
    }
    if ((ip & 0xFF000000u) == 0x7F000000u)
    {
        return false;
    }
    if ((ip & 0xFFFF0000u) == 0xA9FE0000u)
    {
        return false;
    }
    if ((ip & 0xF0000000u) == 0xE0000000u)
    {
        return false;
    }
    return true;
}

bool uoe_net_config_mac_valid(uint64_t mac)
{
    uint64_t value = mac & 0xFFFFFFFFFFFFULL;

    if (value == 0u || value == 0xFFFFFFFFFFFFULL)
    {
        return false;
    }
    if ((value & 0x010000000000ULL) != 0u)
    {
        return false;
    }
    return true;
}

static void config_to_record(const uoe_net_config_t *config,
                             uoe_netcfg_record_t *record)
{
    memset(record, 0, sizeof(*record));
    record->magic = UOE_NETCFG_MAGIC;
    record->version = UOE_NETCFG_VERSION;
    record->length = sizeof(*record);
    record->ip = config->ip;
    record->prefix_len = config->prefix_len == 0u ?
                         UOE_NETCFG_DEFAULT_PREFIX_LEN :
                         config->prefix_len;
    record->mac = config->mac & 0xFFFFFFFFFFFFULL;
    record->crc32 = record_crc(record);
}

static int record_to_config(const uoe_netcfg_record_t *record,
                            uoe_net_config_t *config)
{
    if (record->magic != UOE_NETCFG_MAGIC ||
        record->version != UOE_NETCFG_VERSION ||
        record->length != sizeof(*record) ||
        record->crc32 != record_crc(record) ||
        !uoe_net_config_ip_valid(record->ip) ||
        !uoe_net_config_mac_valid(record->mac) ||
        record->prefix_len == 0u ||
        record->prefix_len > 32u)
    {
        return -1;
    }

    config->ip = record->ip;
    config->mac = record->mac & 0xFFFFFFFFFFFFULL;
    config->prefix_len = record->prefix_len;
    config->valid = true;
    return 0;
}

static int mtd_by_name(const char *label, char *path, size_t path_len)
{
    unsigned int i;

    for (i = 0; i < 32u; i++)
    {
        char name_path[64];
        char name[64];
        FILE *fp;

        snprintf(name_path, sizeof(name_path), "/sys/class/mtd/mtd%u/name", i);
        fp = fopen(name_path, "r");
        if (fp == NULL)
        {
            continue;
        }

        if (fgets(name, sizeof(name), fp) != NULL)
        {
            name[strcspn(name, "\r\n")] = '\0';
            if (strcmp(name, label) == 0)
            {
                fclose(fp);
                snprintf(path, path_len, "/dev/mtd%u", i);
                return 0;
            }
        }

        fclose(fp);
    }

    return -1;
}

static int get_config_mtd_path(char *path, size_t path_len)
{
    const char *env_path = getenv(UOE_NETCFG_ENV_MTD);

    if (env_path != NULL && env_path[0] != '\0')
    {
        snprintf(path, path_len, "%s", env_path);
        return 0;
    }

    if (mtd_by_name(UOE_NETCFG_MTD_NAME, path, path_len) == 0)
    {
        return 0;
    }

    return -1;
}

static int read_record_from_flash(uoe_netcfg_record_t *record)
{
    char path[64];
    int fd;
    ssize_t n;

    if (get_config_mtd_path(path, sizeof(path)) < 0)
    {
        return -1;
    }

    fd = open(path, O_RDONLY);
    if (fd < 0)
    {
        perror("open uoe netcfg mtd");
        return -1;
    }

    memset(record, 0, sizeof(*record));
    n = pread(fd, record, sizeof(*record), 0);
    close(fd);

    if (n != (ssize_t)sizeof(*record))
    {
        return -1;
    }

    return 0;
}

static int read_record_from_eeprom(axi_sdr_ctrl *sdr_ctrl,
                                   uoe_netcfg_record_t *record)
{
    if (sdr_ctrl == NULL || record == NULL)
    {
        return -1;
    }

    memset(record, 0, sizeof(*record));
    if (axi_sdr_ctrl_eeprom_read(sdr_ctrl,
                                 (uint16_t)UOE_NETCFG_EEPROM_OFFSET,
                                 (uint8_t)sizeof(*record),
                                 (uint8_t *)record) != 0)
    {
        return -1;
    }

    return 0;
}

int uoe_net_config_save(const uoe_net_config_t *config)
{
    char path[64];
    int fd;
    struct mtd_info_user mtd_info;
    struct erase_info_user erase_info;
    uoe_netcfg_record_t record;
    uoe_netcfg_record_t verify_record;
    ssize_t n;

    if (config == NULL ||
        !uoe_net_config_ip_valid(config->ip) ||
        !uoe_net_config_mac_valid(config->mac))
    {
        return -1;
    }

    if (get_config_mtd_path(path, sizeof(path)) < 0)
    {
        fprintf(stderr, "uoe-netcfg MTD partition not found\n");
        return -1;
    }

    fd = open(path, O_RDWR);
    if (fd < 0)
    {
        perror("open uoe netcfg mtd");
        return -1;
    }

    if (ioctl(fd, MEMGETINFO, &mtd_info) < 0)
    {
        perror("MEMGETINFO uoe netcfg");
        close(fd);
        return -1;
    }

    if (mtd_info.size < sizeof(record) || mtd_info.erasesize < sizeof(record))
    {
        fprintf(stderr, "uoe-netcfg MTD partition is too small\n");
        close(fd);
        return -1;
    }

    erase_info.start = 0u;
    erase_info.length = mtd_info.erasesize;
    if (ioctl(fd, MEMERASE, &erase_info) < 0)
    {
        perror("MEMERASE uoe netcfg");
        close(fd);
        return -1;
    }

    config_to_record(config, &record);
    n = pwrite(fd, &record, sizeof(record), 0);
    if (n != (ssize_t)sizeof(record))
    {
        perror("write uoe netcfg");
        close(fd);
        return -1;
    }

    if (fsync(fd) < 0 && errno != EINVAL && errno != ENOTTY
#ifdef EOPNOTSUPP
        && errno != EOPNOTSUPP
#endif
        )
    {
        perror("fsync uoe netcfg");
        close(fd);
        return -1;
    }

    memset(&verify_record, 0, sizeof(verify_record));
    n = pread(fd, &verify_record, sizeof(verify_record), 0);
    if (n != (ssize_t)sizeof(verify_record) ||
        memcmp(&verify_record, &record, sizeof(record)) != 0)
    {
        fprintf(stderr, "verify uoe netcfg write failed\n");
        close(fd);
        errno = EIO;
        return -1;
    }

    close(fd);
    return 0;
}

int uoe_net_config_save_eeprom(const uoe_net_config_t *config,
                               axi_sdr_ctrl *sdr_ctrl)
{
    uoe_netcfg_record_t record;
    uoe_netcfg_record_t verify_record;

    if (config == NULL || sdr_ctrl == NULL ||
        !uoe_net_config_ip_valid(config->ip) ||
        !uoe_net_config_mac_valid(config->mac))
    {
        return -1;
    }

    config_to_record(config, &record);
    if (axi_sdr_ctrl_eeprom_write(sdr_ctrl,
                                  (uint16_t)UOE_NETCFG_EEPROM_OFFSET,
                                  (uint8_t)sizeof(record),
                                  (const uint8_t *)&record) != 0)
    {
        fprintf(stderr, "write EEPROM uoe netcfg failed\n");
        return -1;
    }

    memset(&verify_record, 0, sizeof(verify_record));
    if (axi_sdr_ctrl_eeprom_read(sdr_ctrl,
                                 (uint16_t)UOE_NETCFG_EEPROM_OFFSET,
                                 (uint8_t)sizeof(verify_record),
                                 (uint8_t *)&verify_record) != 0 ||
        memcmp(&verify_record, &record, sizeof(record)) != 0)
    {
        fprintf(stderr, "verify EEPROM uoe netcfg write failed\n");
        return -1;
    }

    return 0;
}

int uoe_net_config_load_or_init(uoe_net_config_t *config,
                                uint32_t default_ip,
                                uint64_t default_mac)
{
    uoe_netcfg_record_t record;

    if (config == NULL)
    {
        return -1;
    }

    memset(config, 0, sizeof(*config));
    if (read_record_from_flash(&record) == 0 &&
        record_to_config(&record, config) == 0)
    {
        return 0;
    }

    config->ip = default_ip;
    config->mac = default_mac & 0xFFFFFFFFFFFFULL;
    config->prefix_len = UOE_NETCFG_DEFAULT_PREFIX_LEN;
    config->valid = uoe_net_config_ip_valid(config->ip) &&
                    uoe_net_config_mac_valid(config->mac);

    return config->valid ? 0 : -1;
}

int uoe_net_config_load_or_init_with_eeprom(uoe_net_config_t *config,
                                            uint32_t default_ip,
                                            uint64_t default_mac,
                                            axi_sdr_ctrl *sdr_ctrl)
{
    uoe_netcfg_record_t record;

    if (config == NULL)
    {
        return -1;
    }

    memset(config, 0, sizeof(*config));
    if (read_record_from_flash(&record) == 0 &&
        record_to_config(&record, config) == 0)
    {
        return 0;
    }

    if (read_record_from_eeprom(sdr_ctrl, &record) == 0 &&
        record_to_config(&record, config) == 0)
    {
        return 0;
    }

    config->ip = default_ip;
    config->mac = default_mac & 0xFFFFFFFFFFFFULL;
    config->prefix_len = UOE_NETCFG_DEFAULT_PREFIX_LEN;
    config->valid = uoe_net_config_ip_valid(config->ip) &&
                    uoe_net_config_mac_valid(config->mac);

    return config->valid ? 0 : -1;
}

int uoe_net_config_set_ip(uoe_net_config_t *config, uint32_t ip)
{
    uoe_net_config_t next;

    if (config == NULL || !uoe_net_config_ip_valid(ip))
    {
        return -1;
    }

    next = *config;
    next.ip = ip;
    next.prefix_len = next.prefix_len == 0u ?
                      UOE_NETCFG_DEFAULT_PREFIX_LEN :
                      next.prefix_len;
    next.valid = true;

    if (uoe_net_config_save(&next) < 0)
    {
        return -1;
    }

    *config = next;
    return 0;
}

int uoe_net_config_set_mac(uoe_net_config_t *config, uint64_t mac)
{
    uoe_net_config_t next;

    if (config == NULL || !uoe_net_config_mac_valid(mac))
    {
        return -1;
    }

    next = *config;
    next.mac = mac & 0xFFFFFFFFFFFFULL;
    next.prefix_len = next.prefix_len == 0u ?
                      UOE_NETCFG_DEFAULT_PREFIX_LEN :
                      next.prefix_len;
    next.valid = true;

    if (uoe_net_config_save(&next) < 0)
    {
        return -1;
    }

    *config = next;
    return 0;
}

int uoe_net_config_apply_linux(const uoe_net_config_t *config)
{
    char cmd[256];
    uint32_t ip;
    unsigned int prefix;
    int ret;

    if (config == NULL || !config->valid)
    {
        return -1;
    }

    ip = config->ip;
    prefix = config->prefix_len == 0u ?
             UOE_NETCFG_DEFAULT_PREFIX_LEN :
             config->prefix_len;

    snprintf(cmd, sizeof(cmd),
             "ip link set dev eth0 down && "
             "ip link set dev eth0 address %02llx:%02llx:%02llx:%02llx:%02llx:%02llx && "
             "ip addr flush dev eth0 && "
             "ip addr add %u.%u.%u.%u/%u dev eth0 && "
             "ip link set dev eth0 up",
             (unsigned long long)((config->mac >> 40) & 0xFFu),
             (unsigned long long)((config->mac >> 32) & 0xFFu),
             (unsigned long long)((config->mac >> 24) & 0xFFu),
             (unsigned long long)((config->mac >> 16) & 0xFFu),
             (unsigned long long)((config->mac >> 8) & 0xFFu),
             (unsigned long long)(config->mac & 0xFFu),
             (ip >> 24) & 0xFFu,
             (ip >> 16) & 0xFFu,
             (ip >> 8) & 0xFFu,
             ip & 0xFFu,
             prefix);

    ret = system(cmd);
    if (ret != 0)
    {
        fprintf(stderr, "apply eth0 UOE network config failed: %d\n", ret);
        return -1;
    }

    return 0;
}

void uoe_net_config_apply_pl(const uoe_net_config_t *config,
                             axi_sdr_ctrl *sdr_ctrl)
{
    if (config == NULL || sdr_ctrl == NULL || !config->valid)
    {
        return;
    }

    axi_sdr_ctrl_set_mac_address(sdr_ctrl, config->mac);
    axi_sdr_ctrl_set_ip_address(sdr_ctrl, config->ip);
}
