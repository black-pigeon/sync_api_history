#include <stdio.h>
#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <math.h>
#include <string.h>
#include "temp.h"

#define LOGE(fmt, ...) fprintf(stderr, fmt, ##__VA_ARGS__)
#define LOGD(fmt, ...) fprintf(stderr, fmt, ##__VA_ARGS__)
#define LOGI(fmt, ...) fprintf(stdout, fmt, ##__VA_ARGS__)

#define DEFAULT_MEM_DEVICE "/dev/mem"
#define DEFAULT_BASE_ADDRESS 0xF8800000
#define DEFAULT_MEM_SIZE 0x10000
#define CTRL_REG_OFFSET 0x1034
#define TEMP_REG_OFFSET 0x1404

static const temp_calibration_coeffs default_coeffs = {
    .a4 = -0.00000000336779,
    .a3 = 0.00004970078,
    .a2 = -0.27555553,
    .a1 = 679.76162695,
    .a0 = -629003.3278
};
static temp_sensor g_temp_sensor;
static int g_temp_sensor_initialized = 0;

/**
 * @brief 读取32位寄存器
 * @param device 温度传感器设备指针
 * @param offset 寄存器偏移地址
 * @return 寄存器值
 */
static uint32_t reg_read(temp_sensor *device, uint32_t offset)
{
    if (device == NULL || device->mem_map == NULL) {
        return 0;
    }
    
    return *(device->mem_map + offset / 4);
}

/**
 * @brief 写入32位寄存器
 * @param device 温度传感器设备指针
 * @param offset 寄存器偏移地址
 * @param value 要写入的值
 */
static void reg_write(temp_sensor *device, uint32_t offset, uint32_t value)
{
    if (device == NULL || device->mem_map == NULL) {
        return;
    }
    
    *(device->mem_map + offset / 4) = value;

    usleep(10);
}

/**
 * @brief 初始化温度传感器硬件
 * @param device 温度传感器设备指针
 * @return 成功返回0，失败返回-1
 */
static int temp_hardware_init(temp_sensor *device)
{
    if (device == NULL) {
        return -1;
    }
    uint32_t current_value = reg_read(device, CTRL_REG_OFFSET);
    uint32_t mask = ~(0x3F << 16);
    uint32_t cleared_value = current_value & mask;
    uint32_t new_value = cleared_value | (0x14 << 16);
    reg_write(device, CTRL_REG_OFFSET, new_value);
    
    return 0;
}

/**
 * @brief 读取原始温度数据
 * @param device 温度传感器设备指针
 * @return 原始温度数据（12位）
 */
static uint16_t read_raw_temp(temp_sensor *device)
{
    if (device == NULL) {
        return 0;
    }
    uint32_t readReg = reg_read(device, TEMP_REG_OFFSET);
    uint32_t writeReg_0 = readReg & 0xFFFEFFFF; 
    uint32_t writeReg_1 = writeReg_0 | 0x00010000; 
    reg_write(device, TEMP_REG_OFFSET, writeReg_0);
    usleep(100);
    reg_write(device, TEMP_REG_OFFSET, writeReg_1);
    sleep(1);
    uint32_t raw_reg = reg_read(device, TEMP_REG_OFFSET);
    uint16_t raw_data = raw_reg & 0xFFF;
    
    return raw_data;
}

/**
 * @brief 将原始数据转换为温度值（摄氏度）
 * @param raw_data 原始温度数据
 * @param coeffs 校准系数
 * @return 温度值（摄氏度）
 */
static double raw_to_celsius(uint16_t raw_data, const temp_calibration_coeffs *coeffs)
{
    double b = (double)raw_data / 2.0 + 3500.0;
    double temperature = coeffs->a4 * pow(b, 4) + 
                         coeffs->a3 * pow(b, 3) + 
                         coeffs->a2 * pow(b, 2) + 
                         coeffs->a1 * b + 
                         coeffs->a0;
    
    return temperature;
}

/**
 * @brief 初始化温度传感器
 * @param device 温度传感器设备指针
 * @param base_addr 内存基地址
 * @param mem_size 内存映射大小
 * @return 成功返回0，失败返回-1
 */
int temp_sensor_init(temp_sensor *device, uint32_t base_addr, uint32_t mem_size)
{
    if (device == NULL) {
        LOGE("temp_sensor_init: device is NULL\n");
        return -1;
    }
    memset(device, 0, sizeof(temp_sensor));
    device->base_addr = base_addr;
    device->mem_size = mem_size;
    device->fd = open(DEFAULT_MEM_DEVICE, O_RDWR | O_SYNC);
    if (device->fd < 0) {
        LOGE( "temp_sensor_init: Failed to open %s (need root?)\n", DEFAULT_MEM_DEVICE);
        return -1;
    }

    device->mem_map = mmap(NULL, mem_size, PROT_READ | PROT_WRITE, MAP_SHARED, device->fd, base_addr);
    if (device->mem_map == MAP_FAILED) {
        LOGE("temp_sensor_init: Failed to mmap address 0x%08X\n", base_addr);
        close(device->fd);
        device->fd = -1;
        return -1;
    }

    if (temp_hardware_init(device) < 0) {
        LOGE("temp_sensor_init: Hardware initialization failed\n");
        temp_sensor_exit(device);
        return -1;
    }
    
    device->initialized = 1;
    LOGD( "temp_sensor_init: Temperature sensor initialized successfully\n");
    
    return 0;
}

/**
 * @brief 清理温度传感器资源
 * @param device 温度传感器设备指针
 */
void temp_sensor_exit(temp_sensor *device)
{
    if (device == NULL) {
        return;
    }
    
    if (device->mem_map != NULL && device->mem_map != MAP_FAILED) {
        munmap((void*)device->mem_map, device->mem_size);
        device->mem_map = NULL;
    }
    
    if (device->fd >= 0) {
        close(device->fd);
        device->fd = -1;
    }
    
    device->initialized = 0;
    LOGI( "temp_sensor_exit: Temperature sensor resources cleaned up\n");
}

/**
 * @brief 获取芯片温度（摄氏度）
 * @param device 温度传感器设备指针
 * @return 芯片温度（摄氏度），失败返回-273.15（绝对零度）
 */
double temp_sensor_get_celsius(temp_sensor *device)
{
    if (device == NULL || !device->initialized) {
        LOGE("temp_sensor_get_celsius: Device not initialized\n");
        return -273.15;
    }
    uint16_t raw_data = read_raw_temp(device); 
    if (raw_data == 0 || raw_data == 0xFFF) {
        LOGE( "temp_sensor_get_celsius: Invalid raw data: 0x%03X\n", raw_data);
        return -273.15;
    }

    double temperature = raw_to_celsius(raw_data, &default_coeffs);
    if (temperature < -40.0 || temperature > 125.0) {
        LOGE("temp_sensor_get_celsius: Temperature out of range: %.2f °C\n", temperature);
        return -273.15;
    }

    return temperature;
}

/**
 * @brief 获取芯片温度（摄氏度）- 简化接口（使用默认参数）
 * @return 芯片温度（摄氏度），失败返回-273.15（绝对零度）
 */
double chip_temp_get_celsius(void)
{
    if (!g_temp_sensor_initialized) {
        LOGD("chip_temp_get_celsius: Initializing temperature sensor with default parameters...\n");
        if (temp_sensor_init(&g_temp_sensor, DEFAULT_BASE_ADDRESS, DEFAULT_MEM_SIZE) < 0) {
            LOGE("chip_temp_get_celsius: Initialization failed\n");
            return -273.15;
        }
        g_temp_sensor_initialized = 1;
    }
    
    return temp_sensor_get_celsius(&g_temp_sensor);
}

/**
 * @brief 清理温度传感器资源 - 简化接口
 */
void chip_temp_cleanup(void)
{
    if (g_temp_sensor_initialized) {
        temp_sensor_exit(&g_temp_sensor);
        g_temp_sensor_initialized = 0;
    }
}