#ifndef E100_UDP_H
#define E100_UDP_H
#include "stdint.h"
#include "sys/socket.h"
#include <netinet/in.h>
#include "string.h"
#include <stdio.h>
#include <stdlib.h>


#define LENGTH_FIND 56
#define MICROPHASE_E200_UDP_FIND_PORT 49100

extern const char board_version[][10];

typedef enum{
    MICROPHASE_CHECK = '1',

    MICROPHASE_CTRL_ID_WAZZUP_BR0 = 'm',
    MICROPHASE_CTRL_ID_WAZZUP_DUDE = 'M',

    MICROPHASE_SERIAL_BR0 = '9',
    MICROPHASE_SERIAL_DUDE = '0',

    MICROPHASE_AUTHOR_BR0 = 'j',
    MICROPHASE_AUTHOR_DUDE = 'c',

    MICROPHASE_DATA_RX_WAZZUP_BR0 = 'r',
} microphase_e310_ctrl_id_e;

typedef struct {
    uint32_t check;
    uint32_t id;
    uint32_t serial;
    uint32_t auth;
    uint8_t board_version[8];
    uint8_t serial_number[32];
} microphase_exxx_ctrl_data_t;


static int init_udp(int port);

void get_checkou_pass(uint8_t *recv_buf, uint8_t *send_buf, uint8_t serial[], uint8_t *version);
int get_udp(int port);

void *udp_check_thread(void *args);



#endif //E200_UDP_H
