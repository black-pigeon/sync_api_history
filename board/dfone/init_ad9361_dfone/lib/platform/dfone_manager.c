#define _GNU_SOURCE
#include <sys/socket.h> // struct mmsghdr
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <poll.h>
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
#include <netinet/tcp.h>
#include "dfone_manager.h"
// #include "chdr_header.h"

enum {
    DFONE_TCP_SEND_POLL_TIMEOUT_MS = 1000,
    DFONE_TCP_SEND_IDLE_TIMEOUT_MS = 120000
};

static uint64_t dfone_monotonic_ms(void)
{
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return 0;
    }
    return (uint64_t)ts.tv_sec * 1000ULL + (uint64_t)ts.tv_nsec / 1000000ULL;
}

static int dfone_set_socket_nonblocking(int fd)
{
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags < 0) {
        return -1;
    }
    if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0) {
        return -1;
    }
    return 0;
}

static int dfone_accept_nonblocking(int listen_fd, struct sockaddr_in *client_addr)
{
    socklen_t addr_len = sizeof(*client_addr);
    int fd = accept4(listen_fd, (struct sockaddr *)client_addr, &addr_len, SOCK_NONBLOCK);
    if (fd < 0 && errno == ENOSYS) {
        fd = accept(listen_fd, (struct sockaddr *)client_addr, &addr_len);
        if (fd >= 0) {
            if (dfone_set_socket_nonblocking(fd) < 0) {
                close(fd);
                return -1;
            }
        }
    }
    return fd;
}

static int dfone_tcp_recv_exact(int fd, uint8_t *buf, size_t *have, size_t want)
{
    while (*have < want) {
        ssize_t n = recv(fd, buf + *have, want - *have, 0);
        if (n == 0) {
            return 0;
        }
        if (n < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                return 1;
            }
            return -1;
        }
        *have += (size_t)n;
    }
    return 2;
}

static int dfone_tcp_send_all(int fd, const uint8_t *buf, size_t len)
{
    size_t sent = 0;
    uint64_t last_progress_ms = dfone_monotonic_ms();

    while (sent < len) {
        ssize_t n = send(fd, buf + sent, len - sent, MSG_NOSIGNAL);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                struct pollfd pfd = {
                    .fd = fd,
                    .events = POLLOUT,
                    .revents = 0
                };
                int poll_ret = poll(&pfd, 1, DFONE_TCP_SEND_POLL_TIMEOUT_MS);
                if (poll_ret < 0) {
                    if (errno == EINTR) {
                        continue;
                    }
                    return -1;
                }
                if (poll_ret == 0) {
                    const uint64_t now_ms = dfone_monotonic_ms();
                    if (last_progress_ms != 0 && now_ms != 0 &&
                        now_ms - last_progress_ms >= DFONE_TCP_SEND_IDLE_TIMEOUT_MS) {
                        errno = ETIMEDOUT;
                        return -1;
                    }
                    continue;
                }
                if ((pfd.revents & (POLLERR | POLLHUP | POLLNVAL)) != 0) {
                    errno = ECONNRESET;
                    return -1;
                }
                if ((pfd.revents & POLLOUT) == 0) {
                    continue;
                }
                continue;
            }
            return -1;
        }
        if (n == 0) {
            errno = ECONNRESET;
            return -1;
        }
        sent += (size_t)n;
        last_progress_ms = dfone_monotonic_ms();
    }
    return 0;
}

static void dfone_tune_tcp_socket(int fd, int send_buf_bytes, int recv_buf_bytes)
{
    int enable = 1;
    if (send_buf_bytes > 0) {
        (void)setsockopt(fd, SOL_SOCKET, SO_SNDBUF, &send_buf_bytes, sizeof(send_buf_bytes));
    }
    if (recv_buf_bytes > 0) {
        (void)setsockopt(fd, SOL_SOCKET, SO_RCVBUF, &recv_buf_bytes, sizeof(recv_buf_bytes));
    }
    (void)setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &enable, sizeof(enable));
}

static int dfone_data_fd(const dfone_manager *manager)
{
    if (manager->sockfd_data >= 0) {
        return manager->sockfd_data;
    }
    return manager->sockfd_cmd;
}

static void dfone_close_client_socket(dfone_manager *manager, int *fd)
{
    if (*fd >= 0) {
        if (manager->epoll_fd >= 0) {
            epoll_ctl(manager->epoll_fd, EPOLL_CTL_DEL, *fd, NULL);
        }
        close(*fd);
        *fd = -1;
    }
}

static void dfone_close_client_connections(dfone_manager *manager)
{
    const int data_fd = manager->sockfd_data;
    dfone_close_client_socket(manager, &manager->sockfd_cmd);
    if (data_fd >= 0) {
        dfone_close_client_socket(manager, &manager->sockfd_data);
    }
    manager->cmd_rx_len = 0;
    manager->data_rx_len = 0;
}

static int dfone_register_cmd_client_with_epoll(dfone_manager *manager)
{
    if (manager->epoll_fd < 0 || manager->cmd_epoll_handler == NULL) {
        return 0;
    }

    struct epoll_event ev;
    ev.events = EPOLLIN;
    ev.data.ptr = manager->cmd_epoll_handler;
    if (epoll_ctl(manager->epoll_fd, EPOLL_CTL_ADD, manager->sockfd_cmd, &ev) < 0) {
        perror("Failed to register cmd client socket with epoll");
        return -1;
    }

    return 0;
}

void serialize_hdr(uint32_t * buf, dfone_header_t *  hdr){
    buf[0] = (((uint32_t)hdr->sid) << 24) | (hdr->packet_len);
    buf[1] = (((uint32_t)hdr->magic_type) << 16) | (hdr->seq);
    buf[2] = hdr->timestamp & 0xFFFFFFFF;
    buf[3] = (hdr->timestamp >> 32) & 0xFFFFFFFF;
    for (size_t i = 0; i < DFONE_PACKET_HEADER_EXTENSION_WORDS; i++) {
        buf[4 + i] = hdr->extension_words[i];
    }
}

void deserialize_hdr(uint32_t * buf, dfone_header_t *  hdr){
    
    hdr->sid = (buf[0] >> 24);
    hdr->packet_len = buf[0] & 0xFFFFFF;
    hdr->magic_type = buf[1] >> 16;
    hdr->seq = buf[1] & 0xFFFF;
    hdr->timestamp = (((uint64_t)buf[3]) << 32) | buf[2];
    for (size_t i = 0; i < DFONE_PACKET_HEADER_EXTENSION_WORDS; i++) {
        hdr->extension_words[i] = buf[4 + i];
    }


}


int32_t dfone_manager_init(dfone_manager * manager, int16_t cmd_port, int16_t data_port){

    memset(&manager->serv_cmd_addr, 0, sizeof(manager->serv_cmd_addr));
    manager->serv_cmd_addr.sin_family = AF_INET;                  // Internet address family
    manager->serv_cmd_addr.sin_addr.s_addr = htonl(INADDR_ANY);   // Any incoming interface
    manager->serv_cmd_addr.sin_port = htons(cmd_port);           // Local port
    manager->udp_cmd_port = cmd_port;
    manager->epoll_fd = -1;
    manager->cmd_epoll_handler = NULL;
    manager->sockfd_cmd_listen = -1;
    manager->sockfd_data_listen = -1;
    manager->sockfd_cmd = -1;
    manager->sockfd_data = -1;
    manager->cmd_rx_len = 0;
    manager->data_rx_len = 0;

    // Create TCP listening socket for commands
    if ((manager->sockfd_cmd_listen = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK, 0)) < 0){
        printf("Unable to create the command socket\r\n");
        return -1;
    }

    int true_v = 1;
    if (setsockopt(manager->sockfd_cmd_listen, SOL_SOCKET, SO_REUSEADDR, &true_v, sizeof (int))!=0){
        printf("Unable to make the command socket reusable\r\n");
        close(manager->sockfd_cmd_listen);
        return -1;
    }

    if (bind(manager->sockfd_cmd_listen, (struct sockaddr *) &manager->serv_cmd_addr, sizeof(manager->serv_cmd_addr)) < 0){
        printf("Unable to bind the cmd socket\r\n");
        perror("Unable to bind the cmd socket");
        close(manager->sockfd_cmd_listen);
        return -1;
    }

    if (listen(manager->sockfd_cmd_listen, 1) < 0) {
        perror("Unable to listen on cmd socket");
        close(manager->sockfd_cmd_listen);
        return -1;
    }

    memset(&manager->serv_data_addr, 0, sizeof(manager->serv_data_addr));
    manager->serv_data_addr.sin_family = AF_INET;
    manager->serv_data_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    manager->serv_data_addr.sin_port = htons(data_port);
    manager->udp_data_port = data_port;

    if ((manager->sockfd_data_listen = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK, 0)) < 0) {
        printf("Unable to create the data socket\r\n");
        close(manager->sockfd_cmd_listen);
        manager->sockfd_cmd_listen = -1;
        return -1;
    }

    if (setsockopt(manager->sockfd_data_listen, SOL_SOCKET, SO_REUSEADDR, &true_v, sizeof(int)) != 0) {
        printf("Unable to make the data socket reusable\r\n");
        close(manager->sockfd_data_listen);
        close(manager->sockfd_cmd_listen);
        manager->sockfd_data_listen = -1;
        manager->sockfd_cmd_listen = -1;
        return -1;
    }

    if (bind(manager->sockfd_data_listen,
             (struct sockaddr *)&manager->serv_data_addr,
             sizeof(manager->serv_data_addr)) < 0) {
        printf("Unable to bind the data socket\r\n");
        perror("Unable to bind the data socket");
        close(manager->sockfd_data_listen);
        close(manager->sockfd_cmd_listen);
        manager->sockfd_data_listen = -1;
        manager->sockfd_cmd_listen = -1;
        return -1;
    }

    if (listen(manager->sockfd_data_listen, 1) < 0) {
        perror("Unable to listen on data socket");
        close(manager->sockfd_data_listen);
        close(manager->sockfd_cmd_listen);
        manager->sockfd_data_listen = -1;
        manager->sockfd_cmd_listen = -1;
        return -1;
    }

    fifo_init(&manager->seq_fifo);
    fifo_init(&manager->data_port_seq_fifo);
    manager->udp_packet_size = 1472; // max udp size 1500-20-8
    manager->tx_seqno = 0;
    return 0 ;
}


int32_t dfone_exit(dfone_manager * manager){
    int cmd_fd = manager->sockfd_cmd;
    int data_fd = manager->sockfd_data;
    if (cmd_fd >= 0) {
        close(cmd_fd);
    }
    if (data_fd >= 0 && data_fd != cmd_fd) {
        close(data_fd);
    }
    if (manager->sockfd_cmd_listen >= 0) {
        close(manager->sockfd_cmd_listen);
    }
    if (manager->sockfd_data_listen >= 0) {
        close(manager->sockfd_data_listen);
    }
    return 0;
}


int8_t wait_for_recv_ready( dfone_manager * manager, double timeout)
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
    if (manager->sockfd_cmd < 0) {
        return 0;
    }
    FD_SET(manager->sockfd_cmd, &rset);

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
    return TEMP_FAILURE_RETRY(select(manager->sockfd_cmd + 1, &rset, NULL, NULL, ptv)) > 0;
#endif
}

int dfone_cmd_accept_pending(dfone_manager *manager)
{
    int accepted_fd = -1;
    while (1) {
        struct sockaddr_in client_addr;
        int fd = dfone_accept_nonblocking(manager->sockfd_cmd_listen, &client_addr);
        if (fd < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                break;
            }
            perror("accept cmd socket");
            break;
        }

        if (manager->sockfd_cmd >= 0 || manager->sockfd_data >= 0) {
            printf("DFONE: replacing stale client connection\r\n");
            dfone_close_client_connections(manager);
        }

        manager->sockfd_cmd = fd;
        manager->client_cmd_addr = client_addr;
        manager->cmd_rx_len = 0;
        accepted_fd = fd;
        dfone_tune_tcp_socket(fd, 1 << 20, 1 << 20);

        if (dfone_register_cmd_client_with_epoll(manager) < 0) {
            dfone_close_client_connections(manager);
            accepted_fd = -1;
        }
    }
    return accepted_fd;
}

int dfone_data_accept_pending(dfone_manager *manager)
{
    int accepted_fd = -1;
    while (1) {
        struct sockaddr_in client_addr;
        int fd = dfone_accept_nonblocking(manager->sockfd_data_listen, &client_addr);
        if (fd < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                break;
            }
            perror("accept data socket");
            break;
        }

        if (manager->sockfd_data >= 0) {
            printf("DFONE: replacing stale data connection\r\n");
            dfone_close_client_socket(manager, &manager->sockfd_data);
            manager->data_rx_len = 0;
        }

        manager->sockfd_data = fd;
        manager->client_data_addr = client_addr;
        manager->data_rx_len = 0;
        accepted_fd = fd;
        dfone_tune_tcp_socket(fd, 8 << 20, 1 << 20);
    }

    return accepted_fd;
}

int32_t dfone_cmd_wait_for_command(dfone_manager * manager, commad_config_t * command){
    dfone_cmd_accept_pending(manager);
    dfone_data_accept_pending(manager);
    if (manager->sockfd_cmd < 0) {
        return -1;
    }

    int recv_state = dfone_tcp_recv_exact(manager->sockfd_cmd, manager->cmd_rx_buf,
                                          &manager->cmd_rx_len, DFONE_CONTROL_FRAME_BYTES);
    if (recv_state == 1) {
        return -1;
    }
    if (recv_state <= 0) {
        dfone_close_client_connections(manager);
        return -1;
    }

    uint32_t * buf_ptr = (uint32_t*)manager->cmd_rx_buf;
    dfone_header_t packet_info;
    deserialize_hdr((uint32_t*)buf_ptr, &packet_info);
    (void)packet_info.timestamp;
    uint32_t cmd_flags = buf_ptr[4];
    command->cmd = cmd_flags & 0xFFFFu;
    command->flags = (cmd_flags >> 16) & 0xFFFFu;
    command->addr = buf_ptr[5];
    command->data = buf_ptr[6];
    command->data64 = (((uint64_t)buf_ptr[7]) << 32) | buf_ptr[6];

    if (packet_info.packet_len != DFONE_CONTROL_FRAME_BYTES ||
        packet_info.magic_type != PACKET_TYPE_CTRL ||
        command->cmd != DFONE_CMD_WRITE_REG ||
        (command->flags & DFONE_CMD_FLAG_WRITE) == 0u) {
        manager->cmd_rx_len = 0;
        return -1;
    }

    manager->command_seq = packet_info.seq;
    fifo_enqueue(&manager->seq_fifo, manager->command_seq );
    manager->cmd_rx_len = 0;

    return 0;
}

void dfone_cmd_send_response(dfone_manager * manager, uint64_t response){
    uint32_t send_buf[DFONE_PACKET_HEADER_WORDS] = {};
    dfone_header_t packet_info = {0};
    fifo_dequeue(&manager->seq_fifo, &manager->response_seq);

    packet_info.magic_type = PACKET_TYPE_RESP;
    packet_info.seq = manager->response_seq;
    packet_info.sid = 0x70;
    packet_info.packet_len = DFONE_CONTROL_FRAME_BYTES;
    packet_info.timestamp = 0;

    serialize_hdr((uint32_t *)send_buf, &packet_info);

    
    send_buf[4] = response & 0xFFFFFFFF;
    send_buf[5] = (response >> 32);
    if (manager->sockfd_cmd < 0) {
        return;
    }

    if (dfone_tcp_send_all(manager->sockfd_cmd, (uint8_t *)send_buf, packet_info.packet_len) < 0) {
        perror("send cmd failed");
        dfone_close_client_connections(manager);
    }
}

int32_t dfone_data_wait_for_command(dfone_manager * manager,  commad_config_t * command){
    (void)manager;
    (void)command;
    return -1;
    
}


void dfone_data_send_response(dfone_manager * manager, uint64_t response){
    uint32_t send_buf[DFONE_PACKET_HEADER_WORDS] = {};
    dfone_header_t packet_info = {0};
    fifo_dequeue(&manager->data_port_seq_fifo, &manager->data_port_response_seq);

    packet_info.magic_type = PACKET_TYPE_RESP;
    packet_info.seq = manager->response_seq;
    packet_info.sid = 0x70;
    packet_info.packet_len = DFONE_CONTROL_FRAME_BYTES;
    packet_info.timestamp = 0;

    serialize_hdr((uint32_t *)send_buf, &packet_info);

    
    send_buf[4] = response & 0xFFFFFFFF;
    send_buf[5] = (response >> 32);
    if (manager->sockfd_cmd < 0) {
        return;
    }

    if (dfone_tcp_send_all(manager->sockfd_cmd, (uint8_t *)send_buf, packet_info.packet_len) < 0) {
        perror("send data failed");
        close(manager->sockfd_cmd);
        manager->sockfd_cmd = -1;
        manager->sockfd_data = -1;
    }

}

int dfone_data_send_buffer(dfone_manager *manager, const void *buf, size_t len)
{
    const int fd = dfone_data_fd(manager);
    if (fd < 0) {
        return -1;
    }

    if (dfone_tcp_send_all(fd, (const uint8_t *)buf, len) < 0) {
        perror("send data buffer failed");
        dfone_close_client_connections(manager);
        return -1;
    }
    return 0;
}

int dfone_data_send_packet(dfone_manager *manager,
                           const void *header,
                           size_t header_len,
                           const void *payload,
                           size_t payload_len)
{
    const int fd = dfone_data_fd(manager);
    if (fd < 0) {
        return -1;
    }

    if (header_len > 0 &&
        dfone_tcp_send_all(fd, (const uint8_t *)header, header_len) < 0) {
        perror("send data packet header failed");
        dfone_close_client_connections(manager);
        return -1;
    }

    if (payload_len > 0 &&
        dfone_tcp_send_all(fd, (const uint8_t *)payload, payload_len) < 0) {
        perror("send data packet payload failed");
        dfone_close_client_connections(manager);
        return -1;
    }

    return 0;
}
