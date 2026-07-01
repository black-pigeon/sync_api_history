#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <pthread.h>

#include <sys/socket.h>
#include <linux/netlink.h>
#include <linux/rtnetlink.h>
#include <net/if.h>
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <netpacket/packet.h>
#include <axi_sdr_ctrl.h>

#define NL_BUFSIZE 4096

static volatile uint32_t last_primary_ip = 0; // 当前主 IP
static volatile uint32_t last_user_ip = 0;    // 用户最后设置的 IP
static volatile uint32_t current_ip = 192 << 24 | 168 << 16 | 1 << 8 | 10;
axi_sdr_ctrl *sdr_ctrl_dev_;

int get_eth0_mac(unsigned char mac[6]);

/* 将 uint32_t 转成字符串 */
static void ip2str(uint32_t ip, char *buf, size_t len) {
    struct in_addr a = { .s_addr = htonl(ip) };
    inet_ntop(AF_INET, &a, buf, len);
}

/* 获取 eth0 当前稳定主 IPv4 */
static int get_stable_eth0_ip(uint32_t *out_ip)
{
    struct ifaddrs *ifaddr, *ifa;
    if (getifaddrs(&ifaddr) < 0)
        return -1;

    int found = 0;
    for (ifa = ifaddr; ifa; ifa = ifa->ifa_next) {
        if (!ifa->ifa_addr) continue;
        if (ifa->ifa_addr->sa_family != AF_INET) continue;
        if (strcmp(ifa->ifa_name, "eth0") != 0) continue;

        struct sockaddr_in *sin = (struct sockaddr_in *)ifa->ifa_addr;
        uint32_t ip = ntohl(sin->sin_addr.s_addr);

        if ((ip & 0xFFFF0000) == 0xA9FE0000) continue; // link-local
        if ((ip & 0xFF000000) == 0x7F000000) continue; // loopback

        *out_ip = ip;
        found = 1;
        break;
    }

    freeifaddrs(ifaddr);
    return found ? 0 : -1;
}

/* 判断 IP 是否为 secondary */
static int is_secondary_ip(struct nlmsghdr *nh)
{
    struct ifaddrmsg *ifa = NLMSG_DATA(nh);
    return (ifa->ifa_flags & IFA_F_SECONDARY) ? 1 : 0;
}

/* 强制设置 IP 为主 IP */
static void force_set_primary_ip(const char *ip_str)
{
    char cmd[128];
    // flush 并设置为主 IP
    snprintf(cmd, sizeof(cmd),
             "ip addr flush dev eth0 && ip addr add %s/24 dev eth0", ip_str);
    system(cmd);
    printf("[FORCE] Set IP %s as primary\n", ip_str);
}

/* 处理地址事件 */
static void handle_addr_event(struct nlmsghdr *nh)
{
    struct ifaddrmsg *ifa = NLMSG_DATA(nh);
    if (ifa->ifa_family != AF_INET) return;

    char ifname[IFNAMSIZ];
    if_indextoname(ifa->ifa_index, ifname);
    if (strcmp(ifname, "eth0") != 0) return;

    struct rtattr *rta = IFA_RTA(ifa);
    int len = IFA_PAYLOAD(nh);

    uint32_t ip = 0;
    for (; RTA_OK(rta, len); rta = RTA_NEXT(rta, len)) {
        if (rta->rta_type == IFA_LOCAL || rta->rta_type == IFA_ADDRESS) {
            memcpy(&ip, RTA_DATA(rta), sizeof(uint32_t));
            break;
        }
    }

    if (!ip) return;
    ip = ntohl(ip);

    if ((ip & 0xFFFF0000) == 0xA9FE0000) return; // link-local
    if ((ip & 0xFF000000) == 0x7F000000) return; // loopback

    char ip_str[INET_ADDRSTRLEN];
    ip2str(ip, ip_str, sizeof(ip_str));

    // 记录用户最后设置的 IP
    last_user_ip = ip;

    if (!is_secondary_ip(nh)) {
        last_primary_ip = ip;
        if(current_ip != ip){
            force_set_primary_ip(ip_str);
            current_ip = ip;
            unsigned char mac[6];
            get_eth0_mac(mac);
            uint64_t mac_u64 = 0;
            for(int i=0;i < 6;i++){
                mac_u64 <<= 8;
                mac_u64 |= mac[i];
            }
            axi_sdr_ctrl_set_mac_address(sdr_ctrl_dev_, mac_u64);
	        axi_sdr_ctrl_set_ip_address(sdr_ctrl_dev_, current_ip);
            printf("[NETLINK] NEW PRIMARY IPv4: %s\n", ip_str);
        }
    } else {
        // 强制升级为主 IP
        force_set_primary_ip(ip_str);
        last_primary_ip = ip;
    }
}

int get_eth0_mac(unsigned char mac[6])
{
    struct ifaddrs *ifaddr, *ifa;
    if (getifaddrs(&ifaddr) == -1) return -1;

    for (ifa = ifaddr; ifa; ifa = ifa->ifa_next) {
        if (!ifa->ifa_addr) continue;
        if (strcmp(ifa->ifa_name, "eth0") != 0) continue;
        if (ifa->ifa_addr->sa_family == AF_PACKET) {
            struct sockaddr_ll *s = (struct sockaddr_ll*)ifa->ifa_addr;
            if (s->sll_halen == 6) {
                memcpy(mac, s->sll_addr, 6);
                freeifaddrs(ifaddr);
                return 0;
            }
        }
    }
    freeifaddrs(ifaddr);
    return -1;
}

/* 处理 link / MAC 事件 */
static void handle_link_event(struct nlmsghdr *nh)
{
    struct ifinfomsg *ifi = NLMSG_DATA(nh);
    struct rtattr *rta = IFLA_RTA(ifi);
    int len = IFLA_PAYLOAD(nh);

    char ifname[IFNAMSIZ];
    if_indextoname(ifi->ifi_index, ifname);

    unsigned char mac[6];
    int mac_ok = 0;
    for (; RTA_OK(rta, len); rta = RTA_NEXT(rta, len)) {
        if (rta->rta_type == IFLA_ADDRESS && RTA_PAYLOAD(rta) == 6) {
            memcpy(mac, RTA_DATA(rta), 6);
            mac_ok = 1;
        }
    }

    printf("[NETLINK] LINK %s state=%s",
           ifname,
           (ifi->ifi_flags & IFF_RUNNING) ? "UP" : "DOWN");

    if (mac_ok) {
        printf(" MAC=%02X:%02X:%02X:%02X:%02X:%02X",
               mac[0], mac[1], mac[2],
               mac[3], mac[4], mac[5]);
    }
    printf("\n");
}

/* netlink 线程 */
void *ip_listen(void *args)
{
    sdr_ctrl_dev_ = (struct axi_sdr_ctrl *)(args);
    int sock = socket(AF_NETLINK, SOCK_RAW, NETLINK_ROUTE);
    if (sock < 0) { perror("netlink socket"); return NULL; }

    struct sockaddr_nl addr;
    memset(&addr, 0, sizeof(addr));
    addr.nl_family = AF_NETLINK;
    addr.nl_pid = getpid();
    addr.nl_groups = RTMGRP_IPV4_IFADDR | RTMGRP_LINK;

    if (bind(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("netlink bind");
        close(sock);
        return NULL;
    }

    printf("[NETLINK] listening...\n");

    char buf[NL_BUFSIZE];
    while (1) {
        int len = recv(sock, buf, sizeof(buf), 0);
        if (len < 0) { if (errno == EINTR) continue; perror("netlink recv"); break; }

        struct nlmsghdr *nh;
        for (nh = (struct nlmsghdr *)buf; NLMSG_OK(nh, len); nh = NLMSG_NEXT(nh, len)) {
            if (nh->nlmsg_type == NLMSG_DONE) break;
            if (nh->nlmsg_type == NLMSG_ERROR) continue;

            switch (nh->nlmsg_type) {
            case RTM_NEWADDR:
            case RTM_DELADDR:
                handle_addr_event(nh);
                break;
            case RTM_NEWLINK:
                handle_link_event(nh);
                break;
            default: break;
            }
        }
    }

    close(sock);
    return NULL;
}
