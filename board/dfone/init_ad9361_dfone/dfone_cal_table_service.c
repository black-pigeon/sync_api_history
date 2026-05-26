#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#include "dfone_cal_table_service.h"

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

enum {
	k_cal_table_io_chunk = 4096,
	k_cal_table_max_line = 256,
	k_cal_table_backlog = 4,
};

static const char k_cal_table_allowed_prefix[] = "/etc/dfone/calibration/";
static volatile sig_atomic_t *g_keep_running;
static int g_service_port = DFONE_CAL_TABLE_SERVICE_PORT;
static dfone_cal_table_service_updated_cb g_updated_cb;
static void *g_updated_ctx;

static bool cal_table_send_all(int fd, const void *data, size_t size)
{
	const char *ptr = (const char *)data;
	size_t sent = 0;

	while (sent < size) {
		const ssize_t n = send(fd, ptr + sent, size - sent, 0);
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

static bool cal_table_recv_all(int fd, void *data, size_t size)
{
	char *ptr = (char *)data;
	size_t received = 0;

	while (received < size) {
		const ssize_t n = recv(fd, ptr + received, size - received, 0);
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

static bool cal_table_write_all_fd(int fd, const void *data, size_t size)
{
	const char *ptr = (const char *)data;
	size_t written = 0;

	while (written < size) {
		const ssize_t n = write(fd, ptr + written, size - written);
		if (n < 0) {
			if (errno == EINTR)
				continue;
			return false;
		}
		written += (size_t)n;
	}
	return true;
}

static bool cal_table_recv_line(int fd, char *line, size_t line_size)
{
	size_t used = 0;

	if (line_size == 0)
		return false;

	while (used + 1 < line_size) {
		char ch = '\0';
		const ssize_t n = recv(fd, &ch, 1, 0);
		if (n < 0) {
			if (errno == EINTR)
				continue;
			return false;
		}
		if (n == 0)
			return false;
		if (ch == '\n') {
			line[used] = '\0';
			return true;
		}
		if (ch != '\r')
			line[used++] = ch;
	}

	line[used] = '\0';
	return false;
}

static void cal_table_send_err(int fd, const char *msg)
{
	char line[256];
	snprintf(line, sizeof(line), "ERR %s\n", msg);
	(void)cal_table_send_all(fd, line, strlen(line));
}

static bool cal_table_ensure_dir(const char *path)
{
	if (mkdir(path, 0755) == 0)
		return true;
	return errno == EEXIST;
}

static bool cal_table_ensure_dirs(void)
{
	return cal_table_ensure_dir("/etc/dfone") &&
	       cal_table_ensure_dir("/etc/dfone/calibration") &&
	       cal_table_ensure_dir("/etc/dfone/calibration/backup");
}

static bool cal_table_path_is_allowed(const char *path)
{
	const size_t prefix_len = strlen(k_cal_table_allowed_prefix);
	const size_t path_len = strlen(path);

	if (path_len <= prefix_len || path_len >= PATH_MAX - 16)
		return false;
	if (strncmp(path, k_cal_table_allowed_prefix, prefix_len) != 0)
		return false;
	if (strstr(path + prefix_len, "..") != NULL)
		return false;
	if (strchr(path + prefix_len, '/') != NULL)
		return false;
	return true;
}

static const char *cal_table_base_name(const char *path)
{
	const char *slash = strrchr(path, '/');
	return slash ? slash + 1 : path;
}

static bool cal_table_copy_file(const char *src, const char *dst)
{
	int in_fd = open(src, O_RDONLY);
	if (in_fd < 0)
		return false;

	int out_fd = open(dst, O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (out_fd < 0) {
		close(in_fd);
		return false;
	}

	bool ok = true;
	char buffer[k_cal_table_io_chunk];
	while (ok) {
		const ssize_t n = read(in_fd, buffer, sizeof(buffer));
		if (n < 0) {
			if (errno == EINTR)
				continue;
			ok = false;
			break;
		}
		if (n == 0)
			break;
		ok = cal_table_write_all_fd(out_fd, buffer, (size_t)n);
	}

	if (ok && fsync(out_fd) != 0)
		ok = false;
	if (close(out_fd) != 0)
		ok = false;
	close(in_fd);
	return ok;
}

static bool cal_table_backup_existing_file(const char *path,
					   char *backup_path,
					   size_t backup_path_size)
{
	struct stat st;
	if (backup_path && backup_path_size > 0)
		backup_path[0] = '\0';

	if (stat(path, &st) != 0)
		return errno == ENOENT;
	if (!S_ISREG(st.st_mode))
		return false;

	time_t now = time(NULL);
	struct tm tm_buf;
	if (localtime_r(&now, &tm_buf) == NULL)
		return false;

	char stamp[32];
	if (strftime(stamp, sizeof(stamp), "%Y%m%d_%H%M%S", &tm_buf) == 0)
		return false;

	if (!backup_path || backup_path_size == 0)
		return false;

	for (unsigned int attempt = 0; attempt < 100; ++attempt) {
		const int n = attempt == 0
				      ? snprintf(backup_path,
						 backup_path_size,
						 "/etc/dfone/calibration/backup/%s.%s.bak",
						 cal_table_base_name(path),
						 stamp)
				      : snprintf(backup_path,
						 backup_path_size,
						 "/etc/dfone/calibration/backup/%s.%s.%u.bak",
						 cal_table_base_name(path),
						 stamp,
						 attempt);
		if (n < 0 || (size_t)n >= backup_path_size)
			return false;
		if (stat(backup_path, &st) != 0) {
			if (errno == ENOENT)
				return cal_table_copy_file(path, backup_path);
			return false;
		}
	}

	return false;
}

static bool cal_table_receive_to_file(int client_fd, const char *path, uint64_t size)
{
	char tmp_path[PATH_MAX];
	snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", path);

	int out_fd = open(tmp_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (out_fd < 0)
		return false;

	bool ok = true;
	uint64_t remaining = size;
	char buffer[k_cal_table_io_chunk];
	while (ok && remaining > 0) {
		const size_t chunk = remaining < sizeof(buffer) ? (size_t)remaining : sizeof(buffer);
		if (!cal_table_recv_all(client_fd, buffer, chunk)) {
			ok = false;
			break;
		}

		ok = cal_table_write_all_fd(out_fd, buffer, chunk);
		remaining -= chunk;
	}

	if (ok && fsync(out_fd) != 0)
		ok = false;
	if (close(out_fd) != 0)
		ok = false;
	if (!ok) {
		unlink(tmp_path);
		return false;
	}
	char backup_path[PATH_MAX];
	if (!cal_table_backup_existing_file(path, backup_path, sizeof(backup_path))) {
		unlink(tmp_path);
		return false;
	}
	if (backup_path[0] != '\0') {
		printf("[DFONE][CAL_TABLE] backup created old=%s backup=%s\r\n",
		       path,
		       backup_path);
		fflush(stdout);
	}
	if (rename(tmp_path, path) != 0) {
		unlink(tmp_path);
		return false;
	}
	sync();
	return true;
}

static bool cal_table_send_file(int client_fd, const char *path)
{
	struct stat st;
	if (stat(path, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size < 0)
		return false;

	int in_fd = open(path, O_RDONLY);
	if (in_fd < 0)
		return false;

	char header[64];
	snprintf(header, sizeof(header), "OK %llu\n", (unsigned long long)st.st_size);
	bool ok = cal_table_send_all(client_fd, header, strlen(header));

	char buffer[k_cal_table_io_chunk];
	while (ok) {
		const ssize_t n = read(in_fd, buffer, sizeof(buffer));
		if (n < 0) {
			if (errno == EINTR)
				continue;
			ok = false;
			break;
		}
		if (n == 0)
			break;
		ok = cal_table_send_all(client_fd, buffer, (size_t)n);
	}

	close(in_fd);
	return ok;
}

static bool cal_table_recv_path(int client_fd, uint64_t path_len, char *path, size_t path_size)
{
	if (path_len == 0 || path_len >= path_size)
		return false;
	if (!cal_table_recv_all(client_fd, path, (size_t)path_len))
		return false;
	path[path_len] = '\0';
	return cal_table_path_is_allowed(path);
}

static void cal_table_handle_put(int client_fd, const char *line)
{
	unsigned long long path_len = 0;
	unsigned long long data_len = 0;
	if (sscanf(line, "PUT %llu %llu", &path_len, &data_len) != 2) {
		cal_table_send_err(client_fd, "bad PUT header");
		return;
	}

	char path[PATH_MAX];
	if (!cal_table_recv_path(client_fd, path_len, path, sizeof(path))) {
		cal_table_send_err(client_fd, "path is not allowed");
		return;
	}
	if (!cal_table_ensure_dirs()) {
		cal_table_send_err(client_fd, "create calibration directory failed");
		return;
	}
	if (!cal_table_receive_to_file(client_fd, path, data_len)) {
		cal_table_send_err(client_fd, "write calibration table failed");
		return;
	}
	if (g_updated_cb)
		g_updated_cb(path, g_updated_ctx);
	(void)cal_table_send_all(client_fd, "OK\n", 3);
}

static void cal_table_handle_get(int client_fd, const char *line)
{
	unsigned long long path_len = 0;
	if (sscanf(line, "GET %llu", &path_len) != 1) {
		printf("[DFONE][CAL_TABLE] GET rejected: bad header '%s'\r\n", line);
		fflush(stdout);
		cal_table_send_err(client_fd, "bad GET header");
		return;
	}

	char path[PATH_MAX];
	if (!cal_table_recv_path(client_fd, path_len, path, sizeof(path))) {
		printf("[DFONE][CAL_TABLE] GET rejected: path is not allowed\r\n");
		fflush(stdout);
		cal_table_send_err(client_fd, "path is not allowed");
		return;
	}

	struct stat st;
	const bool stat_ok = stat(path, &st) == 0 && S_ISREG(st.st_mode) && st.st_size >= 0;
	printf("[DFONE][CAL_TABLE] GET request path=%s%s%llu%s\r\n",
	       path,
	       stat_ok ? " size=" : "",
	       stat_ok ? (unsigned long long)st.st_size : 0ULL,
	       stat_ok ? " bytes" : "");
	fflush(stdout);

	if (cal_table_send_file(client_fd, path)) {
		printf("[DFONE][CAL_TABLE] GET OK path=%s%s%llu%s\r\n",
		       path,
		       stat_ok ? " sent=" : "",
		       stat_ok ? (unsigned long long)st.st_size : 0ULL,
		       stat_ok ? " bytes" : "");
		fflush(stdout);
	} else {
		printf("[DFONE][CAL_TABLE] GET failed path=%s\r\n", path);
		fflush(stdout);
		cal_table_send_err(client_fd, "read calibration table failed");
	}
}

static void cal_table_handle_client(int client_fd)
{
	char line[k_cal_table_max_line];
	if (!cal_table_recv_line(client_fd, line, sizeof(line))) {
		cal_table_send_err(client_fd, "read command failed");
		return;
	}

	if (strncmp(line, "PUT ", 4) == 0) {
		cal_table_handle_put(client_fd, line);
	} else if (strncmp(line, "GET ", 4) == 0) {
		cal_table_handle_get(client_fd, line);
	} else {
		cal_table_send_err(client_fd, "unknown command");
	}
}

static void *cal_table_server_thread(void *arg)
{
	(void)arg;

	const int server_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (server_fd < 0) {
		perror("cal table socket");
		return NULL;
	}

	const int yes = 1;
	if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) != 0) {
		perror("cal table setsockopt");
		close(server_fd);
		return NULL;
	}

	struct sockaddr_in addr;
	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_ANY);
	addr.sin_port = htons((uint16_t)g_service_port);

	if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
		perror("cal table bind");
		close(server_fd);
		return NULL;
	}
	if (listen(server_fd, k_cal_table_backlog) != 0) {
		perror("cal table listen");
		close(server_fd);
		return NULL;
	}

	printf("DFONE calibration table TCP service listening on port %d\r\n", g_service_port);
	while (!g_keep_running || *g_keep_running) {
		struct sockaddr_in peer;
		socklen_t peer_len = sizeof(peer);
		const int client_fd = accept(server_fd, (struct sockaddr *)&peer, &peer_len);
		if (client_fd < 0) {
			if (errno == EINTR)
				continue;
			perror("cal table accept");
			break;
		}
		cal_table_handle_client(client_fd);
		close(client_fd);
	}

	close(server_fd);
	return NULL;
}

int dfone_cal_table_service_start(volatile sig_atomic_t *keep_running,
				  int port,
				  dfone_cal_table_service_updated_cb updated_cb,
				  void *updated_ctx)
{
	pthread_t thread;

	g_keep_running = keep_running;
	g_service_port = port > 0 ? port : DFONE_CAL_TABLE_SERVICE_PORT;
	g_updated_cb = updated_cb;
	g_updated_ctx = updated_ctx;

	if (pthread_create(&thread, NULL, cal_table_server_thread, NULL) != 0)
		return -1;

	pthread_detach(thread);
	return 0;
}
