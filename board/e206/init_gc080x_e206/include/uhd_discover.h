#ifndef E206_UHD_DISCOVER_H
#define E206_UHD_DISCOVER_H

#include "stdint.h"
#include "sys/socket.h"
#include <netinet/in.h>
#include "string.h"
#include <stdio.h>
#include <stdlib.h>

#define MICROPHASE_E100_UDP_FIND_PORT 49100

extern const char board_version[][10];

#define MICROPHASE_CHECK "MicroPhase"

#define MICROPHASE_NAME_BR0 "e100"
#define MICROPHASE_NAME_DUDE "E206"

#define MICROPHASE_RX_WAZZUP_BR0 "r"

typedef struct {
    char check[16];
    char name[16];
    uint8_t serial_number[32];
    uint8_t board_version[8];
} microphase_exxx_ctrl_data_t;

static int init_udp(int port);

void get_checkou_pass(uint8_t *recv_buf, uint8_t *send_buf, uint8_t serial[], uint8_t *version);
int get_udp(int port);

void uhd_discover_set_identity(const uint8_t serial[32], const uint8_t version[8]);
void *udp_check_thread(void *args);

#endif // E206_UHD_DISCOVER_H
