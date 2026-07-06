#ifndef UOE_NET_CONFIG_H
#define UOE_NET_CONFIG_H

#include "axi_sdr_ctrl.h"

#include <stdbool.h>
#include <stdint.h>

#define UOE_NETCFG_DEFAULT_PREFIX_LEN 24u

typedef struct uoe_net_config
{
    uint32_t ip;
    uint64_t mac;
    uint8_t prefix_len;
    bool valid;
} uoe_net_config_t;

int uoe_net_config_load_or_init(uoe_net_config_t *config,
                                uint32_t default_ip,
                                uint64_t default_mac);
int uoe_net_config_load_or_init_with_eeprom(uoe_net_config_t *config,
                                            uint32_t default_ip,
                                            uint64_t default_mac,
                                            axi_sdr_ctrl *sdr_ctrl);
int uoe_net_config_save(const uoe_net_config_t *config);
int uoe_net_config_save_eeprom(const uoe_net_config_t *config,
                               axi_sdr_ctrl *sdr_ctrl);
int uoe_net_config_set_ip(uoe_net_config_t *config, uint32_t ip);
int uoe_net_config_set_mac(uoe_net_config_t *config, uint64_t mac);
int uoe_net_config_apply_linux(const uoe_net_config_t *config);
void uoe_net_config_apply_pl(const uoe_net_config_t *config,
                             axi_sdr_ctrl *sdr_ctrl);
bool uoe_net_config_ip_valid(uint32_t ip);
bool uoe_net_config_mac_valid(uint64_t mac);

#endif
