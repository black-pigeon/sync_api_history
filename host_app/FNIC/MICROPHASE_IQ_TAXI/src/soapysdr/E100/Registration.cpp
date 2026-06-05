#include <SoapySDR/Registry.hpp>
#include "e100Device.hpp"
// #include <boost/filesystem.hpp>
// #include <boost/format.hpp>
// #include <boost/functional/hash.hpp>
// #include <boost/lexical_cast.hpp>
#include <string>
#include <fcntl.h>          // fcntl(), O_NONBLOCK

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
    typedef int socklen_t;
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    #include <fcntl.h>
    #include <ifaddrs.h>
    #include <net/if.h>
#endif

#include <errno.h>
// 查找函数（返回可发现的设备列表）
#define LISTEN_PORT 49100
#define MICROPHASE_CHECK "MicroPhase"

#define    MICROPHASE_NAME_BR0 "e100"
#define    MICROPHASE_NAME_DUDE "E100"

#pragma pack(push,1)
typedef struct{
    char check[16];
    char name[16];
    uint8_t serial_number[32];
    uint8_t board_version[8];
} unit_t;
#pragma pack(pop)

struct if_addrs_t {
    std::string inet;   // 本机 IP
    std::string bcast;  // 广播地址
};

std::vector<if_addrs_t> get_if_addrs()
{
    std::vector<if_addrs_t> result;

    struct ifaddrs* ifaddr = nullptr;
    if (getifaddrs(&ifaddr) == -1) {
        perror("getifaddrs");
        return result;
    }

    for (struct ifaddrs* ifa = ifaddr; ifa != nullptr; ifa = ifa->ifa_next) {

        if (!ifa->ifa_addr)
            continue;

        // 只要 IPv4
        if (ifa->ifa_addr->sa_family != AF_INET)
            continue;

        // 接口必须 UP
        if (!(ifa->ifa_flags & IFF_UP))
            continue;

        sockaddr_in* addr = (sockaddr_in*)ifa->ifa_addr;
        sockaddr_in* netmask = (sockaddr_in*)ifa->ifa_netmask;

        char ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &addr->sin_addr, ip, sizeof(ip));

        // 跳过 loopback
        if (strcmp(ip, "127.0.0.1") == 0)
            continue;

        // 计算广播地址
        uint32_t ip_u   = ntohl(addr->sin_addr.s_addr);
        uint32_t mask_u = ntohl(netmask->sin_addr.s_addr);
        uint32_t bcast_u = ip_u | ~mask_u;

        in_addr bcast_addr{};
        bcast_addr.s_addr = htonl(bcast_u);

        char bcast[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &bcast_addr, bcast, sizeof(bcast));

        result.push_back({
            ip,
            bcast
        });
    }

    freeifaddrs(ifaddr);
    return result;
}

std::string discover_device(int timeout_ms, unit_t &out_dev)
{
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0)
        return "";

    // 非阻塞
    fcntl(sock, F_SETFL, O_NONBLOCK);

    int enable = 1;
    setsockopt(sock, SOL_SOCKET, SO_BROADCAST, &enable, sizeof(enable));

    sockaddr_in local{};
    local.sin_family = AF_INET;
    local.sin_port   = htons(LISTEN_PORT); 
    local.sin_addr.s_addr = htonl(INADDR_ANY); 
    bind(sock, (struct sockaddr*)&local, sizeof(local));

    sockaddr_in dest{};
    dest.sin_family = AF_INET;
    dest.sin_port   = htons(LISTEN_PORT);
    
    unit_t send_data;
    strncpy(send_data.check,MICROPHASE_CHECK,sizeof(send_data.check));
    strncpy(send_data.name,MICROPHASE_NAME_BR0,sizeof(send_data.name));
    uint8_t send_buf[sizeof(unit_t)] = {0};
    memcpy(send_buf,(uint8_t *)&send_data,sizeof(unit_t));
    std::set<std::string> local_ips;
    for(const if_addrs_t& if_addrs : get_if_addrs()){
        local_ips.insert(if_addrs.inet);
        inet_pton(AF_INET, if_addrs.bcast.c_str(), &dest.sin_addr);
        sendto(sock, send_buf, sizeof(send_buf), 0,
        (sockaddr *)&dest, sizeof(dest));
    }

    // 等待响应
    fd_set rfds;
    auto start = std::chrono::steady_clock::now();

    while(true){
        FD_ZERO(&rfds);
        FD_SET(sock, &rfds);

        timeval tv{};
        tv.tv_sec  = timeout_ms / 1000;
        tv.tv_usec = (timeout_ms % 1000) * 1000;

        int ret = select(sock + 1, &rfds, nullptr, nullptr, &tv);
        if (ret <= 0) {
            close(sock);
            return "";  
        }

        auto now = std::chrono::steady_clock::now();
        if (std::chrono::duration_cast<std::chrono::milliseconds>(now - start).count()
            > (timeout_ms*10)) {
            break;
        }

        sockaddr_in from{};
        socklen_t len = sizeof(from);
        ssize_t n = recvfrom(sock, &out_dev, sizeof(out_dev), 0,
                            (sockaddr *)&from, &len);
        
        if(n <= 0)
            continue;

        char ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &from.sin_addr, ip, sizeof(ip));

        if (local_ips.count(ip))
            continue;

        std::cout << ip << std::endl;
        if (n == sizeof(unit_t) 
        and strcmp(out_dev.name,MICROPHASE_NAME_DUDE) == 0
        and strcmp(out_dev.check,MICROPHASE_CHECK) == 0){
            sockaddr_in peer{};
            peer.sin_family = AF_INET;
            peer.sin_port   = htons(LISTEN_PORT);
            inet_pton(AF_INET, ip, &peer.sin_addr);
            connect(sock, (sockaddr*)&peer, sizeof(peer));
            send(sock, send_buf, sizeof(send_buf), 0);

            ret = select(sock + 1, &rfds, nullptr, nullptr, &tv);
            if (ret <= 0) {
                close(sock);
                return "";  
            }
            n = recv(sock, &out_dev, sizeof(out_dev), 0);
            // perror("recv failed");
            // printf("errno=%d\n", errno);
            if (n == sizeof(unit_t) 
            and strcmp(out_dev.name,MICROPHASE_NAME_DUDE) == 0
            and strcmp(out_dev.check,MICROPHASE_CHECK) == 0){
                close(sock);
                return ip;
            }
            break;
        }
    }

    close(sock);
    
    return "";
}

static SoapySDR::KwargsList findMySDR(const SoapySDR::Kwargs &args)
{
    SoapySDR::KwargsList results;
    SoapySDR::Kwargs devInfo;
    unit_t dev;

    std::string device_ip = discover_device(100,dev);
    if(device_ip != ""){
        devInfo["type"] = "soapy";
        devInfo["driver"] = "E100_UDP";
        devInfo["addr"] = device_ip;
        devInfo["label"] = "Microphase E100";//gqrx name
        results.push_back(devInfo);
    }
    return results;
}

// 创建设备实例
static SoapySDR::Device *makeMySDR(const SoapySDR::Kwargs &args)
{
    return new E100Device(args);
}

// 注册插件
static SoapySDR::Registry registerMySDR(
    "E100_UDP",          // 驱动名
    &findMySDR,       // 查找函数
    &makeMySDR,       // 创建设备函数
    SOAPY_SDR_ABI_VERSION // ABI 版本
);