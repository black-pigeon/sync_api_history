# Makefile for T510-AI direct ethernet parameter applications
#
# 使用Buildroot工具链交叉编译

# 项目根目录
PROJECT_ROOT := ../../..
# Buildroot主机工具链目录
BUILDROOT_HOST_DIR ?= $(PROJECT_ROOT)/buildroot-xilinx/output/t510-ai/host
# 交叉编译器
CROSS_COMPILE := $(BUILDROOT_HOST_DIR)/bin/aarch64-linux-gnu-gcc

CC := $(CROSS_COMPILE)
CFLAGS := -Wall -O2 -static
STRIP := $(BUILDROOT_HOST_DIR)/bin/aarch64-linux-gnu-strip

DIRECT_MMAP_TARGET := test_direct_mmap
DIRECT_SET_ETH_TARGET := set_eth_params_direct
FACTORYD_TARGET := t510_ai_factoryd
EEPROM_I2C_TARGET := t510_ai_eeprom_i2c
TARGETS := $(DIRECT_MMAP_TARGET) $(DIRECT_SET_ETH_TARGET) $(FACTORYD_TARGET) $(EEPROM_I2C_TARGET)

.PHONY: all clean

all: $(TARGETS)

$(DIRECT_MMAP_TARGET): test_direct_mmap.c
	$(CC) $(CFLAGS) -o $@ $<
	$(STRIP) --strip-all $@

$(DIRECT_SET_ETH_TARGET): set_eth_params_direct.c
	$(CC) $(CFLAGS) -o $@ $<
	$(STRIP) --strip-all $@

$(FACTORYD_TARGET): t510_ai_factoryd.c
	$(CC) $(CFLAGS) -o $@ $<
	$(STRIP) --strip-all $@

$(EEPROM_I2C_TARGET): t510_ai_eeprom_i2c.c
	$(CC) $(CFLAGS) -o $@ $<
	$(STRIP) --strip-all $@

clean:
	rm -f $(TARGETS) set_eth_params

install: $(TARGETS)
	# 这里可以添加安装到目标文件系统的逻辑
	# 例如: cp $(TARGET) $(TARGET_DIR)/usr/bin/
	@echo "请手动复制 $(TARGETS) 到目标文件系统"
