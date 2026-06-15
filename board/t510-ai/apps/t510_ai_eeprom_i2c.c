/*
 * t510_ai_eeprom_i2c.c
 *
 * Small fallback helper for 16-bit-address AT24 EEPROM access through
 * /dev/i2c-N. This is used when the kernel binds at24 but does not expose
 * an eeprom/nvmem sysfs binary file.
 */

#define _DEFAULT_SOURCE

#include <errno.h>
#include <fcntl.h>
#include <getopt.h>
#include <linux/i2c-dev.h>
#include <linux/i2c.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#ifndef I2C_M_RD
#define I2C_M_RD 0x0001
#endif

#define DEFAULT_SIZE 4096U
#define MAX_SIZE 32768U
#define EEPROM_PAGE_SIZE 64U
#define I2C_READ_CHUNK 128U
#define WRITE_DELAY_US 10000

static void usage(const char *prog)
{
	fprintf(stderr,
		"Usage:\n"
		"  %s --read --bus <n> --addr <0x50> [--size <bytes>]\n"
		"  %s --write <file> --bus <n> --addr <0x50>\n",
		prog,
		prog);
}

static int parse_u32(const char *s, unsigned int *out)
{
	char *end = NULL;
	unsigned long v;

	errno = 0;
	v = strtoul(s, &end, 0);
	if (errno != 0 || end == s || *end != '\0' || v > 0xffffffffUL)
		return -1;

	*out = (unsigned int)v;
	return 0;
}

static int open_i2c_dev(unsigned int bus)
{
	char path[64];

	snprintf(path, sizeof(path), "/dev/i2c-%u", bus);
	return open(path, O_RDWR);
}

static int claim_i2c_addr(int fd, unsigned int addr)
{
	if (ioctl(fd, I2C_SLAVE_FORCE, addr) < 0)
		return -1;
	return 0;
}

static int eeprom_read_chunk(int fd,
			     uint16_t addr,
			     uint16_t offset,
			     uint8_t *buf,
			     size_t len)
{
	uint8_t off_buf[2];
	struct i2c_msg msgs[2];
	struct i2c_rdwr_ioctl_data xfer;

	off_buf[0] = (uint8_t)(offset >> 8);
	off_buf[1] = (uint8_t)(offset & 0xffU);

	memset(msgs, 0, sizeof(msgs));
	msgs[0].addr = addr;
	msgs[0].flags = 0;
	msgs[0].len = sizeof(off_buf);
	msgs[0].buf = off_buf;
	msgs[1].addr = addr;
	msgs[1].flags = I2C_M_RD;
	msgs[1].len = (uint16_t)len;
	msgs[1].buf = buf;

	xfer.msgs = msgs;
	xfer.nmsgs = 2;
	return ioctl(fd, I2C_RDWR, &xfer);
}

static int eeprom_write_chunk(int fd,
			      uint16_t addr,
			      uint16_t offset,
			      const uint8_t *buf,
			      size_t len)
{
	uint8_t msg[2 + EEPROM_PAGE_SIZE];
	struct i2c_msg i2c_msg;
	struct i2c_rdwr_ioctl_data xfer;

	if (len > EEPROM_PAGE_SIZE)
		return -1;

	msg[0] = (uint8_t)(offset >> 8);
	msg[1] = (uint8_t)(offset & 0xffU);
	memcpy(msg + 2, buf, len);

	memset(&i2c_msg, 0, sizeof(i2c_msg));
	i2c_msg.addr = addr;
	i2c_msg.flags = 0;
	i2c_msg.len = (uint16_t)(len + 2);
	i2c_msg.buf = msg;

	xfer.msgs = &i2c_msg;
	xfer.nmsgs = 1;
	return ioctl(fd, I2C_RDWR, &xfer);
}

static int read_file(const char *path, uint8_t **data_out, size_t *size_out)
{
	struct stat st;
	uint8_t *data;
	int fd;
	ssize_t n;
	size_t used = 0;
	size_t cap;

	fd = open(path, O_RDONLY);
	if (fd < 0)
		return -1;

	if (fstat(fd, &st) == 0 && st.st_size > 0)
		cap = (size_t)st.st_size;
	else
		cap = 4096;

	data = malloc(cap);
	if (!data) {
		close(fd);
		return -1;
	}

	while ((n = read(fd, data + used, cap - used)) > 0) {
		used += (size_t)n;
		if (used == cap) {
			uint8_t *next;
			if (cap >= MAX_SIZE) {
				free(data);
				close(fd);
				errno = EFBIG;
				return -1;
			}
			cap *= 2;
			if (cap > MAX_SIZE)
				cap = MAX_SIZE;
			next = realloc(data, cap);
			if (!next) {
				free(data);
				close(fd);
				return -1;
			}
			data = next;
		}
	}

	close(fd);
	if (n < 0) {
		free(data);
		return -1;
	}

	*data_out = data;
	*size_out = used;
	return 0;
}

static int do_read(unsigned int bus, unsigned int addr, unsigned int size)
{
	uint8_t buf[I2C_READ_CHUNK];
	unsigned int offset = 0;
	int fd = open_i2c_dev(bus);

	if (fd < 0) {
		perror("open i2c");
		return 1;
	}
	if (claim_i2c_addr(fd, addr) < 0) {
		perror("claim i2c address");
		close(fd);
		return 1;
	}

	while (offset < size) {
		size_t chunk = size - offset;
		if (chunk > sizeof(buf))
			chunk = sizeof(buf);
		if (eeprom_read_chunk(fd, (uint16_t)addr, (uint16_t)offset, buf, chunk) < 0) {
			perror("i2c eeprom read");
			close(fd);
			return 1;
		}
		if (write(STDOUT_FILENO, buf, chunk) != (ssize_t)chunk) {
			perror("stdout");
			close(fd);
			return 1;
		}
		offset += (unsigned int)chunk;
	}

	close(fd);
	return 0;
}

static int do_write(unsigned int bus, unsigned int addr, const char *path)
{
	uint8_t *data = NULL;
	size_t size = 0;
	size_t offset = 0;
	int fd;

	if (read_file(path, &data, &size) != 0) {
		perror("read input");
		return 1;
	}
	if (size > MAX_SIZE) {
		fprintf(stderr, "input too large: %zu\n", size);
		free(data);
		return 1;
	}

	fd = open_i2c_dev(bus);
	if (fd < 0) {
		perror("open i2c");
		free(data);
		return 1;
	}
	if (claim_i2c_addr(fd, addr) < 0) {
		perror("claim i2c address");
		close(fd);
		free(data);
		return 1;
	}

	while (offset < size) {
		size_t page_room = EEPROM_PAGE_SIZE - (offset % EEPROM_PAGE_SIZE);
		size_t chunk = size - offset;
		if (chunk > page_room)
			chunk = page_room;
		if (eeprom_write_chunk(fd,
				       (uint16_t)addr,
				       (uint16_t)offset,
				       data + offset,
				       chunk) < 0) {
			perror("i2c eeprom write");
			close(fd);
			free(data);
			return 1;
		}
		usleep(WRITE_DELAY_US);
		offset += chunk;
	}

	close(fd);
	free(data);
	return 0;
}

int main(int argc, char **argv)
{
	enum { MODE_NONE, MODE_READ, MODE_WRITE } mode = MODE_NONE;
	const char *write_path = NULL;
	unsigned int bus = 0;
	unsigned int addr = 0;
	unsigned int size = DEFAULT_SIZE;
	int have_bus = 0;
	int have_addr = 0;
	int opt;

	static const struct option options[] = {
		{ "read", no_argument, NULL, 'r' },
		{ "write", required_argument, NULL, 'w' },
		{ "bus", required_argument, NULL, 'b' },
		{ "addr", required_argument, NULL, 'a' },
		{ "size", required_argument, NULL, 's' },
		{ "help", no_argument, NULL, 'h' },
		{ NULL, 0, NULL, 0 },
	};

	while ((opt = getopt_long(argc, argv, "rw:b:a:s:h", options, NULL)) != -1) {
		switch (opt) {
		case 'r':
			mode = MODE_READ;
			break;
		case 'w':
			mode = MODE_WRITE;
			write_path = optarg;
			break;
		case 'b':
			if (parse_u32(optarg, &bus) != 0)
				goto bad_args;
			have_bus = 1;
			break;
		case 'a':
			if (parse_u32(optarg, &addr) != 0)
				goto bad_args;
			have_addr = 1;
			break;
		case 's':
			if (parse_u32(optarg, &size) != 0 || size > MAX_SIZE)
				goto bad_args;
			break;
		case 'h':
			usage(argv[0]);
			return 0;
		default:
			goto bad_args;
		}
	}

	if (mode == MODE_NONE || !have_bus || !have_addr || addr > 0x7f)
		goto bad_args;
	if (mode == MODE_WRITE && !write_path)
		goto bad_args;

	if (mode == MODE_READ)
		return do_read(bus, addr, size);
	return do_write(bus, addr, write_path);

bad_args:
	usage(argv[0]);
	return 1;
}
