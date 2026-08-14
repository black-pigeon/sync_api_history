#ifndef __E100_MANAGER_H
#define __E100_MANAGER_H


#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include "seq_fifo.h"


#define CUSTOM_SET_CMD_PORT                 0x0404
#define CUSTOM_SET_DATA_PORT                0x0405

#define CUSTOM_SET_RX_CH1_GAIN_ADDR             0x0000
/* 0x0001 reserved: RX_CH2 gain on dual-channel variants */
#define CUSTOM_SET_TX_CH1_ATTEN_ADDR             0x0002
/* 0x0003 reserved: TX_CH2 attenuation on dual-channel variants */
#define CUSTOM_SET_RX_CH1_AGC_MODE_ADDR         0x0004
/* 0x0005 reserved: RX_CH2 AGC mode on dual-channel variants */

#define CUSTOM_SET_SAMPLE_CLOCK_RATE_ADDR       0x0006

#define CUSTOM_SET_ACTIVE_CHANNEL_ADDR          0x0007


#define CUSTOM_SET_RX_CH1_LO_FREQ_LOW_ADDR      0x0008
#define CUSTOM_SET_RX_CH1_LO_FREQ_HIGH_ADDR     0x0009
#define CUSTOM_SET_TX_CH1_LO_FREQ_LOW_ADDR      0x000a
#define CUSTOM_SET_TX_CH1_LO_FREQ_HIGH_ADDR     0x000b

#define CUSTOM_SET_TIMING_MODE_ADDR             0x000c
#define CUSTOM_SET_TIME_MODE_ADDR               0x000d
#define CUSTOM_SET_VITA_TIMESTAMP_LOW_ADDR      0x000e
#define CUSTOM_SET_VITA_TIMESTAMP_HIGH_ADDR     0x000f
#define CUSTOM_SET_TX_TIMESTAMP_LOW_ADDR        0x0010
#define CUSTOM_SET_TX_TIMESTAMP_HIGH_ADDR       0x0011

#define CUSTOM_SET_CHANNEL_ENABLE_ADDR          0x0012

#define CUSTOM_SET_RX_SAMPLE_NUMS_ADDR          0x0013
#define CUSTOM_SET_CAPTURE_START_ADDR           0x0014
#define CUSTOM_SET_RX_MODE                      0x0015
#define CUSTOM_SET_RX_MODE_EXIT                 0x0016
#define CUSTOM_SET_RX_STREAM_START              0x0017
#define CUSTOM_SET_RX_MAX_PACKET_BYTES          0x0018
#define CUSTOM_SET_SYNC_RX_TIMESTAMPS_HI        0x0019
#define CUSTOM_SET_SYNC_RX_TIMESTAMPS_LO        0x001a
#define CUSTOM_SET_START_RX                     0x001b
#define CUSTOM_SET_STOP_RX                      0x001c
#define CUSTOM_SET_DMA_S2MM_PKT_PER_BURST       0x001d

#define CUSTOM_SET_TX_SAMPLES_PER_PACKET        0x001e
#define CUSTOM_SET_TX_SOURCE_SEL                0x001f
#define CUSTOM_SET_TX_IGNORE_TIMESTAMPS         0x0020
#define CUSTOM_SET_TX_NOISE_CFG_START_IDX       0x0021
#define CUSTOM_SET_TX_NOISE_CFG_STOP_IDX        0x0022
#define CUSTOM_SET_TX_DDS_CTRL_WORD             0x0023

#define CUSTOM_SET_SWAP_IQ                      0x0024
#define CUSTOM_SET_START_TX                     0x0025
#define CUSTOM_SET_STOP_TX                      0x0026

#define CUSTOM_SET_XFFT_ENABLE_ADDR             0x0027
#define CUSTOM_SET_XFFT_OVERLAP_ADDR            0x0028
#define CUSTOM_SET_XFFT_FFT_LEN                 0x0029

#define CUSTOM_SET_TIME_SYNC                    0x002A
#define CUSTOM_SET_RF_FRONT_DSA_ATT             0x002B
#define CUSTOM_SET_SAMPLE_RATE_DY               0x002C
#define CUSTOM_SET_DMA_MODE                     0x002D
#define CUSTOM_SET_LVDS_IF_RST                  0x002E
#define CUSTOM_SET_RX_CH1_LO_FREQ_ADDR          0x0031
#define CUSTOM_SET_TX_CH1_LO_FREQ_ADDR          0x0032
#define CUSTOM_SET_VITA_TIMESTAMP_ADDR          0x0033
#define CUSTOM_SET_TX_TIMESTAMP_ADDR            0x0034
#define CUSTOM_SET_RECORD_DMA_BLOCK_SIZE        0x0035
#define CUSTOM_SET_RECORD_LENGTH_BYTES          0x0036
#define CUSTOM_SET_RECORD_START                 0x0037
#define CUSTOM_SET_RECORD_DMA_READ_NEXT         0x0038
#define CUSTOM_SET_REPLAY_LENGTH_BYTES          0x0039
#define CUSTOM_SET_REPLAY_START                 0x003a
#define CUSTOM_SET_REPLAY_STOP                  0x003b
#define CUSTOM_SET_REPLAY_DMA_WRITE_NEXT        0x003c
#define CUSTOM_SET_VCXO_REF_SOURCE               0x003d
#define CUSTOM_SET_VCXO_DAC_VALUE                0x003e

// #define CUSTOM_SET_STREAM_RX_TIMESTAMP_EN    0x0040
// #define CUSTOM_SET_STREAM_RX_BUFFER_SIZE     0x0041
// #define CUSTOM_SET_STREAM_RX_PACKET_SIZE     0x0042
// #define CUSTOM_SET_STREAM_TX_TIMESTAMP_EN    0x0043
// #define CUSTOM_SET_STREAM_TX_BUFFER_SIZE     0x0044
// #define CUSTOM_SET_REMOTE_DATA_PORT_ADDR     0x0045

#define CUSTOM_SET_RB_ADDR                      0xFFFF

#define CUSTOM_RB_GET_RX_CH1_GAIN_ADDR          0x0001
/* 0x0002 reserved: RX_CH2 gain readback on dual-channel variants */
#define CUSTOM_RB_GET_TX_CH1_ATTEN_ADDR          0x0003
/* 0x0004 reserved: TX_CH2 gain readback on dual-channel variants */
#define CUSTOM_RB_GET_RX_CH1_AGC_MODE_ADDR      0x0005
/* 0x0006 reserved: RX_CH2 AGC mode readback on dual-channel variants */

#define CUSTOM_RB_GET_SAMPLE_CLOCK_RATE_ADDR    0x0007
#define CUSTOM_RB_GET_ACTIVE_CHANNEL_ADDR       0x0008

/* Legacy split LO readback addresses 0x0009-0x000c are no longer used by E206. */

#define CUSTOM_RB_GET_RX_CH1_RSSI_ADDR          0x000d
/* 0x000e reserved: RX_CH2 RSSI readback on dual-channel variants */

#define CUSTOM_RB_GET_TIMING_MODE_ADDR          0x000f
#define CUSTOM_RB_GET_VITA_TIME_ADDR            0x0010
#define CUSTOM_RB_GET_VITA_TIME_LAST_PPS_ADDR   0x0011

#define CUSTOM_RB_GET_RX_PACKET                 0x0012
#define CUSTOM_RB_XFFT_ONE_BLOCK_ADDR           0x0013
#define CUSTOM_RB_TX_STREAM_BUFFER_STATUS       0x0014
#define CUSTOM_RB_GET_RECORD_STATUS             0x0015
#define CUSTOM_RB_GET_RECORD_LENGTH_BYTES       0x0016
#define CUSTOM_RB_GET_RECORD_DMA_BLOCK_SIZE     0x0017
#define CUSTOM_RB_GET_RECORD_TRANSFERED_LEN     0x0018
#define CUSTOM_RB_GET_RECORD_DMA_OFFSET         0x0019
#define CUSTOM_RB_GET_RECORD_DMA_LAST_BYTES     0x001a
#define CUSTOM_RB_GET_REPLAY_LENGTH_BYTES       0x001b
#define CUSTOM_RB_GET_REPLAY_DMA_OFFSET         0x001c
#define CUSTOM_RB_GET_REPLAY_DMA_LAST_BYTES     0x001d
#define CUSTOM_RB_GET_RX_CH1_LO_FREQ_ADDR        0x001e
#define CUSTOM_RB_GET_TX_CH1_LO_FREQ_ADDR        0x001f
#define CUSTOM_RB_GET_VCXO_STATUS                 0x0020

#define MAX_TX_BULK_SIZE (8192*4)
#ifndef MIN
#define MIN(x, y)  ((x < y)?x:y)
#endif
#define E100_PACKET_HEADER_BYTES 16u
#define E100_CONTROL_FRAME_BYTES 32u
#define E100_IQ_UDP_BYTES 1472u


typedef struct commad_config{
    uint32_t addr;
    uint32_t data;
    uint64_t data64;
    uint16_t cmd_id;
    uint8_t flags;
    uint8_t target;
} commad_config_t;



enum packet_type_t {
    // VRT language:
    PACKET_TYPE_CTRL    = 0x5501,
    PACKET_TYPE_RESP    = 0x5502,
    PACKET_TYPE_RX_IQ   = 0x5503,
    PACKET_TYPE_TX_IQ   = 0x5504,
    PACKET_TYPE_TX_FC   = 0x5505,
};


typedef struct e100_header
{
    uint16_t magic_type;
    uint16_t seq;
    uint8_t  sid;
    uint32_t packet_len;
    uint64_t timestamp;

} e100_header_t;

typedef struct e100_manager{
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
    uint16_t command_cmd_id;
    uint16_t data_port_command_cmd_id;

    uint64_t tx_seqno;

    int udp_cmd_port;
    int udp_data_port;
    int sockfd_data;
    int sockfd_cmd;
} e100_manager;


typedef struct
{	/* Timestamp / sequence number */
	uint64_t seqno;

} data_ip_hdr_t;


int32_t e100_manager_init(e100_manager * manager, int16_t cmd_port, int16_t data_port);
int32_t e100_manager_init_cmd_only(e100_manager * manager, int16_t cmd_port);
int32_t e100_exit(e100_manager * manager);

int32_t e100_udp_stream_send_packet(e100_manager * manager, uint8_t * buf, uint32_t buffer_len_bytes, bool timestamping_enabled);
int32_t e100_udp_stream_recv_packet(e100_manager * manager, uint8_t * buf, uint32_t buffer_len_bytes, bool timestamping_enabled);
int32_t e100_udp_data_send_iq(e100_manager *manager, const void *buf, uint32_t len, uint64_t seqno);
int32_t e100_udp_data_recv_iq(e100_manager *manager, void *buf, uint32_t len, uint64_t *seqno);
int32_t e100_udp_data_drain_iq_hello(e100_manager *manager);

int32_t e100_udp_stream_send_packet1(e100_manager * manager, uint8_t * buf, uint32_t buffer_len_bytes, bool timestamping_enabled);
int32_t e100_udp_stream_recv_packet1(e100_manager * manager, uint8_t * buf, uint32_t buffer_len_bytes, bool timestamping_enabled);

int32_t e100_udp_stream_send_packet2(e100_manager * manager, uint8_t * buf, uint32_t buffer_len_bytes, bool timestamping_enabled);
int32_t e100_udp_stream_recv_packet2(e100_manager * manager, uint8_t * buf, uint32_t buffer_len_bytes, bool timestamping_enabled);

int32_t e100_cmd_wait_for_command(e100_manager * manager, commad_config_t * command);
void e100_cmd_send_response(e100_manager * manager, uint64_t response);

int32_t e100_data_wait_for_command(e100_manager * manager, commad_config_t * command);
void e100_data_send_response(e100_manager * manager, uint64_t response);




#endif
