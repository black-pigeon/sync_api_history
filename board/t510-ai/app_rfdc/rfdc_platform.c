#include "rfdc_platform.h"

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include <metal/log.h>
#include <metal/sys.h>

#define APP_RFDC_COMPAT_PREFIX "xlnx,usp-rf-data-converter-"

static int read_file_exact(const char *path, void *buf, size_t size)
{
	int fd;
	ssize_t len;
	size_t total = 0;

	fd = open(path, O_RDONLY);
	if (fd < 0)
		return -errno;

	while (total < size) {
		len = read(fd, (char *)buf + total, size - total);
		if (len < 0) {
			close(fd);
			return -errno;
		}
		if (len == 0)
			break;
		total += (size_t)len;
	}
	close(fd);

	return total == size ? 0 : -EINVAL;
}

static int read_file_prefix(const char *path, const char *prefix)
{
	char buf[128] = {0};
	int fd;
	ssize_t len;

	fd = open(path, O_RDONLY);
	if (fd < 0)
		return -errno;

	len = read(fd, buf, sizeof(buf) - 1);
	close(fd);
	if (len < 0)
		return -errno;
	if ((size_t)len < strlen(prefix))
		return -EINVAL;

	return strncmp(buf, prefix, strlen(prefix)) == 0 ? 0 : -EINVAL;
}

static int join_path(char *dst, size_t dst_size, const char *dir, const char *name)
{
	int len;

	len = snprintf(dst, dst_size, "%s/%s", dir, name);
	if (len < 0 || (size_t)len >= dst_size)
		return -ENAMETOOLONG;

	return 0;
}

static int load_rfdc_config_from_node(const char *node_path, XRFdc_Config *config)
{
	char compatible_path[PATH_MAX];
	char param_path[PATH_MAX];
	int ret;

	ret = join_path(compatible_path, sizeof(compatible_path), node_path, "compatible");
	if (ret != 0)
		return ret;

	ret = read_file_prefix(compatible_path, APP_RFDC_COMPAT_PREFIX);
	if (ret != 0)
		return ret;

	ret = join_path(param_path, sizeof(param_path), node_path, "param-list");
	if (ret != 0)
		return ret;

	memset(config, 0, sizeof(*config));
	return read_file_exact(param_path, config, sizeof(*config));
}

static int map_rfdc_registers(struct app_rfdc_device *dev)
{
	long page_size;
	off_t page_base;
	off_t page_offset;
	size_t map_size;
	void *map;
	void *virt_base;

	page_size = sysconf(_SC_PAGESIZE);
	if (page_size <= 0)
		return -EINVAL;

	page_base = (off_t)(dev->config.BaseAddr & ~((metal_phys_addr_t)page_size - 1U));
	page_offset = (off_t)(dev->config.BaseAddr - page_base);
	map_size = (size_t)page_offset + XRFDC_REGION_SIZE;
	map_size = (map_size + (size_t)page_size - 1U) & ~((size_t)page_size - 1U);

	dev->mem_fd = open("/dev/mem", O_RDWR | O_SYNC);
	if (dev->mem_fd < 0)
		return -errno;

	map = mmap(NULL, map_size, PROT_READ | PROT_WRITE, MAP_SHARED, dev->mem_fd, page_base);
	if (map == MAP_FAILED)
		return -errno;

	virt_base = (void *)((uintptr_t)map + (uintptr_t)page_offset);
	dev->map_base = map;
	dev->map_size = map_size;
	dev->physmap[0] = dev->config.BaseAddr;
	metal_io_init(&dev->io, virt_base, dev->physmap, XRFDC_REGION_SIZE, (unsigned int)-1, 0,
		      NULL);
	dev->rfdc.io = &dev->io;

	return 0;
}

int app_rfdc_lookup_config(XRFdc_Config *config, u16 device_id, const char *dt_root)
{
	char node_path[PATH_MAX];
	int ret;

	ret = join_path(node_path, sizeof(node_path), dt_root, APP_RFDC_DEFAULT_NODE_RELATIVE);
	if (ret != 0) {
		fprintf(stderr, "RFDC node path is too long\n");
		return -1;
	}

	ret = load_rfdc_config_from_node(node_path, config);
	if (ret != 0) {
		fprintf(stderr, "failed to load RFDC config from %s\n", node_path);
		return -1;
	}

	if (config->DeviceId != device_id) {
		fprintf(stderr, "RFDC node %s has device id %u, expected %u\n", node_path,
			config->DeviceId, device_id);
		return -1;
	}

	printf("RFDC config loaded from %s\n", node_path);
	return 0;
}

int app_rfdc_initialize(struct app_rfdc_device *dev, const XRFdc_Config *config)
{
	struct metal_init_params init_params = METAL_INIT_DEFAULTS;
	u32 status;
	int ret;

	memset(dev, 0, sizeof(*dev));
	dev->mem_fd = -1;
	dev->config = *config;

	metal_set_log_level(METAL_LOG_WARNING);
	if (metal_init(&init_params) != 0) {
		fprintf(stderr, "metal_init failed\n");
		return -1;
	}
	dev->metal_ready = true;

	ret = map_rfdc_registers(dev);
	if (ret != 0) {
		fprintf(stderr, "failed to map RFDC registers at 0x%llx: %s\n",
			(unsigned long long)dev->config.BaseAddr, strerror(-ret));
		return -1;
	}

	status = XRFdc_CfgInitialize(&dev->rfdc, &dev->config);
	if (status != XRFDC_SUCCESS) {
		fprintf(stderr, "XRFdc_CfgInitialize failed\n");
		return -1;
	}

	dev->rfdc.UpdateMixerScale = 0;

	printf("RFDC base address: 0x%llx\n", (unsigned long long)dev->config.BaseAddr);
	return 0;
}

void app_rfdc_close(struct app_rfdc_device *dev)
{
	if (dev->rfdc.io != NULL) {
		metal_io_finish(dev->rfdc.io);
		dev->rfdc.io = NULL;
	}

	if (dev->map_base != NULL && dev->map_size != 0U)
		munmap(dev->map_base, dev->map_size);

	if (dev->mem_fd >= 0)
		close(dev->mem_fd);

	if (dev->metal_ready)
		metal_finish();
}
