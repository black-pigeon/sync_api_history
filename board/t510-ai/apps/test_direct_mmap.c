/*
 * 直接内存映射测试工具
 * 通过/dev/mem直接映射物理内存，测试以太网硬件寄存器访问
 *
 * 使用方法:
 *   sudo ./test_direct_mmap [物理地址] [测试值]
 *
 * 示例:
 *   sudo ./test_direct_mmap 0xA000A000 0x12345678  # 测试REG_IP
 *   sudo ./test_direct_mmap 0xA000A004 0x00001234  # 测试REG_UDP
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <errno.h>

#define DEFAULT_PHYS_ADDR  0xA000A000  // REG_IP默认物理地址
#define DEFAULT_TEST_VALUE 0x12345678  // 默认测试值
#define MAP_SIZE           0x1000      // 映射大小（4KB页）

void print_usage(const char *prog_name) {
    printf("用法: %s [选项]\n", prog_name);
    printf("   [物理地址]    物理地址（十六进制，默认: 0x%08lX）\n",
           (unsigned long)DEFAULT_PHYS_ADDR);
    printf("   [测试值]      测试写入值（十六进制，默认: 0x%08X）\n",
           DEFAULT_TEST_VALUE);
    printf("\n示例:\n");
    printf("   %s 0xA000A000 0x12345678   # 测试REG_IP寄存器\n", prog_name);
    printf("   %s 0xA000A004 0x00001234   # 测试REG_UDP寄存器\n", prog_name);
    printf("   %s 0xA0009000 0xAABBCCDD   # 测试REG_MAC_LSB寄存器\n", prog_name);
    printf("\n注意: 需要root权限运行\n");
}

int main(int argc, char *argv[]) {
    uintptr_t phys_addr = DEFAULT_PHYS_ADDR;
    uint32_t test_value = DEFAULT_TEST_VALUE;
    int fd;
    void *map_addr;
    volatile uint32_t *reg_ptr;

    // 解析命令行参数
    if (argc > 1) {
        if (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        }

        // 解析物理地址
        phys_addr = strtoul(argv[1], NULL, 0);
    }

    if (argc > 2) {
        // 解析测试值
        test_value = strtoul(argv[2], NULL, 0);
    }

    printf("直接内存映射测试工具\n");
    printf("===================\n");
    printf("目标物理地址: 0x%08lX\n", (unsigned long)phys_addr);
    printf("测试写入值:   0x%08X\n", test_value);

    // 检查权限（实际运行需要root，这里只是提示）
    if (geteuid() != 0) {
        fprintf(stderr, "警告: 程序需要root权限运行\n");
        fprintf(stderr, "请使用: sudo %s 0x%08lX 0x%08X\n",
                argv[0], (unsigned long)phys_addr, test_value);
        // 继续执行，mmap失败时会报错
    }

    // 1. 打开/dev/mem设备
    printf("打开/dev/mem...\n");
    fd = open("/dev/mem", O_RDWR | O_SYNC);
    if (fd < 0) {
        perror("打开/dev/mem失败");
        fprintf(stderr, "可能原因:\n");
        fprintf(stderr, "  1. 没有root权限\n");
        fprintf(stderr, "  2. 内核未启用/dev/mem支持\n");
        fprintf(stderr, "  3. 内核配置了CONFIG_STRICT_DEVMEM=y（限制访问）\n");
        return 1;
    }

    // 2. 获取系统页大小并计算对齐参数
    size_t page_size = sysconf(_SC_PAGESIZE);
    off_t page_offset = phys_addr & (page_size - 1);
    off_t page_base = phys_addr & ~(page_size - 1);
    size_t map_len = page_offset + sizeof(uint32_t);  // 至少映射一个寄存器

    printf("系统页大小: %zu 字节\n", page_size);
    printf("页基址: 0x%08lX\n", (unsigned long)page_base);
    printf("页内偏移: 0x%08lX\n", (unsigned long)page_offset);
    printf("映射长度: %zu 字节\n", map_len);

    // 3. 映射物理内存到用户空间
    printf("映射物理内存...\n");
    map_addr = mmap(NULL,
                    map_len,
                    PROT_READ | PROT_WRITE,
                    MAP_SHARED,
                    fd,
                    page_base);

    if (map_addr == MAP_FAILED) {
        perror("mmap失败");
        fprintf(stderr, "可能原因:\n");
        fprintf(stderr, "  1. 地址超出可访问范围\n");
        fprintf(stderr, "  2. 权限不足\n");
        fprintf(stderr, "  3. 物理地址无效或设备不存在\n");
        close(fd);
        return 1;
    }

    // 4. 计算寄存器虚拟地址
    reg_ptr = (volatile uint32_t *)((uint8_t *)map_addr + page_offset);

    printf("\n映射成功！\n");
    printf("虚拟映射地址: %p\n", map_addr);
    printf("寄存器虚拟地址: %p\n", (void *)reg_ptr);
    printf("寄存器物理地址: 0x%08lX\n", (unsigned long)phys_addr);

    // 5. 读取原始值
    printf("\n读取原始值...\n");
    uint32_t original_value = *reg_ptr;
    printf("原始寄存器值: 0x%08X\n", original_value);

    // 6. 写入测试值
    printf("\n写入测试值...\n");
    printf("写入: 0x%08X\n", test_value);
    *reg_ptr = test_value;

    // 7. 内存屏障确保写入完成
    __sync_synchronize();

    // 8. 读取回寄存器验证
    printf("读取回寄存器...\n");
    uint32_t readback_value = *reg_ptr;
    printf("读取: 0x%08X\n", readback_value);

    // 9. 验证结果
    printf("\n验证结果:\n");
    if (readback_value == test_value) {
        printf("✅ 写入/读取一致！\n");
        printf("   硬件寄存器访问正常\n");
    } else {
        printf("⚠️  写入/读取不一致！\n");
        printf("   写入: 0x%08X\n", test_value);
        printf("   读取: 0x%08X\n", readback_value);
        printf("   差异: 0x%08X\n", readback_value ^ test_value);

        // 检查字节序问题
        uint32_t swapped = __builtin_bswap32(test_value);
        if (readback_value == swapped) {
            printf("   📝 注意: 读取值是大端格式的写入值\n");
            printf("   硬件可能期望大端（网络字节序）格式\n");
            printf("   原始写入值: 0x%08X (小端)\n", test_value);
            printf("   大端格式:   0x%08X (匹配读取值)\n", swapped);
        }
    }

    // 10. 可选：恢复原始值
    if (original_value != test_value) {
        printf("\n恢复原始值...\n");
        printf("恢复为: 0x%08X\n", original_value);
        *reg_ptr = original_value;
        __sync_synchronize();

        uint32_t verify_value = *reg_ptr;
        if (verify_value == original_value) {
            printf("✅ 原始值恢复成功\n");
        } else {
            printf("⚠️  原始值恢复失败: 读取到 0x%08X\n", verify_value);
        }
    }

    // 11. 测试常见寄存器地址
    if (phys_addr == DEFAULT_PHYS_ADDR) {
        printf("\n📋 常见以太网寄存器地址参考:\n");
        printf("  0xA000A000  REG_IP      (IP地址配置)\n");
        printf("  0xA000A004  REG_UDP     (UDP端口配置)\n");
        printf("  0xA000A010  REG_BRIDGE_MAC_LSB\n");
        printf("  0xA000A014  REG_BRIDGE_MAC_MSB\n");
        printf("  0xA000A018  REG_BRIDGE_IP\n");
        printf("  0xA000A01C  REG_BRIDGE_UDP\n");
        printf("  0xA000A020  REG_BRIDGE_ENABLE\n");
        printf("  0xA0009000  REG_MAC_LSB (NIXGE控制区域，可能需要内核访问)\n");
        printf("  0xA0009004  REG_MAC_MSB (NIXGE控制区域)\n");
    }

    // 12. 清理
    printf("\n清理资源...\n");
    if (munmap(map_addr, map_len) != 0) {
        perror("munmap失败");
    } else {
        printf("✅ 内存映射已释放\n");
    }

    close(fd);
    printf("✅ /dev/mem已关闭\n");
    printf("\n测试完成！\n");

    return (readback_value == test_value) ? 0 : 2;
}