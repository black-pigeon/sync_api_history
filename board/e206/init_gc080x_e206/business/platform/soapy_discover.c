#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <signal.h>
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <sys/epoll.h>
#include <errno.h>

// #include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
// #include <fcntl.h>
// #include <errno.h>

// #include <sys/socket.h>
// #include <arpa/inet.h> 		//inet_addr
// #include <unistd.h>    		//write
// #include <time.h>
// #include <sys/ioctl.h>		/* ioctl */
// #include <sys/sendfile.h>
// #include <sys/mman.h>

#define LISTEN_PORT 49210
#define DISCOVER_CMD "SDR_DISCOVER"
#define RESPONSE_MSG "SDR_ACK"

extern volatile sig_atomic_t exit_flag;

#pragma pack(push, 1)
typedef struct {
    char name[32];
    char sn[32];
    char ip[16];  // IPv4地址
    uint16_t port;
} unit_t;
#pragma pack(pop)

// 获取本机IPv4地址
void get_local_ip(char *buffer) {
    struct ifaddrs *ifaddr, *ifa;
    
    if (getifaddrs(&ifaddr) == -1) {
        strcpy(buffer, "0.0.0.0");
        return;
    }

    for (ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next) {
        if (ifa->ifa_addr == NULL || 
            ifa->ifa_addr->sa_family != AF_INET)
            continue;

        struct sockaddr_in *sa = (struct sockaddr_in *)ifa->ifa_addr;
        const char *ip = inet_ntoa(sa->sin_addr);
        
        // 排除回环地址
        if (strcmp(ip, "127.0.0.1") != 0) {
            strncpy(buffer, ip, 15);
            break;
        }
    }
    
    freeifaddrs(ifaddr);
}

typedef int (*epoll_event_handler)(void *arg);

int handle_client_message(void *arg) {
    int sockfd = *(int *)arg;
    struct sockaddr_in client_addr;
    socklen_t addr_len = sizeof(client_addr);
    char buffer[1024];
    ssize_t recv_len;

    // 接收数据
    recv_len = recvfrom(sockfd, buffer, sizeof(buffer)-1, 0,
                        (struct sockaddr*)&client_addr, &addr_len);
    
    if (recv_len < 0) {
        perror("[DEVICE] Receive error");
    }

    buffer[recv_len] = '\0'; // 确保字符串终止

    // 验证发现命令
    if (strcmp(buffer, DISCOVER_CMD) == 0) {
        char client_ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, INET_ADDRSTRLEN);
        // printf("Received discovery request from %s\n", client_ip);

        unit_t dev_info;
        char local_ip[16];
        
        // 填充设备信息
        strncpy(dev_info.name, "ANTSDR-E206", sizeof(dev_info.name));
        strncpy(dev_info.sn, "SN-20240701-001", sizeof(dev_info.sn));
        get_local_ip(local_ip);
        strncpy(dev_info.ip, local_ip, sizeof(dev_info.ip));
        dev_info.port = htons(LISTEN_PORT);  // 转为网络字节序

        sendto(sockfd, &dev_info, sizeof(dev_info), 0,
                (struct sockaddr*)&client_addr, addr_len);
        
        // printf("Sent device info to %s\n", inet_ntoa(client_addr.sin_addr));
        // printf("Sent response to %s\n", client_ip);
    }


    return 0;
}



void* soapy_discover(void * args) {
    int * keep_running =  (int *)args;
    int sockfd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_len = sizeof(client_addr);
    char buffer[1024];
    ssize_t recv_len;

    // 创建UDP套接字
    if ((sockfd = socket(AF_INET, SOCK_DGRAM | SOCK_NONBLOCK, 0)) < 0) {
        perror("[DEVICE] Socket creation failed");
        exit(EXIT_FAILURE);
    }

    // 设置地址重用选项
    int opt = 1;
    if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) {
        perror("[DEVICE] Setsockopt failed");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    // 绑定地址和端口
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(LISTEN_PORT);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("[DEVICE] Bind failed");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    // printf("SDR Device listening on port %d...\n", LISTEN_PORT);
    // 配置 epoll
    int epoll_fd = epoll_create1(0);
    if (epoll_fd < 0) {
        perror("epoll_create1 failed");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    struct epoll_event event, events[10];
    event.events = EPOLLIN;
    event.data.ptr = handle_client_message;
    if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, sockfd, &event) < 0) {
        perror("epoll_ctl failed");
        close(epoll_fd);
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    while(*keep_running) {
        int nfds = epoll_wait(epoll_fd, events, 10, 30000);
        if (nfds < 0) {
            if (errno == EINTR) continue;
            perror("epoll_wait failed");
            break;
        }

        for (int i = 0; i < nfds; i++) {
            epoll_event_handler handler = (epoll_event_handler)events[i].data.ptr;
            if (handler(&sockfd) < 0) {
                perror("[DEVICE] Receive error");
            }
        }

        
    }
    printf("soapy discover done\r\n");

    close(sockfd);
    return NULL;
}
