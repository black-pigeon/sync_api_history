#define _GNU_SOURCE
#include <sys/socket.h> // struct mmsghdr
#include <errno.h>
#include <inttypes.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/epoll.h>
#include <sys/eventfd.h>
#include <sys/timerfd.h>
#include <syscall.h>
#include <time.h>
#include <unistd.h>

#include <stdlib.h>     // 为了 calloc
#include <sys/uio.h>    // struct iovec
#include <unistd.h>
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <netinet/in.h>
#include "e100_manager.h"
// #include "chdr_header.h"

#define E100_CTRL_BYTES E100_CONTROL_FRAME_BYTES
#define E100_RESP_BYTES E100_CONTROL_FRAME_BYTES
#define E100_CMD_WRITE_REG 0x0002u
#define E100_CMD_READ_REG 0x0003u
#define E100_FLAG_READ 0x01u
#define E100_FLAG_WRITE 0x02u
#define E100_DATA_SOCKET_TIMEOUT_US 1000000u
#define E100_DATA_SEND_READY_RETRIES 5u


void serialize_hdr(uint32_t * buf, e100_header_t *  hdr){
    buf[0] = (((uint32_t)hdr->sid) << 24) | (hdr->packet_len);
    buf[1] = (((uint32_t)hdr->magic_type) << 16) | (hdr->seq);
    buf[2] = hdr->timestamp & 0xFFFFFFFF;
    buf[3] = (hdr->timestamp >> 32) & 0xFFFFFFFF;
}

void deserialize_hdr(uint32_t * buf, e100_header_t *  hdr){
    
    hdr->sid = (buf[0] >> 24);
    hdr->packet_len = buf[0] & 0xFFFFFF;
    hdr->magic_type = buf[1] >> 16;
    hdr->seq = buf[1] & 0xFFFF;
    hdr->timestamp = (((uint64_t)buf[3]) << 32) | buf[2];


}

static int parse_command_payload(const uint32_t *buf_ptr, ssize_t packet_bytes, const e100_header_t *packet_info, commad_config_t *command)
{
    memset(command, 0, sizeof(*command));

    if (packet_bytes != E100_CTRL_BYTES || packet_info->packet_len != E100_CTRL_BYTES) {
        printf("Warning: bad CTRL packet length field %u for recv size %zd\n",
               packet_info->packet_len, packet_bytes);
        return -1;
    }

    command->cmd_id = (uint16_t)(buf_ptr[4] & 0xFFFFu);
    command->flags = (uint8_t)((buf_ptr[4] >> 16) & 0xFFu);
    command->target = (uint8_t)((buf_ptr[4] >> 24) & 0xFFu);
    command->addr = buf_ptr[5];
    command->data = buf_ptr[6];
    command->data64 = ((uint64_t)buf_ptr[7] << 32) | buf_ptr[6];

    if (command->cmd_id == E100_CMD_READ_REG) {
        command->data = command->addr;
        command->addr = CUSTOM_SET_RB_ADDR;
        command->data64 = command->data;
    } else if (command->cmd_id != E100_CMD_WRITE_REG) {
        printf("Warning: unsupported CTRL cmd_id 0x%04x\n", command->cmd_id);
        return -1;
    }

    return 0;
}

int32_t e100_manager_init(e100_manager * manager, int16_t cmd_port, int16_t data_port){
    memset(manager, 0, sizeof(*manager));
    manager->sockfd_cmd = -1;
    manager->sockfd_data = -1;

    memset(&manager->serv_cmd_addr, 0, sizeof(manager->serv_cmd_addr));
    manager->serv_cmd_addr.sin_family = AF_INET;                  // Internet address family
    manager->serv_cmd_addr.sin_addr.s_addr = htonl(INADDR_ANY);   // Any incoming interface
    manager->serv_cmd_addr.sin_port = htons(cmd_port);           // Local port
    manager->udp_cmd_port = cmd_port;

    // Create socket for receiving datagrams
    if ((manager->sockfd_cmd = socket(AF_INET, SOCK_DGRAM | SOCK_NONBLOCK, 0)) < 0){
        printf("Unable to create the command socket\r\n");
        return -1;
    }


    // Set the socket as reusable
    int true_v = 1;
    if (setsockopt(manager->sockfd_cmd, SOL_SOCKET, SO_REUSEADDR, &true_v, sizeof (int))!=0){
        printf("Unable to make the command socket reusable\r\n");
        return -1;
    }


    // Bind to the local address
    if (bind(manager->sockfd_cmd, (struct sockaddr *) &manager->serv_cmd_addr, sizeof(manager->serv_cmd_addr)) < 0){
        printf("Unable to bind the cmd socket\r\n");
        perror("Unable to bind the cmd socket");
        return -1;
    }
        
    memset(&manager->serv_data_addr, 0, sizeof(manager->serv_data_addr));
    manager->serv_data_addr.sin_family = AF_INET;                  // Internet address family
    manager->serv_data_addr.sin_addr.s_addr = htonl(INADDR_ANY);   // Any incoming interface
    manager->serv_data_addr.sin_port = htons(data_port);           // Local port
    manager->udp_data_port = data_port;

    // Create socket for receiving datagrams
    if ((manager->sockfd_data = socket(AF_INET, SOCK_DGRAM | SOCK_NONBLOCK, 0)) < 0){
        printf("Unable to create the data socket\r\n");
        return -1;
    }

    // Get the current send buffer size
    int send_size;
	socklen_t size_len = sizeof(send_size);
    if (getsockopt(manager->sockfd_data, SOL_SOCKET, SO_SNDBUF, &send_size, &size_len) == -1)
	{
        perror("getsockopt for send buffer size");
        return 1;
    }

    // Get the current receive buffer size
    int recv_size;
    size_len = sizeof(recv_size);
    if (getsockopt(manager->sockfd_data, SOL_SOCKET, SO_RCVBUF, &recv_size, &size_len) == -1)
	{
        perror("getsockopt for receive buffer size");
        return 1;
    }

	// Report current sizes
    printf("Current socket send = %d receive = %d\n", send_size, recv_size);

	// Set the send buffer size
	send_size = 524288;
    if (setsockopt(manager->sockfd_data, SOL_SOCKET, SO_SNDBUF, &send_size, sizeof(send_size)) == -1)
	{
        perror("setsockopt for send buffer size");
        return 1;
    }

	// Set the receive buffer size
	recv_size = 524288;
    if (setsockopt(manager->sockfd_data, SOL_SOCKET, SO_RCVBUF, &recv_size, sizeof(send_size)) == -1)
	{
        perror("setsockopt for receive buffer size");
        return 1;
    }

    // Get the updated send buffer size
	size_len = sizeof(send_size);
    if (getsockopt(manager->sockfd_data, SOL_SOCKET, SO_SNDBUF, &send_size, &size_len) == -1)
	{
        perror("getsockopt for send buffer size");
        return 1;
    }

    // Get the updated receive buffer size
    size_len = sizeof(recv_size);
    if (getsockopt(manager->sockfd_data, SOL_SOCKET, SO_RCVBUF, &recv_size, &size_len) == -1)
	{
        perror("getsockopt for receive buffer size");
        return 1;
    }

	// Report updated sizes
    printf("Updated socket send = %d receive = %d\n", send_size, recv_size);

            

    // Set the socket as reusable
    true_v = 1;
    if (setsockopt(manager->sockfd_data, SOL_SOCKET, SO_REUSEADDR, &true_v, sizeof (int))!=0){
        printf("Unable to make the data socket reusable\r\n");
        return  -1;
    }
        

    // Bind to the local address
    if (bind(manager->sockfd_data, (struct sockaddr *) &manager->serv_data_addr, sizeof(manager->serv_data_addr)) < 0){
        printf("Unable to bind the data socket\r\n");
        perror("Unable to bind the data socket");
        return -1;
    }

    fifo_init(&manager->seq_fifo);
    fifo_init(&manager->data_port_seq_fifo);
    manager->udp_packet_size = 1472; // max udp size 1500-20-8
    manager->tx_seqno = 0;
    return 0 ;
}

int32_t e100_manager_init_cmd_only(e100_manager * manager, int16_t cmd_port)
{
    memset(manager, 0, sizeof(*manager));
    manager->sockfd_cmd = -1;
    manager->sockfd_data = -1;

    memset(&manager->serv_cmd_addr, 0, sizeof(manager->serv_cmd_addr));
    manager->serv_cmd_addr.sin_family = AF_INET;
    manager->serv_cmd_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    manager->serv_cmd_addr.sin_port = htons(cmd_port);
    manager->udp_cmd_port = cmd_port;

    if ((manager->sockfd_cmd = socket(AF_INET, SOCK_DGRAM | SOCK_NONBLOCK, 0)) < 0){
        printf("Unable to create the command socket\r\n");
        return -1;
    }

    {
        int true_v = 1;
        if (setsockopt(manager->sockfd_cmd, SOL_SOCKET, SO_REUSEADDR, &true_v, sizeof(int)) != 0){
            printf("Unable to make the command socket reusable\r\n");
            close(manager->sockfd_cmd);
            manager->sockfd_cmd = -1;
            return -1;
        }
    }

    if (bind(manager->sockfd_cmd, (struct sockaddr *)&manager->serv_cmd_addr, sizeof(manager->serv_cmd_addr)) < 0){
        printf("Unable to bind the cmd socket\r\n");
        perror("Unable to bind the cmd socket");
        close(manager->sockfd_cmd);
        manager->sockfd_cmd = -1;
        return -1;
    }

    fifo_init(&manager->seq_fifo);
    manager->udp_packet_size = 1472;
    manager->tx_seqno = 0;
    return 0;
}


int32_t e100_exit(e100_manager * manager){
    if (manager->sockfd_cmd >= 0) {
        close(manager->sockfd_cmd);
        manager->sockfd_cmd = -1;
    }
    if (manager->sockfd_data >= 0) {
        close(manager->sockfd_data);
        manager->sockfd_data = -1;
    }
    return 0;
}

int32_t e100_udp_stream_recv_packet1(e100_manager * manager, uint8_t * buf, uint32_t buffer_len_bytes, bool timestamping_enabled){
    struct iovec recv_iov = {
        .iov_base = buf,
        .iov_len = buffer_len_bytes  // 严格匹配约定长度
    };

    struct msghdr recv_msg = {
        .msg_name = &manager->client_data_addr,
        .msg_namelen =  sizeof(manager->client_data_addr),
        .msg_iov = &recv_iov,
        .msg_iovlen = 1,
        .msg_control = NULL,
        .msg_controllen = 0,
        .msg_flags = 0
    };

    ssize_t n = recvmsg(manager->sockfd_data, &recv_msg, 0);
    if (n < 0) {
        perror("recvmsg failed");
    }
    return 0;
}

int8_t wait_for_recv_ready( e100_manager * manager, double timeout)
{
    struct timeval tv;
    struct timeval *ptv = NULL;

    if (timeout > 0.0) {
        //setup timeval for timeout
        //If the tv_usec > 1 second on some platforms, select will
        //error EINVAL: An invalid timeout interval was specified.
        tv.tv_sec = (int)timeout;
        tv.tv_usec = (int)(timeout * 1000000) % 1000000;
        ptv = &tv;
    }
    //setup rset for timeout
    fd_set rset;
    FD_ZERO(&rset);
    FD_SET(manager->sockfd_data, &rset);

    //http://www.gnu.org/s/hello/manual/libc/Interrupted-Primitives.html
    //This macro is provided with gcc to properly deal with EINTR.
    //If not provided, define an empty macro, assume that is OK
#ifndef TEMP_FAILURE_RETRY
#define TEMP_FAILURE_RETRY(x) (x)
#endif

    //call select with timeout on receive socket
#if defined(__WINDOWS_) || defined(_WIN32)
    return TEMP_FAILURE_RETRY(select(0, &rset, NULL, NULL, ptv)) > 0;
#else
    return TEMP_FAILURE_RETRY(select(manager->sockfd_data + 1, &rset, NULL, NULL, ptv)) > 0;
#endif
}


int32_t e100_udp_stream_recv_packet2(e100_manager * manager, uint8_t * buf, uint32_t buffer_len_bytes, bool timestamping_enabled){
    socklen_t addr_len = sizeof(struct sockaddr_in);
    int32_t ret;
    char *buf_ptr = (char *)buf;
    uint32_t all_bytes = buffer_len_bytes;
    uint32_t remain = 0;
    uint32_t nrecv = 0;

    do {
        remain = all_bytes - nrecv;
retry:		ret = recvfrom(manager->sockfd_data, buf_ptr, remain, 0, 
                (struct sockaddr *)&manager->client_data_addr, &addr_len);
        if (ret < 0) {
            if (errno == EINTR)
                goto retry;
            printf("stream_recv_packet recv data error %s!\n", strerror(errno));
            return -ETIMEDOUT;
        }
        nrecv += ret;
        buf_ptr += ret;
    } while (all_bytes != nrecv);

    return 0;
}


int32_t e100_udp_stream_recv_packet(e100_manager * manager, uint8_t * buf, uint32_t buffer_len_bytes, bool timestamping_enabled){
    // 这个函数的作用是将上位机发送而来的带时间戳的数据，转换成一个要发送给要发送给FPGA的带时间戳的数据
    // 循环接收上位机发下来的UDP包，直到填充完一个buffer所需要的完整数据
    /* Prepare scatter/gather structures */
	struct iovec iov[2];
	struct msghdr msg;
	memset(&msg, 0, sizeof(msg));
	msg.msg_iov = iov;
	msg.msg_iovlen = 2;

	/* Prepare data packet header */
	data_ip_hdr_t pkt_hdr;
	iov[0].iov_base = &pkt_hdr;
	iov[0].iov_len = sizeof(pkt_hdr);
    uint32_t iio_buffer_used = 0;

    uint32_t buffer_size_samples = buffer_len_bytes;
	if (timestamping_enabled)
	{
		buffer_size_samples -= (sizeof(uint64_t) / 4);
	}


    for (;;)
    {
		size_t buffer_offset = iio_buffer_used;
        // 判断上位机发下来的包是否带有时间戳
		if ((0 == iio_buffer_used) && (timestamping_enabled))
		{
			/* Reserve space at head of buffer for timestamp */
			buffer_offset += sizeof(uint64_t);
		}

		/* Prepare buffer pointer */
        // 接收第二部分
		iov[1].iov_base = &buf[buffer_offset];
		iov[1].iov_len = buffer_len_bytes - buffer_offset;

		/* Receive into buffers */
		int rc = recvmsg(manager->sockfd_data, &msg, 0);

		/* Receive succeeded, what did we win? Check magic */
		if ((size_t)rc < sizeof(data_ip_hdr_t))
		{
			/* Wrong header size or bad magic, possibly a naughty network application or an honest mistake */
			continue;
		}

		/* Remove packet header length from data remaining */
		rc -= sizeof(data_ip_hdr_t);

		if (0 == iio_buffer_used)
		{
			/*
			** Check packet sequence number / timestamp, discarding any out of order packets
			** Note this is fragile against time warps
			*/
			if (pkt_hdr.seqno < manager->tx_seqno)
			{
				#if GENERATE_STATS
				/* Count dropped datagram */
				dropped_seq++;
				#endif
				continue;
			}

			/* Is timestamping enabled? */
			if (timestamping_enabled)
			{
				/* Yes, copy timestamp from header to working data and start of buffer */
				manager->tx_seqno = pkt_hdr.seqno;
				*((uint64_t*)buf) = manager->tx_seqno;
			}
		}
		else
		{
			/* Check index, total and timestamp match */
			if(manager->tx_seqno != pkt_hdr.seqno)
			{
				/* Either an out of order, or duplicate block */
				#if GENERATE_STATS
				/* Count out-of-order datagram */
				out_of_order++;
				#endif

				/* Reset buffer */
				iio_buffer_used = 0;

				/* Drop packet */
				continue;
			}
		}

		/* Update buffer used */
		if ( (0 == iio_buffer_used) && (timestamping_enabled) )
		{
			iio_buffer_used += sizeof(uint64_t);
		}
		iio_buffer_used += (size_t)rc;

		/* Is buffer full */
        // 当前一个buffer已经填充完毕
		if (buffer_len_bytes == iio_buffer_used)
		{
			/* Yep, get ready to send it */
			/* Perform blocking write */

			/* Reset buffer used */
			iio_buffer_used = 0;

			/* Advance sequence number */
			manager->tx_seqno += buffer_size_samples;

			/* Break to main loop having handled an entire iio buffer */
			break;
		}
	}

    return 0;
}

int32_t e100_udp_stream_send_packet1(e100_manager * manager, uint8_t * buf, uint32_t buffer_len_bytes, bool timestamping_enabled){
    struct iovec iov = {
        .iov_base = buf,
        .iov_len = buffer_len_bytes  // 严格匹配约定长度
    };

    struct msghdr msg = {
        .msg_name = &manager->client_data_addr,
        .msg_namelen = sizeof(manager->client_data_addr),
        .msg_iov = &iov,
        .msg_iovlen = 1,
        .msg_control = NULL,
        .msg_controllen = 0,
        .msg_flags = 0
    };
    if (sendmsg(manager->sockfd_data, &msg, 0) < 0) {
        perror("sendmsg failed");
        close(manager->sockfd_data);
        exit(EXIT_FAILURE);
    }
    return 0;
}

int32_t e100_udp_stream_send_packet2(e100_manager * manager, uint8_t * buf, uint32_t buffer_len_bytes, bool timestamping_enabled){
    socklen_t addr_len = sizeof(struct sockaddr_in);
    uint32_t all_bytes = buffer_len_bytes;
    uint8_t *buf_ptr = buf;
    uint32_t remain = 0;
    uint32_t nsend = 0;
    int ret = 0;
    int32_t nbytes = 0;
    uint32_t sum= buffer_len_bytes;
    do {
        nbytes = MIN(MAX_TX_BULK_SIZE/4, sum);
        ret = sendto(manager->sockfd_data, (void *)buf_ptr, nbytes, 0, (const struct sockaddr *)&manager->client_data_addr, addr_len);
        if (ret < 0) {
            printf("%s failed: %s\n", __func__, strerror(errno));
            ret = -EIO;
            return ret;
        }
        buf_ptr += ret;
        remain = sum - ret;
        sum -= ret;
    } while (remain > 0);
    
    return 0;
}

static int wait_fd_ready(int fd, int write_ready)
{
    fd_set fds;
    struct timeval tv;
    int ret;

    FD_ZERO(&fds);
    FD_SET(fd, &fds);
    tv.tv_sec = E100_DATA_SOCKET_TIMEOUT_US / 1000000u;
    tv.tv_usec = E100_DATA_SOCKET_TIMEOUT_US % 1000000u;

    do {
        ret = select(fd + 1,
                     write_ready ? NULL : &fds,
                     write_ready ? &fds : NULL,
                     NULL,
                     &tv);
    } while (ret < 0 && errno == EINTR);

    return ret > 0 ? 0 : -1;
}

int32_t e100_udp_data_send_iq(e100_manager *manager, const void *buf,
                              uint32_t len, uint64_t seqno)
{
    const uint8_t *payload = (const uint8_t *)buf;
    uint32_t max_payload;
    uint32_t sent = 0;
    uint16_t seq = 0;

    if (!manager || manager->sockfd_data < 0 || !buf || len == 0u)
        return -1;
    max_payload = manager->udp_packet_size - E100_PACKET_HEADER_BYTES;
    if (max_payload == 0u || manager->client_data_addr.sin_family == 0) {
        fprintf(stderr, "IQ UDP send has no registered data client\n");
        return -1;
    }

    while (sent < len) {
        uint32_t hdr_words[4] = {0};
        e100_header_t hdr = {0};
        struct iovec iov[2];
        struct msghdr msg;
        uint32_t payload_bytes = len - sent;
        uint32_t ready_retries = 0;
        ssize_t ret;

        if (payload_bytes > max_payload)
            payload_bytes = max_payload;

        hdr.magic_type = PACKET_TYPE_RX_IQ;
        hdr.seq = seq++;
        hdr.sid = 0x70;
        hdr.packet_len = E100_PACKET_HEADER_BYTES + payload_bytes;
        hdr.timestamp = seqno + sent;
        serialize_hdr(hdr_words, &hdr);

        memset(&msg, 0, sizeof(msg));
        iov[0].iov_base = hdr_words;
        iov[0].iov_len = E100_PACKET_HEADER_BYTES;
        iov[1].iov_base = (void *)&payload[sent];
        iov[1].iov_len = payload_bytes;
        msg.msg_name = &manager->client_data_addr;
        msg.msg_namelen = sizeof(manager->client_data_addr);
        msg.msg_iov = iov;
        msg.msg_iovlen = 2;

        do {
            ret = sendmsg(manager->sockfd_data, &msg, 0);
            if (ret < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
                if (++ready_retries > E100_DATA_SEND_READY_RETRIES ||
                    wait_fd_ready(manager->sockfd_data, 1) < 0) {
                    fprintf(stderr,
                            "IQ UDP send timed out waiting for socket buffer, sent %u/%u bytes\n",
                            sent, len);
                    return -1;
                }
            }
        } while (ret < 0 && (errno == EAGAIN || errno == EWOULDBLOCK));

        if (ret != (ssize_t)(E100_PACKET_HEADER_BYTES + payload_bytes)) {
            if (ret < 0)
                perror("send IQ UDP packet");
            return -1;
        }

        sent += payload_bytes;
    }

    return 0;
}

int32_t e100_udp_data_recv_iq(e100_manager *manager, void *buf,
                              uint32_t len, uint64_t *seqno)
{
    uint8_t *payload = (uint8_t *)buf;
    uint8_t packet[E100_IQ_UDP_BYTES];
    uint32_t received = 0;
    bool first_packet = true;
    uint16_t expected_seq = 0;

    if (!manager || manager->sockfd_data < 0 || !buf || len == 0u)
        return -1;

    while (received < len) {
        struct sockaddr_in peer;
        socklen_t peer_len = sizeof(peer);
        e100_header_t hdr;
        uint32_t payload_bytes;
        ssize_t ret;

        do {
            ret = recvfrom(manager->sockfd_data, packet, sizeof(packet), 0,
                           (struct sockaddr *)&peer, &peer_len);
            if (ret < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
                if (wait_fd_ready(manager->sockfd_data, 0) < 0)
                    return -1;
            }
        } while (ret < 0 && (errno == EAGAIN || errno == EWOULDBLOCK));

        if (ret < 0) {
            perror("recv IQ UDP packet");
            return -1;
        }
        if (ret < (ssize_t)E100_PACKET_HEADER_BYTES)
            continue;

        deserialize_hdr((uint32_t *)packet, &hdr);
        if (hdr.magic_type != PACKET_TYPE_TX_IQ ||
            hdr.packet_len < E100_PACKET_HEADER_BYTES ||
            hdr.packet_len != (uint32_t)ret) {
            continue;
        }

        payload_bytes = hdr.packet_len - E100_PACKET_HEADER_BYTES;
        manager->client_data_addr = peer;
        if (payload_bytes == 0u)
            continue;

        if (first_packet) {
            expected_seq = hdr.seq;
            if (seqno)
                *seqno = hdr.timestamp;
            first_packet = false;
        } else if (hdr.seq != expected_seq) {
            fprintf(stderr, "Unexpected replay IQ seq: got %u expected %u\n",
                    hdr.seq, expected_seq);
            return -1;
        }
        expected_seq++;

        if (payload_bytes > (len - received))
            payload_bytes = len - received;

        memcpy(&payload[received], &packet[E100_PACKET_HEADER_BYTES], payload_bytes);
        received += payload_bytes;
    }

    return 0;
}

int32_t e100_udp_data_drain_iq_hello(e100_manager *manager)
{
    uint8_t packet[E100_PACKET_HEADER_BYTES];

    if (!manager || manager->sockfd_data < 0)
        return -1;

    for (;;) {
        struct sockaddr_in peer;
        socklen_t peer_len = sizeof(peer);
        e100_header_t hdr;
        ssize_t ret;

        ret = recvfrom(manager->sockfd_data, packet, sizeof(packet), MSG_PEEK,
                       (struct sockaddr *)&peer, &peer_len);
        if (ret < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK)
                return 0;
            perror("peek IQ UDP packet");
            return -1;
        }
        if (ret < (ssize_t)E100_PACKET_HEADER_BYTES)
            return 0;

        deserialize_hdr((uint32_t *)packet, &hdr);
        if (hdr.magic_type != PACKET_TYPE_TX_IQ ||
            hdr.packet_len != E100_PACKET_HEADER_BYTES)
            return 0;

        ret = recvfrom(manager->sockfd_data, packet, sizeof(packet), 0,
                       (struct sockaddr *)&peer, &peer_len);
        if (ret != (ssize_t)E100_PACKET_HEADER_BYTES)
            return -1;

        manager->client_data_addr = peer;
    }
}



int32_t e100_udp_stream_send_packet(e100_manager * manager, uint8_t * buf, uint32_t buffer_len_bytes, bool timestamping_enabled){
    // 这个函数的作用是将要发送给上位机的一个带时间戳的数据，根据以太网的MTU的限制，拆分成一个个带有包头时间戳的包。
    // 比如上位机本次需要接收4096个采样点的IQ数据。
    // 在1R1T模式下，那么本次传输的总共的长度就是： (4096*4+8) bytes，其中4096*8是所有采样点的字节长度，8是时间戳字节长度
    // 根据UDP的MTU需要将这个4096*8+8的字节的数据进行拆包发送
    // UDP 的MTU是1500，除去IP头和UDP头剩余的是一个UDP包可以承载的数据量1500-20-8 = 1472;
    // 为了能够拆包，再这里是简单地将时间戳添加到每一个UDP包的包头。那么每个UDP能承载的IQ数据就是1472-8 = 1464字节;
    // 由于使用sendmsg方法将IQ数据发送到上位机，因此需要提前计算好所需要的包的个数。
    // 计算的方法是： 1472*n >= (4096*4+8), 取第一个满足的n的值，也就是12个包
    // 也可以按照下面的方法： [(4096*4 + 1464-1)/1464]=12
    // 根据这个包的个数来构建每一个要发送的msg的信息

    // 每个UDP包除去8字节包头的字节长度
    uint32_t packet_payload_size_bytes = manager->udp_packet_size - sizeof(data_ip_hdr_t);
    uint32_t packets_per_buffer = 0;
    // 一整个buffer当中除去时间戳的字节长度
    uint32_t buffer_payload_len_bytes;
    if (timestamping_enabled)
    {
        buffer_payload_len_bytes = buffer_len_bytes - sizeof(uint64_t);
    }
    
    // 计算一个buffer需要使用多少个UDP包进行传输
    packets_per_buffer = (buffer_payload_len_bytes + (packet_payload_size_bytes - 1U)) / packet_payload_size_bytes;
    
    // 准备所有要发送到上位机的msg
    struct mmsghdr *arr_mmsg_hdrs;
	struct iovec *arr_iovs;
    data_ip_hdr_t *arr_pkt_hdrs;
    
    /* Allocate multiple message header structure, which will hold pointers to individual messages and send results */
    arr_mmsg_hdrs = calloc(packets_per_buffer, sizeof(struct mmsghdr));

	/* For each msg we require two io vectors (one for the header and one for the data) */
	arr_iovs = calloc(2 * packets_per_buffer, sizeof(struct iovec));

	/* We require a fixed header for each data block */
	arr_pkt_hdrs = calloc(packets_per_buffer, sizeof(data_ip_hdr_t));
    /* Pre-populate fixed fields */
	for (size_t i = 0; i < packets_per_buffer; i++)
	{
		/* Each message will be sent to the same address */
		arr_mmsg_hdrs[i].msg_hdr.msg_name = &manager->client_data_addr;
		arr_mmsg_hdrs[i].msg_hdr.msg_namelen = sizeof(manager->client_data_addr);

		/* Each message makes use of two IOVs (one for the header and one for the data) */
		arr_mmsg_hdrs[i].msg_hdr.msg_iov = &arr_iovs[2 * i];
		arr_mmsg_hdrs[i].msg_hdr.msg_iovlen = 2;

		/* First IOV of each pair points at packet header, next will point at payload and be updated just before tranmission */
		arr_iovs[(2 * i) + 0].iov_base = &arr_pkt_hdrs[i];
		arr_iovs[(2 * i) + 0].iov_len = sizeof(data_ip_hdr_t);
		arr_iovs[(2 * i) + 1].iov_base = NULL;
		if (i < (packets_per_buffer - 1))
		{
			/* Not the last packet, therefore must be full */
			arr_iovs[(2 * i) + 1].iov_len = manager->udp_packet_size - sizeof(data_ip_hdr_t);
		}
		else
		{
			/* Last packet, work out how many bytes of the payload it will contain */
			size_t iio_buffer_size_exc_timestamp = buffer_len_bytes - sizeof(uint64_t);
			arr_iovs[(2 * i) + 1].iov_len = sizeof(data_ip_hdr_t) + (iio_buffer_size_exc_timestamp % packet_payload_size_bytes);
		}
	}

    // 包头的开始是时间戳
    uint64_t seqno= *((uint64_t*)buf);
    size_t buffer_remaining = buffer_len_bytes - sizeof(uint64_t);

    /* Prepare multi-message send structures */
	for (size_t i = 0; i < packets_per_buffer; i++)
	{
		/* Set sequence number for packet */
		arr_pkt_hdrs[i].seqno = seqno;

		/* Set data pointer for packet */
		arr_iovs[(2 * i) + 1].iov_base = &buf[8+packet_payload_size_bytes*packets_per_buffer];
	}

    if ((int)packets_per_buffer != sendmmsg(manager->sockfd_data, arr_mmsg_hdrs, packets_per_buffer, 0))
    {
       printf("send msg failed\r\n");
    }

    free(arr_mmsg_hdrs);
    free(arr_iovs);
    free(arr_pkt_hdrs);

    return 0;
}

int32_t e100_cmd_wait_for_command(e100_manager * manager, commad_config_t * command){
    uint8_t recv_buf[E100_CTRL_BYTES] = {};
    uint32_t * buf_ptr = (uint32_t*)recv_buf;

    struct iovec recv_iov = {
        .iov_base = recv_buf,
        .iov_len = E100_CTRL_BYTES
    };

    struct msghdr recv_msg = {
        .msg_name = &manager->client_cmd_addr,
        .msg_namelen = sizeof(manager->client_cmd_addr),
        .msg_iov = &recv_iov,
        .msg_iovlen = 1,
        .msg_control = NULL,
        .msg_controllen = 0,
        .msg_flags = 0
    };

    ssize_t n = recvmsg(manager->sockfd_cmd, &recv_msg, 0);
    if (n < 0) {
        if (errno != EAGAIN && errno != EWOULDBLOCK) {
            perror("recvmsg failed");
        }
        return -1;
    } else if (n != E100_CTRL_BYTES) {
        printf("Warning: Received %zd bytes (expected %u)\n", n, E100_CTRL_BYTES);
        return -1;
    }

    e100_header_t packet_info;
    deserialize_hdr((uint32_t*)buf_ptr, &packet_info);
    if (packet_info.magic_type != PACKET_TYPE_CTRL) {
        printf("Warning: ignoring non-CTRL packet on cmd port, magic 0x%04x\n",
               packet_info.magic_type);
        return -1;
    }

    manager->command_seq = packet_info.seq;
    fifo_enqueue(&manager->seq_fifo, manager->command_seq );

    int parse_ret = parse_command_payload(buf_ptr, n, &packet_info, command);
    manager->command_cmd_id = command->cmd_id;
    return parse_ret;
}

void e100_cmd_send_response(e100_manager * manager, uint64_t response){
    uint32_t send_buf[8] = {};
    e100_header_t packet_info;
    fifo_dequeue(&manager->seq_fifo, &manager->response_seq);

    packet_info.magic_type = PACKET_TYPE_RESP;
    packet_info.seq = manager->response_seq;
    packet_info.sid = 0x70;
    packet_info.packet_len = E100_RESP_BYTES;
    packet_info.timestamp = 0;

    serialize_hdr((uint32_t *)send_buf, &packet_info);

    send_buf[4] = manager->command_cmd_id;
    send_buf[5] = response & 0xFFFFFFFFu;
    send_buf[6] = (uint32_t)(response >> 32);
    send_buf[7] = 0u;

    // e100_udp_send_packet(manager->sockfd_cmd, send_buf, packet_info.packet_len, &manager->client_cmd_addr);

    uint8_t * buf_ptr = (uint8_t *)send_buf;
    struct iovec iov = {
        .iov_base = buf_ptr,
        .iov_len = packet_info.packet_len  // 严格匹配约定长度
    };

    struct msghdr msg = {
        .msg_name = &manager->client_cmd_addr,
        .msg_namelen = sizeof(manager->client_cmd_addr),
        .msg_iov = &iov,
        .msg_iovlen = 1,
        .msg_control = NULL,
        .msg_controllen = 0,
        .msg_flags = 0
    };
    if (sendmsg(manager->sockfd_cmd, &msg, 0) < 0) {
        perror("sendmsg failed");
        close(manager->sockfd_cmd);
        exit(EXIT_FAILURE);
    }
}

int32_t e100_data_wait_for_command(e100_manager * manager,  commad_config_t * command){
    uint8_t recv_buf[E100_CTRL_BYTES] = {};
    uint32_t * buf_ptr = (uint32_t*)recv_buf;
    struct sockaddr_in peer;
    socklen_t peer_len = sizeof(peer);

    struct iovec recv_iov = {
        .iov_base = recv_buf,
        .iov_len = E100_CTRL_BYTES
    };

    struct msghdr recv_msg = {
        .msg_name = &peer,
        .msg_namelen = peer_len,
        .msg_iov = &recv_iov,
        .msg_iovlen = 1,
        .msg_control = NULL,
        .msg_controllen = 0,
        .msg_flags = 0
    };

    ssize_t n = recvmsg(manager->sockfd_data, &recv_msg, 0);
    if (n < 0) {
        if (errno != EAGAIN && errno != EWOULDBLOCK) {
            perror("recvmsg failed");
        }
        return -1;
    } else if (n < (ssize_t)E100_PACKET_HEADER_BYTES) {
        printf("Warning: Received %zd bytes (expected at least %u)\n",
               n, E100_PACKET_HEADER_BYTES);
        return -1;
    }

    e100_header_t packet_info;

    deserialize_hdr((uint32_t*)buf_ptr, &packet_info);
    if (packet_info.magic_type == PACKET_TYPE_TX_IQ &&
        packet_info.packet_len == (uint32_t)n) {
        manager->client_data_addr = peer;
        if (packet_info.packet_len == E100_PACKET_HEADER_BYTES)
            return -1;
        return -1;
    }

    if (n != E100_CTRL_BYTES) {
        printf("Warning: Received %zd bytes (expected %u)\n", n, E100_CTRL_BYTES);
        return -1;
    }

    if (packet_info.magic_type != PACKET_TYPE_CTRL) {
        printf("Warning: ignoring non-CTRL packet on data port, magic 0x%04x\n",
               packet_info.magic_type);
        return -1;
    }

    manager->client_data_addr = peer;
    manager->data_port_command_seq = packet_info.seq;
    fifo_enqueue(&manager->data_port_seq_fifo, manager->data_port_command_seq);

    int parse_ret = parse_command_payload(buf_ptr, n, &packet_info, command);
    manager->data_port_command_cmd_id = command->cmd_id;
    return parse_ret;
    
}


void e100_data_send_response(e100_manager * manager, uint64_t response){
    uint32_t send_buf[8] = {};
    e100_header_t packet_info;
    fifo_dequeue(&manager->data_port_seq_fifo, &manager->data_port_response_seq);

    packet_info.magic_type = PACKET_TYPE_RESP;
    packet_info.seq = manager->data_port_response_seq;
    packet_info.sid = 0x70;
    packet_info.packet_len = E100_RESP_BYTES;
    packet_info.timestamp = 0;

    serialize_hdr((uint32_t *)send_buf, &packet_info);

    send_buf[4] = manager->data_port_command_cmd_id;
    send_buf[5] = response & 0xFFFFFFFFu;
    send_buf[6] = (uint32_t)(response >> 32);
    send_buf[7] = 0u;

    // e100_udp_send_packet(manager->sockfd_cmd, send_buf, packet_info.packet_len, &manager->client_cmd_addr);

    uint8_t * buf_ptr = (uint8_t *)send_buf;
    struct iovec iov = {
        .iov_base = buf_ptr,
        .iov_len = packet_info.packet_len  // 严格匹配约定长度
    };

    struct msghdr msg = {
        .msg_name = &manager->client_data_addr,
        .msg_namelen = sizeof(manager->client_data_addr),
        .msg_iov = &iov,
        .msg_iovlen = 1,
        .msg_control = NULL,
        .msg_controllen = 0,
        .msg_flags = 0
    };
    if (sendmsg(manager->sockfd_data, &msg, 0) < 0) {
        perror("sendmsg failed");
        close(manager->sockfd_cmd);
        exit(EXIT_FAILURE);
    }

}
