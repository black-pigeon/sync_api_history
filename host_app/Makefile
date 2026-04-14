CC ?= gcc
CFLAGS ?= -O2 -Wall -Wextra -Wpedantic -std=c11
LDFLAGS ?=

DPDK_CFLAGS := $(shell pkg-config --cflags libdpdk 2>/dev/null)
DPDK_LIBS := $(shell pkg-config --libs libdpdk 2>/dev/null)

TARGETS := udp_fpga_test
ifeq ($(strip $(DPDK_LIBS)),)
DPDK_ENABLED := 0
else
DPDK_ENABLED := 1
TARGETS += udp_fpga_test_dpdk
endif

.PHONY: all clean

all: $(TARGETS)

udp_fpga_test: udp_fpga_test.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

udp_fpga_test_dpdk: udp_fpga_test_dpdk.c
	$(CC) $(CFLAGS) $(DPDK_CFLAGS) -o $@ $< $(DPDK_LIBS) $(LDFLAGS)

clean:
	rm -f udp_fpga_test udp_fpga_test_dpdk
