//
// Created by jcc on 22-9-23.
//

#include "uhd_discover.h"
#include <fcntl.h>
#include <sys/select.h>


const char board_version[][10] = {
        "E200  v1",
        "E310  v2",
};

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
//    fprintf(stdout,"success init port = %d\n",port);
    return sock;
}

void get_checkou_pass(uint8_t *recv_buf, uint8_t *send_buf, uint8_t serial[], uint8_t *version) {
    microphase_exxx_ctrl_data_t *recv_e310_data_ptr;
    microphase_exxx_ctrl_data_t send_e310_data;
    recv_e310_data_ptr = (microphase_exxx_ctrl_data_t *)recv_buf;
    if(ntohl(recv_e310_data_ptr->id) == MICROPHASE_CTRL_ID_WAZZUP_BR0){
        memset(&send_e310_data,0x00,sizeof(microphase_exxx_ctrl_data_t));
        send_e310_data.id = htonl((uint32_t)MICROPHASE_CTRL_ID_WAZZUP_DUDE);
        send_e310_data.check = htonl((uint32_t)MICROPHASE_CHECK);
        send_e310_data.auth = htonl((uint32_t)MICROPHASE_AUTHOR_DUDE);
        send_e310_data.serial = htonl((uint32_t)MICROPHASE_SERIAL_DUDE);

        for(int i=0;i<32;i++){
            send_e310_data.serial_number[i] = ((uint8_t)serial[i]);
        }
        for(int i=0;i<8;i++){
            send_e310_data.board_version[i] = version[i];
        }
        memcpy(send_buf,(uint8_t *)&send_e310_data,sizeof(microphase_exxx_ctrl_data_t));
    }
}

int get_udp(int port){
    return init_udp(port);
}


void *udp_check_thread(void *args)
{
    uint8_t serial_all[32]= {2,0,2,5,0,6,2,4};
    uint8_t version_all[8]= {2,0,2,5,0,6,2,4};
    int sock_find = get_udp(MICROPHASE_E200_UDP_FIND_PORT);
    if(sock_find < 0)
        printf("error in get udp sock\n");

    fd_set fds;
    fcntl(sock_find,F_SETFL,O_NONBLOCK);
    struct sockaddr_in s_addr;
    socklen_t size = sizeof(s_addr);


    for(;;){
        FD_ZERO(&fds);
        FD_SET(sock_find,&fds);

        select(sock_find+1,&fds,NULL,NULL,NULL);
        if(FD_ISSET(sock_find,&fds)){
            FD_CLR(sock_find,&fds);
            uint8_t recv_buf[1472];
            size_t len;
            /* recv udp info */
            len = recvfrom(sock_find,recv_buf,sizeof(recv_buf)-1,0,
                           (struct sockaddr*)&s_addr,&size);
            /* check and return */
            if(len == LENGTH_FIND){
                uint8_t send_buf[LENGTH_FIND] = {0};
                get_checkou_pass(recv_buf, send_buf, serial_all, version_all);

                if(sendto(sock_find,send_buf,sizeof(send_buf),0,
                          (struct sockaddr*)&s_addr,size) == -1){
                    perror("sendto()");
                }
            }
        }
    }
}