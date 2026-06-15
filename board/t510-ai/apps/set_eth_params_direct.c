/*
 * set_eth_params_direct.c
 *
 * Configure the FPGA UOE IP address and UDP port by directly mapping the
 * register block through /dev/mem.
 *
 * One-shot examples:
 *   set_eth_params_direct -i 192.168.10.3 -p 49200 -b
 *   set_eth_params_direct -a 0xA000A000 -i 10.0.0.5 -p 5000
 *
 * Watch mode example:
 *   set_eth_params_direct -w eth1 -p 49200 -b
 */

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <getopt.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define REG_IP_OFFSET  0x0000
#define REG_UDP_OFFSET 0x0004

#define DEFAULT_PHYS_ADDR 0xA000A000
#define MAP_SIZE 0x1000
#define IPV4_STR_LEN INET_ADDRSTRLEN
#define WATCH_INTERVAL_SEC 1
#define DEFAULT_AUTH_CMD "/usr/bin/t510-ai-auth --check"
#define UNAUTH_IP_PREFIX_A 203
#define UNAUTH_IP_PREFIX_B 0
#define UNAUTH_IP_PREFIX_C 113
#define UNAUTH_UDP_BASE 49152U

static volatile sig_atomic_t g_stop_requested;

static void handle_signal(int sig)
{
	(void)sig;
	g_stop_requested = 1;
}

static void print_usage(const char *prog_name)
{
	printf("用法: %s [选项]\n", prog_name);
	printf("   -a <物理地址>   寄存器区域物理地址 (十六进制, 默认: 0x%08lX)\n",
	       (unsigned long)DEFAULT_PHYS_ADDR);
	printf("   -i <IP地址>     IP地址 (点分十进制格式)\n");
	printf("   -w <接口名>     监控接口IPv4地址变化并自动同步寄存器\n");
	printf("   -p <UDP端口>    UDP端口 (十进制, 0-65535)\n");
	printf("   -b             使用小端字节序 (默认: 大端/网络字节序)\n");
	printf("   -h             显示帮助信息\n");
	printf("\n");
	printf("示例:\n");
	printf("   %s -i 192.168.10.3 -p 49200 -b\n", prog_name);
	printf("   %s -a 0xA000A000 -i 10.0.0.5 -p 5000\n", prog_name);
	printf("   %s -w eth1 -p 49200 -b\n", prog_name);
	printf("\n");
	printf("注意:\n");
	printf("  1. 需要root权限运行\n");
	printf("  2. 使用 -w 时不需要再传 -i\n");
}

static void *map_physical_memory(uintptr_t phys_addr, size_t map_size, int *fd_out)
{
	int fd;
	void *map_addr;
	void *reg_region;
	size_t page_size;
	size_t actual_map_size;
	off_t page_offset;
	off_t page_base;

	fd = open("/dev/mem", O_RDWR | O_SYNC);
	if (fd < 0) {
		perror("打开/dev/mem失败");
		return MAP_FAILED;
	}

	page_size = (size_t)sysconf(_SC_PAGESIZE);
	page_offset = (off_t)(phys_addr & (uintptr_t)(page_size - 1));
	page_base = (off_t)(phys_addr & ~(uintptr_t)(page_size - 1));
	actual_map_size = (size_t)page_offset + map_size;

	map_addr = mmap(NULL, actual_map_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, page_base);
	if (map_addr == MAP_FAILED) {
		perror("mmap失败");
		close(fd);
		return MAP_FAILED;
	}

	reg_region = (void *)((uint8_t *)map_addr + page_offset);
	*fd_out = fd;
	return reg_region;
}

static void unmap_physical_memory(void *reg_region, size_t map_size, int fd)
{
	size_t page_size = (size_t)sysconf(_SC_PAGESIZE);
	uintptr_t phys_addr = (uintptr_t)reg_region;
	off_t page_offset = (off_t)(phys_addr & (uintptr_t)(page_size - 1));
	void *actual_map_addr = (void *)((uintptr_t)reg_region - (uintptr_t)page_offset);
	size_t actual_map_size = (size_t)page_offset + map_size;

	if (munmap(actual_map_addr, actual_map_size) != 0)
		perror("munmap失败");

	close(fd);
}

static uint8_t unauthorized_suffix(void)
{
	unsigned int seed = (unsigned int)time(NULL) ^ (unsigned int)getpid();

	return (uint8_t)((seed % 200U) + 20U);
}

static void set_arp_ignore(const char *ifname, int value)
{
	char path[128];
	FILE *fp;

	if (ifname == NULL || ifname[0] == '\0')
		return;

	snprintf(path,
		 sizeof(path),
		 "/proc/sys/net/ipv4/conf/%s/arp_ignore",
		 ifname);
	fp = fopen(path, "w");
	if (fp == NULL)
		return;

	fprintf(fp, "%d\n", value);
	fclose(fp);
}

static int set_interface_arp_enabled(const char *ifname, int enabled)
{
	struct ifreq ifr;
	int sock;

	if (ifname == NULL || ifname[0] == '\0')
		return -1;

	memset(&ifr, 0, sizeof(ifr));
	strncpy(ifr.ifr_name, ifname, IFNAMSIZ - 1);

	sock = socket(AF_INET, SOCK_DGRAM, 0);
	if (sock < 0) {
		perror("设置网口ARP状态失败: socket");
		return -1;
	}

	if (ioctl(sock, SIOCGIFFLAGS, &ifr) == 0) {
		if (enabled)
			ifr.ifr_flags &= (short)~IFF_NOARP;
		else
			ifr.ifr_flags |= IFF_NOARP;
		ifr.ifr_flags |= IFF_UP;
		if (ioctl(sock, SIOCSIFFLAGS, &ifr) != 0) {
			perror("设置网口ARP状态失败");
			close(sock);
			return -1;
		}
	} else {
		perror("读取网口ARP状态失败");
		close(sock);
		return -1;
	}

	close(sock);
	return 0;
}

static void poison_uoe_registers(uintptr_t phys_addr, uint8_t suffix)
{
	volatile uint32_t *reg_ip;
	volatile uint32_t *reg_udp;
	void *reg_region;
	uint32_t poison_ip;
	uint32_t poison_udp;
	int fd;

	reg_region = map_physical_memory(phys_addr, MAP_SIZE, &fd);
	if (reg_region == MAP_FAILED) {
		fprintf(stderr, "授权失败后写入异常UOE寄存器失败: 无法映射寄存器\n");
		return;
	}

	reg_ip = (volatile uint32_t *)((uint8_t *)reg_region + REG_IP_OFFSET);
	reg_udp = (volatile uint32_t *)((uint8_t *)reg_region + REG_UDP_OFFSET);
	poison_ip = htonl(((uint32_t)UNAUTH_IP_PREFIX_A << 24) |
			  ((uint32_t)UNAUTH_IP_PREFIX_B << 16) |
			  ((uint32_t)UNAUTH_IP_PREFIX_C << 8) |
			  (uint32_t)suffix);
	poison_udp = UNAUTH_UDP_BASE + suffix;
	*reg_ip = poison_ip;
	*reg_udp = poison_udp;
	__sync_synchronize();

	unmap_physical_memory(reg_region, MAP_SIZE, fd);
	fprintf(stderr,
		"授权失败: 已写入异常UOE IP/UDP参数 203.0.113.%u:%u，100G以太网不会按正常地址工作\n",
		suffix,
		poison_udp);
}

static void poison_unauthorized_network(uintptr_t phys_addr, const char *ifname)
{
	uint8_t suffix = unauthorized_suffix();

	poison_uoe_registers(phys_addr, suffix);
	set_arp_ignore(ifname, 8);
	if (set_interface_arp_enabled(ifname, 0) == 0) {
		fprintf(stderr,
			"授权失败: 接口 %s 保持原IP和UP状态，但已禁用ARP应答，外部无法正常访问\n",
			ifname);
	}
}

static int check_hardware_auth(uintptr_t phys_addr, const char *ifname)
{
	const char *cmd = getenv("SET_ETH_PARAMS_AUTH_CMD");
	int status;

	if (cmd == NULL || cmd[0] == '\0')
		cmd = DEFAULT_AUTH_CMD;

	status = system(cmd);
	if (status == -1) {
		perror("执行硬件授权校验失败");
		poison_unauthorized_network(phys_addr, ifname);
		return -1;
	}

	if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
		fprintf(stderr, "硬件授权校验失败，禁止配置100G UOE寄存器\n");
		poison_unauthorized_network(phys_addr, ifname);
		return -1;
	}

	set_arp_ignore(ifname, 0);
	set_interface_arp_enabled(ifname, 1);
	return 0;
}

static int get_interface_ipv4(const char *ifname, char *ip_buf, size_t ip_buf_len)
{
	struct ifaddrs *ifaddr = NULL;
	struct ifaddrs *ifa;
	int ret = -1;

	if (getifaddrs(&ifaddr) != 0) {
		perror("getifaddrs失败");
		return -1;
	}

	for (ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next) {
		if (ifa->ifa_name == NULL || ifa->ifa_addr == NULL)
			continue;
		if (strcmp(ifa->ifa_name, ifname) != 0)
			continue;
		if (ifa->ifa_addr->sa_family != AF_INET)
			continue;

		if (inet_ntop(AF_INET,
			      &((struct sockaddr_in *)ifa->ifa_addr)->sin_addr,
			      ip_buf,
			      (socklen_t)ip_buf_len) == NULL) {
			perror("inet_ntop失败");
			ret = -1;
		} else {
			ret = 0;
		}
		break;
	}

	freeifaddrs(ifaddr);
	return ret;
}

static int configure_registers(uintptr_t phys_addr,
			       const char *ip_str,
			       unsigned short udp_port,
			       int use_little_endian,
			       int verbose)
{
	struct in_addr ip_addr;
	volatile uint32_t *reg_ip;
	volatile uint32_t *reg_udp;
	void *reg_region;
	uint32_t ip_value;
	uint32_t read_ip;
	uint32_t read_udp;
	uint32_t udp_value;
	int fd;
	int ip_ok;
	int udp_ok;

	if (inet_pton(AF_INET, ip_str, &ip_addr) != 1) {
		fprintf(stderr, "错误: 无效的IP地址格式: %s\n", ip_str);
		return 1;
	}

	ip_value = ip_addr.s_addr;
	if (use_little_endian)
		ip_value = __builtin_bswap32(ip_value);

	reg_region = map_physical_memory(phys_addr, MAP_SIZE, &fd);
	if (reg_region == MAP_FAILED)
		return 1;

	reg_ip = (volatile uint32_t *)((uint8_t *)reg_region + REG_IP_OFFSET);
	reg_udp = (volatile uint32_t *)((uint8_t *)reg_region + REG_UDP_OFFSET);

	if (verbose) {
		printf("以太网参数直接配置工具\n");
		printf("=======================\n");
		printf("物理地址: 0x%08lX\n", (unsigned long)phys_addr);
		printf("IP地址: %s\n", ip_str);
		printf("UDP端口: %u (0x%04X)\n", udp_port, udp_port);
		printf("字节序: %s\n", use_little_endian ? "little" : "big/network");
		printf("IP寄存器地址: %p\n", (void *)reg_ip);
		printf("UDP寄存器地址: %p\n", (void *)reg_udp);
		printf("原始IP寄存器: 0x%08X\n", *reg_ip);
		printf("原始UDP寄存器: 0x%08X\n", *reg_udp);
		printf("写入IP寄存器: 0x%08X\n", ip_value);
		printf("写入UDP寄存器: 0x%04X\n", udp_port);
	}

	*reg_ip = ip_value;
	udp_value = (uint32_t)udp_port;
	*reg_udp = udp_value;
	__sync_synchronize();

	read_ip = *reg_ip;
	read_udp = *reg_udp;
	ip_ok = (read_ip == ip_value);
	udp_ok = ((read_udp & 0xFFFFU) == udp_port);

	if (verbose) {
		printf("读取IP寄存器: 0x%08X\n", read_ip);
		printf("读取UDP寄存器: 0x%08X\n", read_udp);
		printf("IP校验: %s\n", ip_ok ? "OK" : "FAIL");
		printf("UDP校验: %s\n", udp_ok ? "OK" : "FAIL");
	}

	unmap_physical_memory(reg_region, MAP_SIZE, fd);

	return (ip_ok && udp_ok) ? 0 : 2;
}

static int watch_interface(uintptr_t phys_addr,
			   const char *ifname,
			   unsigned short udp_port,
			   int use_little_endian)
{
	char current_ip[IPV4_STR_LEN];
	char applied_ip[IPV4_STR_LEN];
	int last_had_ip = 0;

	applied_ip[0] = '\0';

	printf("开始监控接口 %s 的IPv4地址变化\n", ifname);
	printf("物理地址: 0x%08lX, UDP端口: %u, 字节序: %s\n",
	       (unsigned long)phys_addr,
	       udp_port,
	       use_little_endian ? "little" : "big/network");

	while (!g_stop_requested) {
		if (check_hardware_auth(phys_addr, ifname) != 0)
			return 1;

		if (get_interface_ipv4(ifname, current_ip, sizeof(current_ip)) == 0) {
			if (!last_had_ip || strcmp(applied_ip, current_ip) != 0) {
				printf("检测到 %s IPv4: %s，正在同步FPGA寄存器\n", ifname, current_ip);
				if (configure_registers(phys_addr,
							current_ip,
							udp_port,
							use_little_endian,
							0) != 0) {
					fprintf(stderr, "同步 %s -> FPGA 失败\n", current_ip);
				} else {
					strncpy(applied_ip, current_ip, sizeof(applied_ip) - 1);
					applied_ip[sizeof(applied_ip) - 1] = '\0';
					last_had_ip = 1;
					printf("已同步 %s 到FPGA寄存器\n", current_ip);
				}
			}
		} else if (last_had_ip) {
			printf("接口 %s 当前没有IPv4地址，等待重新配置\n", ifname);
			last_had_ip = 0;
			applied_ip[0] = '\0';
		}

		sleep(WATCH_INTERVAL_SEC);
	}

	printf("停止监控接口 %s\n", ifname);
	return 0;
}

int main(int argc, char *argv[])
{
	const char *ip_str = NULL;
	const char *watch_iface = NULL;
	uintptr_t phys_addr = DEFAULT_PHYS_ADDR;
	unsigned short udp_port = 0;
	int use_little_endian = 0;
	int opt;

	while ((opt = getopt(argc, argv, "a:i:w:p:bh")) != -1) {
		switch (opt) {
		case 'a':
			phys_addr = strtoul(optarg, NULL, 0);
			break;
		case 'i':
			ip_str = optarg;
			break;
		case 'w':
			watch_iface = optarg;
			break;
		case 'p':
			udp_port = (unsigned short)atoi(optarg);
			break;
		case 'b':
			use_little_endian = 1;
			break;
		case 'h':
			print_usage(argv[0]);
			return 0;
		default:
			print_usage(argv[0]);
			return 1;
		}
	}

	if (geteuid() != 0) {
		fprintf(stderr, "错误: 程序需要root权限运行\n");
		return 1;
	}

	if (watch_iface != NULL && ip_str != NULL) {
		fprintf(stderr, "错误: -i 和 -w 不能同时使用\n");
		return 1;
	}

	if (watch_iface == NULL && ip_str == NULL) {
		fprintf(stderr, "错误: 必须指定 -i <IP地址> 或 -w <接口名>\n");
		print_usage(argv[0]);
		return 1;
	}

	if (udp_port == 0)
		printf("警告: UDP端口为0，这可能不是有效的端口号\n");

	if (check_hardware_auth(phys_addr, watch_iface) != 0)
		return 1;

	signal(SIGINT, handle_signal);
	signal(SIGTERM, handle_signal);

	if (watch_iface != NULL)
		return watch_interface(phys_addr, watch_iface, udp_port, use_little_endian);

	return configure_registers(phys_addr, ip_str, udp_port, use_little_endian, 1);
}
