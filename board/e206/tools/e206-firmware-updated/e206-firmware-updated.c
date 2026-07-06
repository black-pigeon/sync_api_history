#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <mtd/mtd-user.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/select.h>
#include <time.h>
#include <unistd.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

#define DEFAULT_PORT 49312
#define DEFAULT_UPDATE_SCRIPT "/usr/sbin/e206-fw-update"
#define DEFAULT_BOARD_ID_TOOL "/usr/sbin/e206_get_dna"
#define DEFAULT_STATUS_LED_TOOL "/usr/sbin/e206-status-led"
#define DEFAULT_UPLOAD_DIR "/tmp/e206-fw-update"
#define DEFAULT_NETWORK_CONFIG "/tmp/e206-network.conf"
#define UOE_NETCFG_MTD_NAME "uoe-netcfg"
#define UOE_NETCFG_ENV_MTD "E206_UOE_NETCFG_MTD"
#define UOE_NETCFG_MAGIC 0x554F454Eu
#define UOE_NETCFG_VERSION 1u
#define DEFAULT_UOE_IP ((192u << 24) | (168u << 16) | (1u << 8) | 10u)
#define DEFAULT_UOE_MAC 0xE078A3000011ULL
#define DEFAULT_UOE_PREFIX_LEN 24u
#define MAX_LINE 256
#define MAX_UPDATE_OUTPUT (128U * 1024U)
#define MAX_NETWORK_CONFIG (8U * 1024U)
#define DEFAULT_UPDATE_IDLE_TIMEOUT_SEC 300U
#define DEFAULT_UPDATE_TOTAL_TIMEOUT_SEC 1800U
#define UPDATE_KILL_GRACE_SEC 5U

static int g_port = DEFAULT_PORT;
static const char *g_update_script = DEFAULT_UPDATE_SCRIPT;
static const char *g_board_id_tool = DEFAULT_BOARD_ID_TOOL;
static const char *g_status_led_tool = DEFAULT_STATUS_LED_TOOL;
static const char *g_upload_dir = DEFAULT_UPLOAD_DIR;
static const char *g_network_config = DEFAULT_NETWORK_CONFIG;

static bool receive_file_to_path(int fd, const char *path, unsigned long long data_len);

struct uoe_netcfg_record {
	uint32_t magic;
	uint16_t version;
	uint16_t length;
	uint32_t ip;
	uint8_t prefix_len;
	uint8_t reserved0[3];
	uint64_t mac;
	uint8_t reserved1[32];
	uint32_t crc32;
};

struct uoe_net_config {
	uint32_t ip;
	uint64_t mac;
	uint8_t prefix_len;
	bool persisted;
};

static bool send_all(int fd, const void *data, size_t size)
{
	const char *ptr = (const char *)data;
	size_t sent = 0;

	while (sent < size) {
		ssize_t n;
#ifdef MSG_NOSIGNAL
		n = send(fd, ptr + sent, size - sent, MSG_NOSIGNAL);
#else
		n = send(fd, ptr + sent, size - sent, 0);
#endif
		if (n < 0) {
			if (errno == EINTR)
				continue;
			return false;
		}
		if (n == 0)
			return false;
		sent += (size_t)n;
	}
	return true;
}

static unsigned int env_uint(const char *name, unsigned int default_value,
			     unsigned int min_value, unsigned int max_value)
{
	const char *text = getenv(name);
	char *end = NULL;
	unsigned long value;

	if (!text || !*text)
		return default_value;
	errno = 0;
	value = strtoul(text, &end, 10);
	if (errno != 0 || end == text || *end != '\0')
		return default_value;
	if (value < min_value)
		value = min_value;
	if (value > max_value)
		value = max_value;
	return (unsigned int)value;
}

static bool wait_pid_timeout(pid_t pid, int *status, unsigned int timeout_sec)
{
	time_t deadline = time(NULL) + (time_t)timeout_sec;

	while (true) {
		pid_t rc = waitpid(pid, status, WNOHANG);
		if (rc == pid)
			return true;
		if (rc < 0)
			return errno == ECHILD;
		if (time(NULL) >= deadline)
			return false;
		sleep(1);
	}
}

static void signal_update_process(pid_t pid, int sig)
{
	if (pid <= 0)
		return;
	if (kill(-pid, sig) != 0 && errno == ESRCH)
		(void)kill(pid, sig);
}

static bool recv_all(int fd, void *data, size_t size)
{
	char *ptr = (char *)data;
	size_t received = 0;

	while (received < size) {
		ssize_t n = recv(fd, ptr + received, size - received, 0);
		if (n < 0) {
			if (errno == EINTR)
				continue;
			return false;
		}
		if (n == 0)
			return false;
		received += (size_t)n;
	}
	return true;
}

static bool recv_line(int fd, char *line, size_t line_size)
{
	size_t pos = 0;

	if (line_size == 0)
		return false;

	while (pos + 1 < line_size) {
		char ch = '\0';
		ssize_t n = recv(fd, &ch, 1, 0);
		if (n < 0) {
			if (errno == EINTR)
				continue;
			return false;
		}
		if (n == 0)
			return false;
		if (ch == '\n') {
			line[pos] = '\0';
			return true;
		}
		if (ch != '\r')
			line[pos++] = ch;
	}

	line[pos] = '\0';
	return false;
}

static void send_err(int fd, const char *msg)
{
	char line[MAX_LINE];
	snprintf(line, sizeof(line), "ERR %s\n", msg ? msg : "unknown error");
	(void)send_all(fd, line, strlen(line));
}

static void send_payload(int fd, const char *payload)
{
	char header[64];
	size_t len = strlen(payload);

	snprintf(header, sizeof(header), "OK %zu\n", len);
	(void)send_all(fd, header, strlen(header));
	(void)send_all(fd, payload, len);
}

static void send_data_payload(int fd, const void *payload, size_t len)
{
	char header[64];

	snprintf(header, sizeof(header), "OK %zu\n", len);
	(void)send_all(fd, header, strlen(header));
	(void)send_all(fd, payload, len);
}

static void send_update_data(int fd, const char *tag, const char *payload, size_t len)
{
	char header[64];

	snprintf(header, sizeof(header), "%s %zu\n", tag, len);
	(void)send_all(fd, header, strlen(header));
	(void)send_all(fd, payload, len);
}

static void send_update_payload(int fd, const char *tag, const char *payload)
{
	send_update_data(fd, tag, payload, strlen(payload));
}

static void trim(char *s)
{
	char *start = s;
	size_t len;

	while (*start == ' ' || *start == '\t' || *start == '\r' || *start == '\n')
		start++;
	if (start != s)
		memmove(s, start, strlen(start) + 1);

	len = strlen(s);
	while (len > 0 &&
	       (s[len - 1] == ' ' || s[len - 1] == '\t' ||
		s[len - 1] == '\r' || s[len - 1] == '\n')) {
		s[--len] = '\0';
	}
}

static uint32_t crc32_update(uint32_t crc, const void *data, size_t len)
{
	const uint8_t *bytes = (const uint8_t *)data;

	crc = ~crc;
	for (size_t i = 0; i < len; i++) {
		crc ^= bytes[i];
		for (uint32_t bit = 0; bit < 8u; bit++) {
			uint32_t mask = 0u - (crc & 1u);
			crc = (crc >> 1) ^ (0xEDB88320u & mask);
		}
	}

	return ~crc;
}

static uint32_t uoe_record_crc(const struct uoe_netcfg_record *record)
{
	return crc32_update(0u, record, offsetof(struct uoe_netcfg_record, crc32));
}

static bool uoe_ip_valid(uint32_t ip)
{
	if (ip == 0u || ip == 0xFFFFFFFFu)
		return false;
	if ((ip & 0xFF000000u) == 0x00000000u)
		return false;
	if ((ip & 0xFF000000u) == 0x7F000000u)
		return false;
	if ((ip & 0xFFFF0000u) == 0xA9FE0000u)
		return false;
	if ((ip & 0xF0000000u) == 0xE0000000u)
		return false;
	return true;
}

static bool uoe_mac_valid(uint64_t mac)
{
	uint64_t value = mac & 0xFFFFFFFFFFFFULL;

	if (value == 0u || value == 0xFFFFFFFFFFFFULL)
		return false;
	if ((value & 0x010000000000ULL) != 0u)
		return false;
	return true;
}

static void uoe_config_default(struct uoe_net_config *config)
{
	config->ip = DEFAULT_UOE_IP;
	config->mac = DEFAULT_UOE_MAC;
	config->prefix_len = DEFAULT_UOE_PREFIX_LEN;
	config->persisted = false;
}

static int uoe_mtd_by_name(const char *label, char *path, size_t path_len)
{
	for (unsigned int i = 0; i < 32u; i++) {
		char name_path[64];
		char name[64];
		FILE *fp;

		snprintf(name_path, sizeof(name_path), "/sys/class/mtd/mtd%u/name", i);
		fp = fopen(name_path, "r");
		if (!fp)
			continue;
		if (fgets(name, sizeof(name), fp)) {
			name[strcspn(name, "\r\n")] = '\0';
			if (strcmp(name, label) == 0) {
				fclose(fp);
				snprintf(path, path_len, "/dev/mtd%u", i);
				return 0;
			}
		}
		fclose(fp);
	}
	return -1;
}

static int uoe_get_mtd_path(char *path, size_t path_len)
{
	const char *env_path = getenv(UOE_NETCFG_ENV_MTD);

	if (env_path && env_path[0] != '\0') {
		snprintf(path, path_len, "%s", env_path);
		return 0;
	}

	return uoe_mtd_by_name(UOE_NETCFG_MTD_NAME, path, path_len);
}

static int uoe_record_to_config(const struct uoe_netcfg_record *record,
				struct uoe_net_config *config)
{
	if (record->magic != UOE_NETCFG_MAGIC ||
	    record->version != UOE_NETCFG_VERSION ||
	    record->length != sizeof(*record) ||
	    record->crc32 != uoe_record_crc(record) ||
	    !uoe_ip_valid(record->ip) ||
	    !uoe_mac_valid(record->mac) ||
	    record->prefix_len == 0u ||
	    record->prefix_len > 32u) {
		return -1;
	}

	config->ip = record->ip;
	config->mac = record->mac & 0xFFFFFFFFFFFFULL;
	config->prefix_len = record->prefix_len;
	config->persisted = true;
	return 0;
}

static int uoe_config_to_record(const struct uoe_net_config *config,
				struct uoe_netcfg_record *record)
{
	if (!uoe_ip_valid(config->ip) || !uoe_mac_valid(config->mac))
		return -1;

	memset(record, 0, sizeof(*record));
	record->magic = UOE_NETCFG_MAGIC;
	record->version = UOE_NETCFG_VERSION;
	record->length = sizeof(*record);
	record->ip = config->ip;
	record->prefix_len = config->prefix_len == 0u ?
			     DEFAULT_UOE_PREFIX_LEN : config->prefix_len;
	record->mac = config->mac & 0xFFFFFFFFFFFFULL;
	record->crc32 = uoe_record_crc(record);
	return 0;
}

static int uoe_load_config(struct uoe_net_config *config)
{
	char path[64];
	struct uoe_netcfg_record record;
	int fd;
	ssize_t n;

	uoe_config_default(config);
	if (uoe_get_mtd_path(path, sizeof(path)) < 0)
		return -1;

	fd = open(path, O_RDONLY);
	if (fd < 0)
		return -1;
	memset(&record, 0, sizeof(record));
	n = pread(fd, &record, sizeof(record), 0);
	close(fd);
	if (n != (ssize_t)sizeof(record))
		return -1;

	return uoe_record_to_config(&record, config);
}

static int uoe_save_config(const struct uoe_net_config *config)
{
	char path[64];
	int fd;
	struct mtd_info_user mtd_info;
	struct erase_info_user erase_info;
	struct uoe_netcfg_record record;
	struct uoe_netcfg_record verify_record;
	ssize_t n;

	if (uoe_get_mtd_path(path, sizeof(path)) < 0)
		return -1;
	if (uoe_config_to_record(config, &record) < 0)
		return -1;

	fd = open(path, O_RDWR);
	if (fd < 0)
		return -1;
	if (ioctl(fd, MEMGETINFO, &mtd_info) < 0) {
		close(fd);
		return -1;
	}
	if (mtd_info.size < sizeof(record) || mtd_info.erasesize < sizeof(record)) {
		close(fd);
		return -1;
	}

	erase_info.start = 0u;
	erase_info.length = mtd_info.erasesize;
	if (ioctl(fd, MEMERASE, &erase_info) < 0) {
		close(fd);
		return -1;
	}
	n = pwrite(fd, &record, sizeof(record), 0);
	if (n != (ssize_t)sizeof(record)) {
		close(fd);
		return -1;
	}
	if (fsync(fd) < 0 && errno != EINVAL && errno != ENOTTY
#ifdef EOPNOTSUPP
	    && errno != EOPNOTSUPP
#endif
	    ) {
		close(fd);
		return -1;
	}
	memset(&verify_record, 0, sizeof(verify_record));
	n = pread(fd, &verify_record, sizeof(verify_record), 0);
	if (n != (ssize_t)sizeof(verify_record) ||
	    memcmp(&verify_record, &record, sizeof(record)) != 0) {
		close(fd);
		errno = EIO;
		return -1;
	}
	close(fd);
	return 0;
}

static bool parse_uoe_ip(const char *text, uint32_t *ip)
{
	struct in_addr addr;

	if (!text || inet_pton(AF_INET, text, &addr) != 1)
		return false;
	*ip = ntohl(addr.s_addr);
	return uoe_ip_valid(*ip);
}

static bool parse_uoe_mac(const char *text, uint64_t *mac)
{
	unsigned int b[6];
	char tail;
	int n;

	if (!text)
		return false;
	n = sscanf(text, "%x:%x:%x:%x:%x:%x%c",
		   &b[0], &b[1], &b[2], &b[3], &b[4], &b[5], &tail);
	if (n != 6) {
		n = sscanf(text, "%x-%x-%x-%x-%x-%x%c",
			   &b[0], &b[1], &b[2], &b[3], &b[4], &b[5], &tail);
	}
	if (n != 6) {
		unsigned long long value;
		char *end = NULL;

		errno = 0;
		value = strtoull(text, &end, 16);
		if (errno != 0 || end == text || *end != '\0' ||
		    value > 0xFFFFFFFFFFFFULL)
			return false;
		*mac = value;
		return uoe_mac_valid(*mac);
	}

	*mac = 0u;
	for (size_t i = 0; i < 6u; i++) {
		if (b[i] > 0xFFu)
			return false;
		*mac = (*mac << 8) | b[i];
	}
	return uoe_mac_valid(*mac);
}

static void uoe_ip_to_str(uint32_t ip, char *buf, size_t len)
{
	struct in_addr addr = { .s_addr = htonl(ip) };
	inet_ntop(AF_INET, &addr, buf, len);
}

static void uoe_mac_to_str(uint64_t mac, char *buf, size_t len)
{
	snprintf(buf, len, "%02llX:%02llX:%02llX:%02llX:%02llX:%02llX",
		 (unsigned long long)((mac >> 40) & 0xFFu),
		 (unsigned long long)((mac >> 32) & 0xFFu),
		 (unsigned long long)((mac >> 24) & 0xFFu),
		 (unsigned long long)((mac >> 16) & 0xFFu),
		 (unsigned long long)((mac >> 8) & 0xFFu),
		 (unsigned long long)(mac & 0xFFu));
}

static void send_uoe_config_payload(int fd, const struct uoe_net_config *config)
{
	char ip[INET_ADDRSTRLEN];
	char mac[18];
	char payload[256];

	uoe_ip_to_str(config->ip, ip, sizeof(ip));
	uoe_mac_to_str(config->mac, mac, sizeof(mac));
	snprintf(payload, sizeof(payload),
		 "format=e206-uoe-netcfg-v1\n"
		 "persisted=%u\n"
		 "ip=%s\n"
		 "prefix_len=%u\n"
		 "mac=%s\n",
		 config->persisted ? 1u : 0u,
		 ip,
		 config->prefix_len,
		 mac);
	send_payload(fd, payload);
}

static bool ensure_parent_dir(const char *path)
{
	char tmp[PATH_MAX];
	char *slash;

	if (!path || strlen(path) >= sizeof(tmp))
		return false;
	strcpy(tmp, path);
	slash = strrchr(tmp, '/');
	if (!slash || slash == tmp)
		return true;
	*slash = '\0';

	for (char *p = tmp + 1; *p; ++p) {
		if (*p != '/')
			continue;
		*p = '\0';
		if (mkdir(tmp, 0755) != 0 && errno != EEXIST)
			return false;
		*p = '/';
	}
	return mkdir(tmp, 0755) == 0 || errno == EEXIST;
}

static bool receive_bytes_to_path(int fd, const char *path, unsigned long long data_len)
{
	if (data_len > MAX_NETWORK_CONFIG || !ensure_parent_dir(path))
		return false;
	return receive_file_to_path(fd, path, data_len);
}

static void send_progress(int fd, unsigned int percent, const char *message)
{
	char line[256];

	if (percent > 100)
		percent = 100;
	snprintf(line, sizeof(line), "PROGRESS %u %s\n", percent,
		 message ? message : "");
	(void)send_all(fd, line, strlen(line));
}

static bool valid_mode(const char *mode)
{
	return strcmp(mode, "qspi") == 0 || strcmp(mode, "sd") == 0;
}

static void set_status_led(const char *mode)
{
	pid_t pid;

	if (!mode || access(g_status_led_tool, X_OK) != 0)
		return;

	pid = fork();
	if (pid < 0)
		return;
	if (pid == 0) {
		execl(g_status_led_tool, g_status_led_tool, mode, (char *)NULL);
		_exit(127);
	}
	while (waitpid(pid, NULL, 0) < 0) {
		if (errno != EINTR)
			break;
	}
}

static bool receive_file_to_path(int fd, const char *path, unsigned long long data_len)
{
	char buf[64 * 1024];
	unsigned long long remaining = data_len;
	int out = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
	bool ok = true;

	if (out < 0)
		return false;

	while (remaining > 0) {
		size_t chunk = remaining > sizeof(buf) ? sizeof(buf) : (size_t)remaining;
		if (!recv_all(fd, buf, chunk)) {
			ok = false;
			break;
		}
		size_t written = 0;
		while (written < chunk) {
			ssize_t n = write(out, buf + written, chunk - written);
			if (n < 0) {
				if (errno == EINTR)
					continue;
				ok = false;
				break;
			}
			if (n == 0) {
				ok = false;
				break;
			}
			written += (size_t)n;
		}
		if (!ok)
			break;
		remaining -= chunk;
	}

	if (ok && fsync(out) != 0)
		ok = false;
	if (close(out) != 0)
		ok = false;
	if (!ok)
		unlink(path);
	return ok;
}

static void append_output(char *output, size_t output_size, size_t *used,
			  const char *data, size_t len)
{
	if (output_size == 0 || *used + 1 >= output_size)
		return;

	size_t room = output_size - *used - 1;
	size_t copy_len = len < room ? len : room;
	memcpy(output + *used, data, copy_len);
	*used += copy_len;
	output[*used] = '\0';
}

struct script_progress_state {
	unsigned int percent;
	unsigned long long rootfs_size;
	bool writing_rootfs;
};

static void parse_rootfs_size(const char *data, struct script_progress_state *state)
{
	const char *prefix = "rootfs.ext4 will be streamed directly";
	const char *size_text;
	char *end = NULL;
	unsigned long long value;

	if (!strstr(data, prefix))
		return;

	size_text = strstr(data, "size=");
	if (!size_text)
		return;
	size_text += strlen("size=");
	errno = 0;
	value = strtoull(size_text, &end, 10);
	if (errno == 0 && end != size_text && value > 0)
		state->rootfs_size = value;
}

static unsigned long long parse_latest_byte_count(const char *data)
{
	const char *p = data;
	unsigned long long latest = 0;

	while (*p) {
		char *end = NULL;
		unsigned long long value;

		while (*p && (*p < '0' || *p > '9'))
			++p;
		if (!*p)
			break;
		errno = 0;
		value = strtoull(p, &end, 10);
		if (errno == 0 && end != p) {
			while (*end == ' ' || *end == '\t')
				++end;
			if (strncmp(end, "bytes", strlen("bytes")) == 0)
				latest = value;
			p = end;
		} else {
			++p;
		}
	}

	return latest;
}

static const char *progress_message(const struct script_progress_state *state)
{
	if (state->percent >= 100)
		return "Firmware update complete";
	if (state->percent >= 96)
		return "Finalizing firmware update";
	return "Installing firmware";
}

static void progress_for_log(const char *data, struct script_progress_state *state)
{
	if (strstr(data, "Package MD5 mismatch") || strstr(data, "Unsupported"))
		return;

	parse_rootfs_size(data, state);

	if (strstr(data, "Verifying streamed payload") ||
	    strstr(data, "Verifying streamed payload member"))
		state->percent = state->percent < 58 ? 58 : state->percent;
	if (strstr(data, "This will update E206"))
		state->percent = state->percent < 62 ? 62 : state->percent;
	if (strstr(data, "Writing BOOT.BIN"))
		state->percent = state->percent < 70 ? 70 : state->percent;
	if (strstr(data, "flash_erase") || strstr(data, "Erasing"))
		state->percent = state->percent < 74 ? 74 : state->percent;
	if (strstr(data, "image.ub"))
		state->percent = state->percent < 82 ? 82 : state->percent;
	if (strstr(data, "Writing rootfs.ext4")) {
		state->writing_rootfs = true;
		state->percent = state->percent < 78 ? 78 : state->percent;
	}
	if (state->writing_rootfs && state->rootfs_size > 0) {
		unsigned long long bytes = parse_latest_byte_count(data);
		if (bytes > 0) {
			const unsigned int span = 17;
			unsigned int rootfs_progress =
				bytes >= state->rootfs_size ? span :
				(unsigned int)((bytes * span) / state->rootfs_size);
			unsigned int percent = 78 + rootfs_progress;
			if (percent > 95)
				percent = 95;
			if (state->percent < percent)
				state->percent = percent;
		}
	}
	if (strstr(data, "Rootfs partition was overwritten"))
		state->percent = state->percent < 96 ? 96 : state->percent;
	if (strstr(data, "E206 firmware update complete"))
		state->percent = 100;
}

static bool read_key_value_file(const char *path, const char *key,
				char *value, size_t value_size)
{
	FILE *fp;
	char line[256];
	size_t key_len;

	if (!path || !key || !value || value_size == 0)
		return false;
	value[0] = '\0';
	fp = fopen(path, "r");
	if (!fp)
		return false;

	key_len = strlen(key);
	while (fgets(line, sizeof(line), fp)) {
		char *text = line;
		text[strcspn(text, "\r\n")] = '\0';
		if (strncmp(text, key, key_len) == 0 && text[key_len] == '=') {
			snprintf(value, value_size, "%s", text + key_len + 1);
			fclose(fp);
			return true;
		}
	}

	fclose(fp);
	return false;
}

static int run_update_script(int fd, const char *mode, const char *frm_path,
			     char *output, size_t output_size)
{
	int pipefd[2];
	pid_t pid;
	size_t used = 0;
	int status = 0;
	bool timed_out = false;
	unsigned int idle_timeout_sec =
		env_uint("E206_FW_UPDATE_IDLE_TIMEOUT_SEC",
			 DEFAULT_UPDATE_IDLE_TIMEOUT_SEC, 30U, 3600U);
	unsigned int total_timeout_sec =
		env_uint("E206_FW_UPDATE_TOTAL_TIMEOUT_SEC",
			 DEFAULT_UPDATE_TOTAL_TIMEOUT_SEC, 300U, 7200U);
	struct script_progress_state progress = {
		.percent = 55,
		.rootfs_size = 0,
		.writing_rootfs = false,
	};
	time_t start_time = time(NULL);
	time_t last_activity = start_time;
	time_t last_heartbeat = 0;

	if (output_size > 0)
		output[0] = '\0';
	if (pipe(pipefd) != 0)
		return -1;
	set_status_led("fast");

	pid = fork();
	if (pid < 0) {
		close(pipefd[0]);
		close(pipefd[1]);
		set_status_led("heartbeat");
		return -1;
	}

	if (pid == 0) {
		close(pipefd[0]);
		setsid();
		dup2(pipefd[1], STDOUT_FILENO);
		dup2(pipefd[1], STDERR_FILENO);
		close(pipefd[1]);
		execl(g_update_script, g_update_script, "--file", frm_path, "--yes",
		      "--mode", mode, (char *)NULL);
		fprintf(stderr, "exec %s failed: %s\n", g_update_script, strerror(errno));
		_exit(127);
	}

	close(pipefd[1]);
	send_progress(fd, progress.percent, progress_message(&progress));
	while (true) {
		fd_set rfds;
		struct timeval tv;
		int sel;

		FD_ZERO(&rfds);
		FD_SET(pipefd[0], &rfds);
		tv.tv_sec = 1;
		tv.tv_usec = 0;
		sel = select(pipefd[0] + 1, &rfds, NULL, NULL, &tv);
		if (sel < 0) {
			if (errno == EINTR)
				continue;
			break;
		}

		if (sel > 0 && FD_ISSET(pipefd[0], &rfds)) {
			char buf[4096];
			ssize_t n = read(pipefd[0], buf, sizeof(buf));
			if (n < 0) {
				if (errno == EINTR)
					continue;
				break;
			}
			if (n == 0)
				break;

			last_activity = time(NULL);
			append_output(output, output_size, &used, buf, (size_t)n);
			send_update_data(fd, "LOG", buf, (size_t)n);
			{
				char text[4097];
				size_t text_len = (size_t)n < sizeof(text) - 1 ?
					(size_t)n : sizeof(text) - 1;
				memcpy(text, buf, text_len);
				text[text_len] = '\0';
				progress_for_log(text, &progress);
			}
			send_progress(fd, progress.percent, progress_message(&progress));
			last_heartbeat = time(NULL);
			continue;
		}

		if (time(NULL) - last_heartbeat >= 2) {
			send_progress(fd, progress.percent, progress_message(&progress));
			last_heartbeat = time(NULL);
		}

		if ((unsigned int)(time(NULL) - last_activity) >= idle_timeout_sec) {
			const char *msg = "\nfirmware update timed out waiting for script output\n";
			append_output(output, output_size, &used, msg, strlen(msg));
			send_update_payload(fd, "LOG", msg);
			timed_out = true;
			break;
		}
		if ((unsigned int)(time(NULL) - start_time) >= total_timeout_sec) {
			const char *msg = "\nfirmware update exceeded total timeout\n";
			append_output(output, output_size, &used, msg, strlen(msg));
			send_update_payload(fd, "LOG", msg);
			timed_out = true;
			break;
		}
	}

	if (used + 1 == output_size) {
		const char *truncated = "\n[output truncated]\n";
		const size_t tlen = strlen(truncated);
		if (output_size > tlen + 1) {
			used = output_size - tlen - 1;
			memcpy(output + used, truncated, tlen);
			used += tlen;
		}
	}
	if (output_size > 0)
		output[used] = '\0';
	close(pipefd[0]);

	if (timed_out) {
		signal_update_process(pid, SIGTERM);
		if (!wait_pid_timeout(pid, &status, UPDATE_KILL_GRACE_SEC)) {
			signal_update_process(pid, SIGKILL);
			(void)wait_pid_timeout(pid, &status, UPDATE_KILL_GRACE_SEC);
		}
		set_status_led("heartbeat");
		return -2;
	}

	while (waitpid(pid, &status, 0) < 0) {
		if (errno != EINTR) {
			set_status_led("heartbeat");
			return -1;
		}
	}

	if (WIFEXITED(status))
		status = WEXITSTATUS(status);
	else if (WIFSIGNALED(status))
		status = 128 + WTERMSIG(status);
	else
		status = -1;
	set_status_led("heartbeat");
	return status;
}

static void handle_status(int fd)
{
	char payload[768];
	char rootfs_version[128] = "unknown";
	char rootfs_created_utc[64] = "unknown";

	(void)read_key_value_file("/etc/e206-build-info", "version",
				  rootfs_version, sizeof(rootfs_version));
	(void)read_key_value_file("/etc/e206-build-info", "created_utc",
				  rootfs_created_utc, sizeof(rootfs_created_utc));

	snprintf(payload, sizeof(payload),
		 "format=e206-firmware-update-status-v1\n"
		 "script=%s\n"
		 "script_executable=%s\n"
		 "board_id_tool=%s\n"
		 "board_id_tool_executable=%s\n"
		 "upload_dir=%s\n",
		 g_update_script,
		 access(g_update_script, X_OK) == 0 ? "yes" : "no",
		 g_board_id_tool,
		 access(g_board_id_tool, X_OK) == 0 ? "yes" : "no",
		 g_upload_dir);
	snprintf(payload + strlen(payload), sizeof(payload) - strlen(payload),
		 "rootfs_version=%s\n"
		 "rootfs_created_utc=%s\n",
		 rootfs_version,
		 rootfs_created_utc);
	send_payload(fd, payload);
}

static void handle_get_board_id(int fd)
{
	char command[PATH_MAX + 32];
	FILE *pipe;
	char board_id[128];
	char payload[256];

	if (access(g_board_id_tool, X_OK) != 0) {
		send_err(fd, "board ID tool is not executable");
		return;
	}
	snprintf(command, sizeof(command), "%s", g_board_id_tool);
	pipe = popen(command, "r");
	if (!pipe) {
		send_err(fd, "run board ID tool failed");
		return;
	}
	if (!fgets(board_id, sizeof(board_id), pipe)) {
		(void)pclose(pipe);
		send_err(fd, "read board ID failed");
		return;
	}
	if (pclose(pipe) != 0) {
		send_err(fd, "board ID tool failed");
		return;
	}
	trim(board_id);
	snprintf(payload, sizeof(payload),
		 "format=e206-board-id-v1\n"
		 "dna=%s\n",
		 board_id);
	send_payload(fd, payload);
}

static void handle_update(int fd, const char *line)
{
	char mode[16];
	unsigned int reboot_flag = 0;
	unsigned long long data_len = 0;
	char frm_path[PATH_MAX];
	char output[MAX_UPDATE_OUTPUT];
	int rc;

	if (sscanf(line, "UPDATE %15s %u %llu", mode, &reboot_flag, &data_len) != 3) {
		send_err(fd, "bad UPDATE header");
		return;
	}
	if (!valid_mode(mode)) {
		send_err(fd, "unsupported firmware update mode");
		return;
	}
	if (data_len == 0) {
		send_err(fd, "empty firmware package");
		return;
	}
	if (access(g_update_script, X_OK) != 0) {
		send_err(fd, "firmware update script is not executable");
		return;
	}
	if (reboot_flag != 0)
		send_progress(fd, 0, "Manual reboot required; ignoring reboot flag");
	if (mkdir(g_upload_dir, 0755) != 0 && errno != EEXIST) {
		send_err(fd, "create firmware upload directory failed");
		return;
	}

	snprintf(frm_path, sizeof(frm_path), "%s/e206-firmware-update-%ld-%d.frm",
		 g_upload_dir, (long)time(NULL), getpid());
	if (!receive_file_to_path(fd, frm_path, data_len)) {
		send_err(fd, "receive firmware package failed");
		return;
	}
	send_progress(fd, 50, "Firmware package uploaded");

	rc = run_update_script(fd, mode, frm_path, output, sizeof(output));
	unlink(frm_path);
	set_status_led("heartbeat");
	if (rc != 0) {
		char msg[MAX_UPDATE_OUTPUT + 64];
		snprintf(msg, sizeof(msg), "firmware update failed rc=%d\n%s", rc, output);
		send_update_payload(fd, "FAIL", msg);
		return;
	}
	send_progress(fd, 100, "Firmware update complete; restart device manually");
	send_update_payload(fd, "DONE", output[0] ? output : "E206 firmware update complete.\n");
}

static void handle_get_network(int fd)
{
	int in = open(g_network_config, O_RDONLY);
	char buf[MAX_NETWORK_CONFIG];
	ssize_t n;

	if (in < 0) {
		if (errno == ENOENT) {
			send_payload(fd, "");
		} else {
			send_err(fd, "open network config failed");
		}
		return;
	}

	n = read(in, buf, sizeof(buf));
	close(in);
	if (n < 0) {
		send_err(fd, "read network config failed");
		return;
	}
	if ((size_t)n == sizeof(buf)) {
		send_err(fd, "network config is too large");
		return;
	}
	send_data_payload(fd, buf, (size_t)n);
}

static void handle_set_network(int fd, const char *line)
{
	unsigned long long data_len = 0;

	if (sscanf(line, "SET_NETWORK %llu", &data_len) != 1) {
		send_err(fd, "bad SET_NETWORK header");
		return;
	}
	if (data_len == 0 || data_len > MAX_NETWORK_CONFIG) {
		send_err(fd, "invalid network config size");
		return;
	}
	if (!receive_bytes_to_path(fd, g_network_config, data_len)) {
		send_err(fd, "write network config failed");
		return;
	}
	send_payload(fd, "network_config_written=1\nreboot_required=1\n");
}

static void handle_get_uoe_netcfg(int fd)
{
	struct uoe_net_config config;

	if (uoe_load_config(&config) != 0)
		uoe_config_default(&config);
	send_uoe_config_payload(fd, &config);
}

static void handle_set_uoe_ip(int fd, const char *line)
{
	char ip_text[64];
	uint32_t ip;
	struct uoe_net_config config;

	if (sscanf(line, "%*s %63s", ip_text) != 1) {
		send_err(fd, "bad set IP command");
		return;
	}
	if (!parse_uoe_ip(ip_text, &ip)) {
		send_err(fd, "invalid IP address");
		return;
	}

	if (uoe_load_config(&config) != 0)
		uoe_config_default(&config);
	config.ip = ip;
	config.persisted = true;
	if (uoe_save_config(&config) != 0) {
		send_err(fd, "write uoe-netcfg failed");
		return;
	}
	send_uoe_config_payload(fd, &config);
}

static void handle_set_uoe_mac(int fd, const char *line)
{
	char mac_text[64];
	uint64_t mac;
	struct uoe_net_config config;

	if (sscanf(line, "%*s %63s", mac_text) != 1) {
		send_err(fd, "bad set MAC command");
		return;
	}
	if (!parse_uoe_mac(mac_text, &mac)) {
		send_err(fd, "invalid MAC address");
		return;
	}

	if (uoe_load_config(&config) != 0)
		uoe_config_default(&config);
	config.mac = mac;
	config.persisted = true;
	if (uoe_save_config(&config) != 0) {
		send_err(fd, "write uoe-netcfg failed");
		return;
	}
	send_uoe_config_payload(fd, &config);
}

static void handle_client(int fd)
{
	char line[MAX_LINE];

	if (!recv_line(fd, line, sizeof(line))) {
		send_err(fd, "read command failed");
		return;
	}

	if (strcmp(line, "STATUS") == 0)
		handle_status(fd);
	else if (strcmp(line, "GET_BOARD_ID") == 0)
		handle_get_board_id(fd);
	else if (strncmp(line, "UPDATE ", 7) == 0)
		handle_update(fd, line);
	else if (strcmp(line, "GET_NETWORK") == 0)
		handle_get_network(fd);
	else if (strncmp(line, "SET_NETWORK ", 12) == 0)
		handle_set_network(fd, line);
	else if (strcmp(line, "GET_UOE_NETCFG") == 0)
		handle_get_uoe_netcfg(fd);
	else if (strncmp(line, "SET_UOE_IP ", 11) == 0 ||
		 strncmp(line, "SET_IP_ADDR ", 12) == 0)
		handle_set_uoe_ip(fd, line);
	else if (strncmp(line, "SET_UOE_MAC ", 12) == 0 ||
		 strncmp(line, "SET_MAC_ADDR ", 13) == 0)
		handle_set_uoe_mac(fd, line);
	else
		send_err(fd, "unknown command");
}

static int run_server(void)
{
	const int server_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (server_fd < 0) {
		perror("firmware update socket");
		return 1;
	}

	const int yes = 1;
	if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) != 0) {
		perror("firmware update setsockopt");
		close(server_fd);
		return 1;
	}

	struct sockaddr_in addr;
	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_ANY);
	addr.sin_port = htons((uint16_t)g_port);

	if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
		perror("firmware update bind");
		close(server_fd);
		return 1;
	}
	if (listen(server_fd, 2) != 0) {
		perror("firmware update listen");
		close(server_fd);
		return 1;
	}

	printf("E206 firmware update TCP service listening on port %d\n", g_port);
	fflush(stdout);

	while (true) {
		struct sockaddr_in peer;
		socklen_t peer_len = sizeof(peer);
		const int client_fd = accept(server_fd, (struct sockaddr *)&peer, &peer_len);
		if (client_fd < 0) {
			if (errno == EINTR)
				continue;
			perror("firmware update accept");
			break;
		}
		handle_client(client_fd);
		close(client_fd);
	}

	close(server_fd);
	return 0;
}

static void usage(const char *prog)
{
	printf("Usage: %s [-p port] [-s update-script] [-b board-id-tool] [-d upload-dir] [-n network-config]\n", prog);
}

int main(int argc, char **argv)
{
	int opt;

	signal(SIGPIPE, SIG_IGN);

	while ((opt = getopt(argc, argv, "p:s:b:d:n:h")) != -1) {
		switch (opt) {
		case 'p':
			g_port = atoi(optarg);
			if (g_port <= 0 || g_port > 65535) {
				fprintf(stderr, "invalid port: %s\n", optarg);
				return 2;
			}
			break;
		case 's':
			g_update_script = optarg;
			break;
		case 'b':
			g_board_id_tool = optarg;
			break;
		case 'd':
			g_upload_dir = optarg;
			break;
		case 'n':
			g_network_config = optarg;
			break;
		case 'h':
			usage(argv[0]);
			return 0;
		default:
			usage(argv[0]);
			return 2;
		}
	}

	return run_server();
}
