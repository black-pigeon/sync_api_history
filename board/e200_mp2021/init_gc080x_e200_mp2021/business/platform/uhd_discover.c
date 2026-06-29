//
// Created by jcc on 22-9-23.
//

#include "uhd_discover.h"
#include <fcntl.h>
#include <sys/select.h>

const char board_version[][10] = {
        "E100  v1",
};

static uint8_t g_serial_all[32] = {2, 0, 2, 5, 0, 6, 2, 4};
static uint8_t g_version_all[8] = {2, 0, 2, 5, 0, 6, 2, 4};

void uhd_discover_set_identity(const uint8_t serial[32], const uint8_t version[8])
{
    if (serial != NULL) {
        memcpy(g_serial_all, serial, sizeof(g_serial_all));
    }
    if (version != NULL) {
        memcpy(g_version_all, version, sizeof(g_version_all));
    }
}

static int init_udp(int port){
    int sock;
    struct sockaddr_in sin_control;

    sock = socket(AF_INET, SOCK_DGRAM, 0);
    memset(&sin_control, 0, sizeof(sin_control));
    sin_control.sin_family = AF_INET;
    sin_control.sin_addr.s_addr = INADDR_ANY;
    sin_control.sin_port = htons(port);

    if(bind(sock, (struct sockaddr *)&sin_control, sizeof(sin_control))){
        perror("bind()");
        exit(EXIT_FAILURE);
    }
    return sock;
}

void get_checkou_pass(uint8_t *recv_buf, uint8_t *send_buf, uint8_t serial[], uint8_t *version) {
    microphase_exxx_ctrl_data_t *recv_e100_data_ptr;
    microphase_exxx_ctrl_data_t send_e100_data;

    recv_e100_data_ptr = (microphase_exxx_ctrl_data_t *)recv_buf;
    if(strcmp(recv_e100_data_ptr->check, MICROPHASE_CHECK) == 0
    && strcmp(recv_e100_data_ptr->name, MICROPHASE_NAME_BR0) == 0){
        memset(&send_e100_data, 0x00, sizeof(microphase_exxx_ctrl_data_t));
        strncpy(send_e100_data.check, MICROPHASE_CHECK, sizeof(send_e100_data.check));
        strncpy(send_e100_data.name, MICROPHASE_NAME_DUDE, sizeof(send_e100_data.name));

        for(int i = 0; i < 32; i++){
            send_e100_data.serial_number[i] = ((uint8_t)serial[i]);
        }
        for(int i = 0; i < 8; i++){
            send_e100_data.board_version[i] = version[i];
        }
        memcpy(send_buf, (uint8_t *)&send_e100_data, sizeof(microphase_exxx_ctrl_data_t));
    }
}

int get_udp(int port){
    return init_udp(port);
}

void *udp_check_thread(void *args)
{
    int sock_find = get_udp(MICROPHASE_E100_UDP_FIND_PORT);
    if(sock_find < 0) {
        printf("error in get udp sock\n");
    }

    fd_set fds;
    fcntl(sock_find, F_SETFL, O_NONBLOCK);
    struct sockaddr_in s_addr;
    socklen_t size = sizeof(s_addr);

    (void)args;

    for(;;){
        FD_ZERO(&fds);
        FD_SET(sock_find, &fds);

        select(sock_find + 1, &fds, NULL, NULL, NULL);
        if(FD_ISSET(sock_find, &fds)){
            FD_CLR(sock_find, &fds);
            uint8_t recv_buf[1472];
            size_t len;

            len = recvfrom(sock_find, recv_buf, sizeof(recv_buf) - 1, 0,
                           (struct sockaddr*)&s_addr, &size);
            if(len == sizeof(microphase_exxx_ctrl_data_t)){
                uint8_t send_buf[sizeof(microphase_exxx_ctrl_data_t)] = {0};

                get_checkou_pass(recv_buf, send_buf, g_serial_all, g_version_all);

                if(sendto(sock_find, send_buf, sizeof(send_buf), 0,
                          (struct sockaddr*)&s_addr, size) == -1){
                    perror("sendto()");
                }
            }
        }
    }
}
