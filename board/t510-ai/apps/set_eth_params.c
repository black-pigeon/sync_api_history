/*
 * set_eth_params.c
 *
 * 用于设置以太网硬件卸载的IP地址和UDP端口的应用程序。
 * 通过UIO设备映射寄存器并写入值。
 *
 * 用法: set_eth_params [选项]
 *   -d <uio设备>   UIO设备路径 (默认: /dev/uio0)
 *   -i <IP地址>    IP地址 (点分十进制格式, 例如: 192.168.1.100)
 *   -p <UDP端口>   UDP端口 (十进制, 0-65535)
 *   -h             显示帮助信息
 *
 * 示例: set_eth_params -i 192.168.1.100 -p 1234
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <arpa/inet.h>
#include <getopt.h>

/* 寄存器偏移量 (来自 eth_regs.vh) */
#define REG_IP_OFFSET  0x1000
#define REG_UDP_OFFSET 0x1004

/* UIO映射大小 - 来自设备树: 0x2000 (8192字节) */
#define UIO_MAP_SIZE   0x2000

void print_usage(const char *prog_name) {
    printf("用法: %s [选项]\n", prog_name);
    printf("   -d <uio设备>   UIO设备路径 (默认: /dev/uio0)\n");
    printf("   -i <IP地址>    IP地址 (点分十进制格式, 例如: 192.168.1.100)\n");
    printf("   -p <UDP端口>   UDP端口 (十进制, 0-65535)\n");
    printf("   -h             显示帮助信息\n");
    printf("\n");
    printf("示例: %s -i 192.168.1.100 -p 1234\n", prog_name);
}

int main(int argc, char *argv[]) {
    char *uio_device = "/dev/uio0";
    char *ip_str = NULL;
    unsigned short udp_port = 0;
    int opt;

    /* 解析命令行参数 */
    while ((opt = getopt(argc, argv, "d:i:p:h")) != -1) {
        switch (opt) {
            case 'd':
                uio_device = optarg;
                break;
            case 'i':
                ip_str = optarg;
                break;
            case 'p':
                udp_port = (unsigned short)atoi(optarg);
                break;
            case 'h':
                print_usage(argv[0]);
                return 0;
            default:
                print_usage(argv[0]);
                return 1;
        }
    }

    /* 验证必需参数 */
    if (ip_str == NULL) {
        fprintf(stderr, "错误: 必须指定IP地址 (-i)\n");
        print_usage(argv[0]);
        return 1;
    }

    if (udp_port == 0) {
        fprintf(stderr, "警告: UDP端口为0，这可能不是有效的端口号\n");
    }

    /* 将点分十进制IP地址转换为32位整数 */
    struct in_addr ip_addr;
    if (inet_pton(AF_INET, ip_str, &ip_addr) != 1) {
        fprintf(stderr, "错误: 无效的IP地址格式: %s\n", ip_str);
        return 1;
    }
    uint32_t ip_value = ntohl(ip_addr.s_addr);

    printf("配置以太网参数:\n");
    printf("  UIO设备: %s\n", uio_device);
    printf("  IP地址: %s (0x%08X)\n", ip_str, ip_value);
    printf("  UDP端口: %d (0x%04X)\n", udp_port, udp_port);

    /* 打开UIO设备 */
    int fd = open(uio_device, O_RDWR);
    if (fd < 0) {
        perror("打开UIO设备失败");
        return 1;
    }

    /* 映射UIO内存 */
    void *map_addr = mmap(NULL, UIO_MAP_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (map_addr == MAP_FAILED) {
        perror("内存映射失败");
        close(fd);
        return 1;
    }

    printf("  UIO映射地址: %p\n", map_addr);

    /* 计算寄存器地址 */
    volatile uint32_t *reg_ip = (uint32_t *)((uint8_t *)map_addr + REG_IP_OFFSET);
    volatile uint32_t *reg_udp = (uint32_t *)((uint8_t *)map_addr + REG_UDP_OFFSET);

    printf("  IP寄存器地址: %p (偏移 0x%04X)\n", reg_ip, REG_IP_OFFSET);
    printf("  UDP寄存器地址: %p (偏移 0x%04X)\n", reg_udp, REG_UDP_OFFSET);

    /* 写入寄存器 */
    printf("  写入IP寄存器: 0x%08X\n", ip_value);
    *reg_ip = ip_value;

    /* UDP端口是16位值，但寄存器可能是32位宽度 */
    printf("  写入UDP寄存器: 0x%04X\n", udp_port);
    *reg_udp = (uint32_t)udp_port;

    /* 可选：读取回寄存器以验证 */
    uint32_t read_ip = *reg_ip;
    uint32_t read_udp = *reg_udp;
    printf("  读取IP寄存器: 0x%08X\n", read_ip);
    printf("  读取UDP寄存器: 0x%08X\n", read_udp);

    /* 清理 */
    munmap(map_addr, UIO_MAP_SIZE);
    close(fd);

    printf("配置完成\n");
    return 0;
}