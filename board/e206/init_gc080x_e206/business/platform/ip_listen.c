#include <arpa/inet.h>
#include <errno.h>
#include <ifaddrs.h>
#include <linux/netlink.h>
#include <linux/rtnetlink.h>
#include <net/if.h>
#include <netpacket/packet.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include <axi_sdr_ctrl.h>

#define NL_BUFSIZE 4096
#define UOE_NETDEV "eth0"

typedef struct net_identity
{
    uint32_t ip;
    uint64_t mac;
    bool has_ip;
    bool has_mac;
} net_identity_t;

static uint32_t last_pl_ip;
static uint64_t last_pl_mac;
static bool last_pl_ip_valid;
static bool last_pl_mac_valid;

static void ip2str(uint32_t ip, char *buf, size_t len)
{
    struct in_addr a = { .s_addr = htonl(ip) };
    inet_ntop(AF_INET, &a, buf, len);
}

static void mac2str(uint64_t mac, char *buf, size_t len)
{
    snprintf(buf, len, "%02llX:%02llX:%02llX:%02llX:%02llX:%02llX",
             (unsigned long long)((mac >> 40) & 0xFFu),
             (unsigned long long)((mac >> 32) & 0xFFu),
             (unsigned long long)((mac >> 24) & 0xFFu),
             (unsigned long long)((mac >> 16) & 0xFFu),
             (unsigned long long)((mac >> 8) & 0xFFu),
             (unsigned long long)(mac & 0xFFu));
}

static bool usable_ipv4(uint32_t ip)
{
    if (ip == 0u)
    {
        return false;
    }
    if ((ip & 0xFFFF0000u) == 0xA9FE0000u)
    {
        return false;
    }
    if ((ip & 0xFF000000u) == 0x7F000000u)
    {
        return false;
    }
    return true;
}

static uint64_t mac_bytes_to_u64(const unsigned char mac[6])
{
    uint64_t value = 0;
    size_t i;

    for (i = 0; i < 6u; i++)
    {
        value <<= 8;
        value |= mac[i];
    }

    return value;
}

static int read_net_identity(net_identity_t *identity)
{
    struct ifaddrs *ifaddr;
    struct ifaddrs *ifa;

    memset(identity, 0, sizeof(*identity));

    if (getifaddrs(&ifaddr) < 0)
    {
        return -1;
    }

    for (ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next)
    {
        if (ifa->ifa_addr == NULL || strcmp(ifa->ifa_name, UOE_NETDEV) != 0)
        {
            continue;
        }

        if (ifa->ifa_addr->sa_family == AF_INET && !identity->has_ip)
        {
            const struct sockaddr_in *sin =
                (const struct sockaddr_in *)ifa->ifa_addr;
            uint32_t ip = ntohl(sin->sin_addr.s_addr);

            if (usable_ipv4(ip))
            {
                identity->ip = ip;
                identity->has_ip = true;
            }
        }
        else if (ifa->ifa_addr->sa_family == AF_PACKET && !identity->has_mac)
        {
            const struct sockaddr_ll *s =
                (const struct sockaddr_ll *)ifa->ifa_addr;

            if (s->sll_halen == 6)
            {
                identity->mac = mac_bytes_to_u64(s->sll_addr);
                identity->has_mac = true;
            }
        }
    }

    freeifaddrs(ifaddr);
    return 0;
}

static void sync_net_identity_to_pl(axi_sdr_ctrl *sdr_ctrl)
{
    net_identity_t identity;
    bool ip_changed;
    bool mac_changed;
    char ip_str[INET_ADDRSTRLEN];
    char mac_str[18];

    if (sdr_ctrl == NULL)
    {
        return;
    }

    if (read_net_identity(&identity) < 0)
    {
        perror("getifaddrs");
        return;
    }

    ip_changed = identity.has_ip &&
                 (!last_pl_ip_valid || identity.ip != last_pl_ip);
    mac_changed = identity.has_mac &&
                  (!last_pl_mac_valid || identity.mac != last_pl_mac);

    if (!ip_changed && !mac_changed)
    {
        return;
    }

    if (mac_changed)
    {
        axi_sdr_ctrl_set_mac_address(sdr_ctrl, identity.mac);
        last_pl_mac = identity.mac;
        last_pl_mac_valid = true;
    }

    if (ip_changed)
    {
        axi_sdr_ctrl_set_ip_address(sdr_ctrl, identity.ip);
        last_pl_ip = identity.ip;
        last_pl_ip_valid = true;
    }

    if (identity.has_ip)
    {
        ip2str(identity.ip, ip_str, sizeof(ip_str));
    }
    else
    {
        snprintf(ip_str, sizeof(ip_str), "unavailable");
    }

    if (identity.has_mac)
    {
        mac2str(identity.mac, mac_str, sizeof(mac_str));
    }
    else
    {
        snprintf(mac_str, sizeof(mac_str), "unavailable");
    }

    printf("[NETLINK] synced %s to PL: IP=%s MAC=%s\n",
           UOE_NETDEV, ip_str, mac_str);
}

static bool is_uoe_addr_event(const struct nlmsghdr *nh)
{
    const struct ifaddrmsg *ifa = NLMSG_DATA(nh);
    char ifname[IFNAMSIZ];

    if (ifa->ifa_family != AF_INET)
    {
        return false;
    }

    if (if_indextoname(ifa->ifa_index, ifname) == NULL)
    {
        return false;
    }

    return strcmp(ifname, UOE_NETDEV) == 0;
}

static bool is_uoe_link_event(const struct nlmsghdr *nh)
{
    const struct ifinfomsg *ifi = NLMSG_DATA(nh);
    char ifname[IFNAMSIZ];

    if (if_indextoname(ifi->ifi_index, ifname) == NULL)
    {
        return false;
    }

    return strcmp(ifname, UOE_NETDEV) == 0;
}

void *ip_listen(void *args)
{
    axi_sdr_ctrl *sdr_ctrl = (axi_sdr_ctrl *)args;
    int sock;
    struct sockaddr_nl addr;
    char buf[NL_BUFSIZE];

    sync_net_identity_to_pl(sdr_ctrl);

    sock = socket(AF_NETLINK, SOCK_RAW, NETLINK_ROUTE);
    if (sock < 0)
    {
        perror("netlink socket");
        return NULL;
    }

    memset(&addr, 0, sizeof(addr));
    addr.nl_family = AF_NETLINK;
    addr.nl_groups = RTMGRP_IPV4_IFADDR | RTMGRP_LINK;

    if (bind(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0)
    {
        perror("netlink bind");
        close(sock);
        return NULL;
    }

    printf("[NETLINK] listening on %s for UOE IP/MAC changes\n", UOE_NETDEV);

    while (1)
    {
        int len = recv(sock, buf, sizeof(buf), 0);
        struct nlmsghdr *nh;

        if (len < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }
            perror("netlink recv");
            break;
        }

        for (nh = (struct nlmsghdr *)buf; NLMSG_OK(nh, len);
             nh = NLMSG_NEXT(nh, len))
        {
            if (nh->nlmsg_type == NLMSG_DONE)
            {
                break;
            }
            if (nh->nlmsg_type == NLMSG_ERROR)
            {
                continue;
            }

            if ((nh->nlmsg_type == RTM_NEWADDR ||
                 nh->nlmsg_type == RTM_DELADDR) &&
                is_uoe_addr_event(nh))
            {
                sync_net_identity_to_pl(sdr_ctrl);
            }
            else if (nh->nlmsg_type == RTM_NEWLINK && is_uoe_link_event(nh))
            {
                sync_net_identity_to_pl(sdr_ctrl);
            }
        }
    }

    close(sock);
    return NULL;
}
