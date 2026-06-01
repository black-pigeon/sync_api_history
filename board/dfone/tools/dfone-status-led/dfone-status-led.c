#define _DEFAULT_SOURCE

#include <errno.h>
#include <fcntl.h>
#include <linux/gpio.h>
#include <poll.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

#define DEFAULT_GPIO_OFFSET 83U
#define DEFAULT_MODE_FILE "/run/dfone-status-led/mode"
#define GPIO_MAX_CHIPS 32
#define GPIO_DEFAULT_CHIP_HINT "zynqmp_gpio"

static volatile sig_atomic_t g_running = 1;

static void signal_handler(int signo)
{
	(void)signo;
	g_running = 0;
}

static int mkdir_p(const char *path)
{
	char tmp[PATH_MAX];
	size_t len;

	if (!path || path[0] == '\0')
		return -1;
	len = strlen(path);
	if (len >= sizeof(tmp))
		return -1;
	memcpy(tmp, path, len + 1);

	for (char *p = tmp + 1; *p; ++p) {
		if (*p != '/')
			continue;
		*p = '\0';
		if (mkdir(tmp, 0755) != 0 && errno != EEXIST)
			return -1;
		*p = '/';
	}

	if (mkdir(tmp, 0755) != 0 && errno != EEXIST)
		return -1;
	return 0;
}

static int ensure_parent_dir(const char *path)
{
	char tmp[PATH_MAX];
	char *slash;

	if (!path || strlen(path) >= sizeof(tmp))
		return -1;
	strcpy(tmp, path);
	slash = strrchr(tmp, '/');
	if (!slash || slash == tmp)
		return 0;
	*slash = '\0';
	return mkdir_p(tmp);
}

static int write_mode_file(const char *path, const char *mode)
{
	int fd;
	size_t len;

	if (ensure_parent_dir(path) != 0)
		return -1;

	fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (fd < 0)
		return -1;

	len = strlen(mode);
	if (write(fd, mode, len) != (ssize_t)len ||
	    write(fd, "\n", 1) != 1) {
		close(fd);
		return -1;
	}

	return close(fd);
}

static int read_mode_file(const char *path, char *mode, size_t mode_size)
{
	int fd;
	ssize_t n;

	if (!mode || mode_size == 0)
		return -1;
	mode[0] = '\0';

	fd = open(path, O_RDONLY);
	if (fd < 0)
		return -1;

	n = read(fd, mode, mode_size - 1);
	close(fd);
	if (n < 0)
		return -1;

	mode[n] = '\0';
	for (ssize_t i = 0; i < n; ++i) {
		if (mode[i] == '\r' || mode[i] == '\n' ||
		    mode[i] == ' ' || mode[i] == '\t') {
			mode[i] = '\0';
			break;
		}
	}
	return 0;
}

static int open_gpio_chip_for_offset(unsigned int offset, char *chip_path,
				     size_t chip_path_size)
{
	const char *override_path = getenv("DFONE_STATUS_LED_GPIOCHIP");
	int fallback_fd = -1;
	char fallback_path[64] = {0};

	if (override_path != NULL && override_path[0] != '\0') {
		int fd = open(override_path, O_RDONLY);
		if (fd < 0)
			return -1;
		snprintf(chip_path, chip_path_size, "%s", override_path);
		return fd;
	}

	for (int idx = 0; idx < GPIO_MAX_CHIPS; ++idx) {
		char path[64];
		struct gpiochip_info info = {0};
		int fd;

		snprintf(path, sizeof(path), "/dev/gpiochip%d", idx);
		fd = open(path, O_RDONLY);
		if (fd < 0)
			continue;

		if (ioctl(fd, GPIO_GET_CHIPINFO_IOCTL, &info) < 0) {
			close(fd);
			continue;
		}

		if ((unsigned int)info.lines <= offset) {
			close(fd);
			continue;
		}

		if (strstr(info.label, GPIO_DEFAULT_CHIP_HINT) != NULL ||
		    strstr(info.name, GPIO_DEFAULT_CHIP_HINT) != NULL) {
			snprintf(chip_path, chip_path_size, "%s", path);
			return fd;
		}

		if (fallback_fd < 0) {
			fallback_fd = fd;
			snprintf(fallback_path, sizeof(fallback_path), "%s", path);
			continue;
		}

		close(fd);
	}

	if (fallback_fd >= 0) {
		snprintf(chip_path, chip_path_size, "%s", fallback_path);
		return fallback_fd;
	}

	return -1;
}

static int request_led_gpio(unsigned int offset, bool initial_value)
{
	char chip_path[64] = {0};
	struct gpiohandle_request req = {0};
	int chip_fd;

	chip_fd = open_gpio_chip_for_offset(offset, chip_path, sizeof(chip_path));
	if (chip_fd < 0)
		return -1;

	req.lines = 1;
	req.lineoffsets[0] = offset;
	req.flags = GPIOHANDLE_REQUEST_OUTPUT;
	req.default_values[0] = initial_value ? 1 : 0;
	snprintf(req.consumer_label, sizeof(req.consumer_label), "dfone-status-led");

	if (ioctl(chip_fd, GPIO_GET_LINEHANDLE_IOCTL, &req) < 0) {
		close(chip_fd);
		return -1;
	}

	close(chip_fd);
	return req.fd;
}

static int set_led(int line_fd, bool value)
{
	struct gpiohandle_data data = {0};

	data.values[0] = value ? 1 : 0;
	return ioctl(line_fd, GPIOHANDLE_SET_LINE_VALUES_IOCTL, &data);
}

static bool mode_static_value(const char *mode, bool *value)
{
	if (strcmp(mode, "on") == 0) {
		*value = true;
		return true;
	}
	if (strcmp(mode, "off") == 0) {
		*value = false;
		return true;
	}
	return false;
}

static int mode_next_step(const char *mode, unsigned int *step, bool *value)
{
	static const bool heartbeat_values[] = {true, false, true, false};
	static const int heartbeat_delays_ms[] = {80, 120, 80, 1200};

	if (strcmp(mode, "update") == 0 || strcmp(mode, "fast") == 0) {
		*value = (*step % 2U) == 0U;
		*step = (*step + 1U) % 2U;
		return 80;
	}

	*value = heartbeat_values[*step % 4U];
	const int delay_ms = heartbeat_delays_ms[*step % 4U];
	*step = (*step + 1U) % 4U;
	return delay_ms;
}

static int run_daemon(unsigned int gpio_offset, const char *mode_file)
{
	int line_fd;
	bool led = false;
	bool static_value = false;
	unsigned int step = 0;
	char mode[32] = "heartbeat";

	if (write_mode_file(mode_file, mode) != 0)
		fprintf(stderr, "failed to initialize mode file: %s\n", mode_file);

	line_fd = request_led_gpio(gpio_offset, led);
	if (line_fd < 0) {
		fprintf(stderr, "failed to request status LED GPIO offset %u: %s\n",
			gpio_offset, strerror(errno));
		return 1;
	}

	while (g_running) {
		char new_mode[32];
		int delay_ms;

		if (read_mode_file(mode_file, new_mode, sizeof(new_mode)) == 0 &&
		    new_mode[0] != '\0') {
			if (strcmp(mode, new_mode) != 0) {
				snprintf(mode, sizeof(mode), "%s", new_mode);
				step = 0;
			}
		}

		if (mode_static_value(mode, &static_value)) {
			led = static_value;
			delay_ms = 500;
		} else {
			delay_ms = mode_next_step(mode, &step, &led);
		}

		if (set_led(line_fd, led) != 0) {
			fprintf(stderr, "failed to set status LED: %s\n", strerror(errno));
			break;
		}

		poll(NULL, 0, delay_ms);
	}

	(void)set_led(line_fd, false);
	close(line_fd);
	return 0;
}

static void usage(const char *prog)
{
	printf("Usage: %s [--gpio-offset N] [--mode-file PATH] [--set-mode MODE]\n",
	       prog);
	printf("Modes: heartbeat, update, fast, on, off\n");
}

int main(int argc, char **argv)
{
	unsigned int gpio_offset = DEFAULT_GPIO_OFFSET;
	const char *mode_file = DEFAULT_MODE_FILE;
	const char *set_mode = NULL;

	for (int i = 1; i < argc; ++i) {
		if (strcmp(argv[i], "--gpio-offset") == 0 && i + 1 < argc) {
			char *end = NULL;
			unsigned long value = strtoul(argv[++i], &end, 0);
			if (!end || *end != '\0') {
				fprintf(stderr, "invalid GPIO offset: %s\n", argv[i]);
				return 2;
			}
			gpio_offset = (unsigned int)value;
		} else if (strcmp(argv[i], "--mode-file") == 0 && i + 1 < argc) {
			mode_file = argv[++i];
		} else if (strcmp(argv[i], "--set-mode") == 0 && i + 1 < argc) {
			set_mode = argv[++i];
		} else if (strcmp(argv[i], "--help") == 0 ||
			   strcmp(argv[i], "-h") == 0) {
			usage(argv[0]);
			return 0;
		} else {
			usage(argv[0]);
			return 2;
		}
	}

	if (set_mode != NULL)
		return write_mode_file(mode_file, set_mode) == 0 ? 0 : 1;

	signal(SIGINT, signal_handler);
	signal(SIGTERM, signal_handler);

	return run_daemon(gpio_offset, mode_file);
}
