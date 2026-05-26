#ifndef __dfone_MANAGER_H
#define __dfone_MANAGER_H


#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <stdint.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include "seq_fifo.h"


#define CUSTOM_SET_CMD_PORT                     0x0404
#define CUSTOM_SET_DATA_PORT                    0x0405
#define CUSTOM_SET_RX_GAIN_ADDR                 0x0000
#define CUSTOM_SET_SAMPLE_CLOCK_RATE_ADDR       0x0001
#define CUSTOM_SET_RX_LO_FREQ_LOW_ADDR          0x0002
#define CUSTOM_SET_RX_LO_FREQ_HIGH_ADDR         0x0003
#define CUSTOM_SET_CAL_PHASE_FACTORY            0x0004
#define CUSTOM_SET_CAL_PHASE_INTENAL            0x0005
#define CUSTOM_SET_GET_IQ                       0x0006
#define CUSTOM_SET_TX_ATTEN_ADDR                0x0007
#define CUSTOM_SET_TX_CAL_SRC_SEL               0x0008
#define CUSTOM_SET_SWITCH_PHASE0                0x0010
#define CUSTOM_SET_SWITCH_PHASE1                0x0011
#define CUSTOM_SET_SWITCH_PHASE2                0x0012
#define CUSTOM_SET_SWITCH_PHASE3                0x0013
#define CUSTOM_SET_SWITCH_PHASE4                0x0014
#define CUSTOM_SET_SWITCH_PHASE5                0x0015
#define CUSTOM_SET_SWITCH_PHASE6                0x0016
#define CUSTOM_SET_DMA_SRC                      0x0017
#define CUSTOM_SET_RF_SWITCH_ADDR               0x0018
#define CUSTOM_SET_GET_INTERNAL_UNCAL_IQ        0x0019
#define CUSTOM_SET_GET_EXTERNAL_UNCAL_IQ        0x001A
#define CUSTOM_SET_GET_UNCORR_IQ                0x001B
#define CUSTOM_SET_CAL_RX_LO_FREQ_LOW_ADDR      0x001C
#define CUSTOM_SET_CAL_RX_LO_FREQ_HIGH_ADDR     0x001D
#define CUSTOM_SET_REF_CLK_SEL                  0x001E
#define CUSTOM_SET_RECORD_ENABLE_CHAN           0x0020
#define CUSTOM_GET_RECORD_STORAGE_HAS_SSD       0x0021
#define CUSTOM_SET_RECORD_START_MB              0x0022
#define CUSTOM_SET_GET_INTERNAL_CAL_ONLY_IQ     0x0023
#define CUSTOM_SET_RX_LO_FREQ_ADDR              0x0031
#define CUSTOM_SET_CAL_RX_LO_FREQ_ADDR          0x0032

#define MAX_TX_BULK_SIZE (8192*4)
#define MIN(x, y)  ((x < y)?x:y)
#define DFONE_PACKET_HEADER_BYTES 32u
#define DFONE_CONTROL_FRAME_BYTES 32u
#define DFONE_PACKET_HEADER_WORDS (DFONE_PACKET_HEADER_BYTES / sizeof(uint32_t))
#define DFONE_PACKET_HEADER_EXTENSION_WORDS 4u
#define DFONE_CMD_WRITE_REG 0x0002u
#define DFONE_CMD_READ_REG 0x0003u
#define DFONE_CMD_FLAG_READ 0x01u
#define DFONE_CMD_FLAG_WRITE 0x02u


typedef struct commad_config{
    uint32_t addr;
    uint32_t data;
    uint64_t data64;
    uint32_t cmd;
    uint32_t flags;
} commad_config_t;

typedef int (*dfone_epoll_handler)(void *arg);



enum packet_type_t {
    // VRT language:
    PACKET_TYPE_CTRL    = 0x5501,
    PACKET_TYPE_RESP    = 0x5502,
    PACKET_TYPE_RX_IQ   = 0x5503,
    PACKET_TYPE_TX_IQ   = 0x5504,
    PACKET_TYPE_TX_FC   = 0x5505,
    PACKET_TYPE_CAL     = 0x5506,
    PACKET_TYPE_RECORD_IQ = 0x5507,
};


typedef struct dfone_header
{
    uint16_t magic_type;
    uint16_t seq;
    uint8_t  sid;
    uint32_t packet_len;
    uint64_t timestamp;
    uint32_t extension_words[DFONE_PACKET_HEADER_EXTENSION_WORDS];

} dfone_header_t;

typedef struct dfone_manager{
    struct sockaddr_in serv_cmd_addr;
    struct sockaddr_in serv_data_addr;
    struct sockaddr_in client_cmd_addr;
    struct sockaddr_in client_data_addr;

    SEQ_FIFO seq_fifo;

    SEQ_FIFO data_port_seq_fifo;

    uint16_t command_seq ;
    uint16_t response_seq;

    uint16_t data_port_command_seq ;
    uint16_t data_port_response_seq;
    uint32_t udp_packet_size;

    uint64_t tx_seqno;

    int udp_cmd_port;
    int udp_data_port;
    int epoll_fd;
    dfone_epoll_handler cmd_epoll_handler;
    int sockfd_cmd_listen;
    int sockfd_data_listen;
    int sockfd_data;
    int sockfd_cmd;

    uint8_t cmd_rx_buf[DFONE_CONTROL_FRAME_BYTES];
    size_t cmd_rx_len;
    uint8_t data_rx_buf[DFONE_CONTROL_FRAME_BYTES];
    size_t data_rx_len;
} dfone_manager;


typedef struct
{	/* Timestamp / sequence number */
	uint64_t seqno;

} data_ip_hdr_t;


int32_t dfone_manager_init(dfone_manager * manager, int16_t cmd_port, int16_t data_port);
int32_t dfone_exit(dfone_manager * manager);

int dfone_cmd_accept_pending(dfone_manager *manager);

int32_t dfone_cmd_wait_for_command(dfone_manager * manager, commad_config_t * command);
void dfone_cmd_send_response(dfone_manager * manager, uint64_t response);

int dfone_data_accept_pending(dfone_manager *manager);
int32_t dfone_data_wait_for_command(dfone_manager * manager, commad_config_t * command);
void dfone_data_send_response(dfone_manager * manager, uint64_t response);
int dfone_data_send_buffer(dfone_manager *manager, const void *buf, size_t len);
int dfone_data_send_packet(dfone_manager *manager,
                           const void *header,
                           size_t header_len,
                           const void *payload,
                           size_t payload_len);

#endif
