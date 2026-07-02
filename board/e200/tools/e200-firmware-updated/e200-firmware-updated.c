#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/reboot.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

#define DEFAULT_PORT 49312
#define DEFAULT_UPDATE_SCRIPT "/usr/sbin/e200-fw-update"
#define DEFAULT_BOARD_ID_TOOL "/usr/sbin/e200_get_dna"
#define DEFAULT_STATUS_LED_TOOL "/usr/sbin/e200-status-led"
#define DEFAULT_UPLOAD_DIR "/tmp/e200-fw-update"
#define DEFAULT_NETWORK_CONFIG "/tmp/e200-network.conf"
#define MAX_LINE 256
#define MAX_UPDATE_OUTPUT (128U * 1024U)
#define MAX_NETWORK_CONFIG (8U * 1024U)

static int g_port = DEFAULT_PORT;
static const char *g_update_script = DEFAULT_UPDATE_SCRIPT;
static const char *g_board_id_tool = DEFAULT_BOARD_ID_TOOL;
static const char *g_status_led_tool = DEFAULT_STATUS_LED_TOOL;
static const char *g_upload_dir = DEFAULT_UPLOAD_DIR;
static const char *g_network_config = DEFAULT_NETWORK_CONFIG;

static bool receive_file_to_path(int fd, const char *path, unsigned long long data_len);

static bool send_all(int fd, const void *data, size_t size)
{
	const char *ptr = (const char *)data;
	size_t sent = 0;

	while (sent < size) {
		ssize_t n = send(fd, ptr + sent, size - sent, 0);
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

static void send_progress(int fd, unsigned int percent, const char *message)
{
	char line[256];

	if (percent > 100)
		percent = 100;
	snprintf(line, sizeof(line), "PROGRESS %u %s\n", percent,
		 message ? message : "");
	(void)send_all(fd, line, strlen(line));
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

static bool receive_file_to_path(int fd, const char *path, unsigned long long data_len)
{
	int out_fd = -1;
	char buf[64 * 1024];
	unsigned long long remaining = data_len;
	bool ok = true;

	if (!path || !ensure_parent_dir(path))
		return false;

	out_fd = open(path, O_CREAT | O_TRUNC | O_WRONLY, 0600);
	if (out_fd < 0)
		return false;

	while (remaining > 0) {
		size_t chunk = remaining < sizeof(buf) ? (size_t)remaining : sizeof(buf);
		ssize_t n = recv(fd, buf, chunk, 0);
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
		size_t written = 0;
		while (written < (size_t)n) {
			ssize_t nw = write(out_fd, buf + written, (size_t)n - written);
			if (nw < 0) {
				if (errno == EINTR)
					continue;
				ok = false;
				break;
			}
			if (nw == 0) {
				ok = false;
				break;
			}
			written += (size_t)nw;
		}
		if (!ok)
			break;
		remaining -= (unsigned long long)n;
	}

	if (ok && fsync(out_fd) != 0)
		ok = false;
	if (close(out_fd) != 0)
		ok = false;
	if (!ok)
		unlink(path);
	return ok;
}

static bool valid_mode(const char *mode)
{
	return strcmp(mode, "sd") == 0;
}

static void set_status_led(const char *mode)
{
	pid_t pid;

	if (mode == NULL || access(g_status_led_tool, X_OK) != 0)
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

static const char *unsupported_mode_message(const char *mode)
{
	if (strcmp(mode, "qspi") == 0)
		return "E200 does not support QSPI firmware updates; use SD update for E200. "
		       "QSPI is intentionally disabled to keep the PlutoSDR-compatible flash image.";
	return "unsupported firmware update mode";
}

static void append_output(char *output, size_t output_size, size_t *used,
			  const char *data, size_t len)
{
	size_t room;
	size_t copy_len;

	if (output_size == 0 || *used + 1 >= output_size)
		return;

	room = output_size - *used - 1;
	copy_len = len < room ? len : room;
	memcpy(output + *used, data, copy_len);
	*used += copy_len;
	output[*used] = '\0';
}

struct script_progress_state {
	unsigned int percent;
};

static const char *progress_message(const struct script_progress_state *state)
{
	(void)state;
	return "Installing firmware";
}

static void progress_for_log(const char *data, struct script_progress_state *state)
{
	if (strstr(data, "Package MD5 mismatch") || strstr(data, "Unsupported"))
		return;

	if (strstr(data, "Verifying streamed payload complete"))
		state->percent = state->percent < 58 ? 58 : state->percent;
	if (strstr(data, "This will update E200 SD BOOT partition"))
		state->percent = state->percent < 62 ? 62 : state->percent;
	if (strstr(data, "Mounting "))
		state->percent = state->percent < 64 ? 64 : state->percent;
	if (strstr(data, "Writing BOOT.BIN"))
		state->percent = state->percent < 70 ? 70 : state->percent;
	if (strstr(data, "Writing uEnv.txt"))
		state->percent = state->percent < 74 ? 74 : state->percent;
	if (strstr(data, "Writing zImage"))
		state->percent = state->percent < 80 ? 80 : state->percent;
	if (strstr(data, "Writing devicetree.dtb"))
		state->percent = state->percent < 86 ? 86 : state->percent;
	if (strstr(data, "Writing rootfs.cpio.gz"))
		state->percent = state->percent < 92 ? 92 : state->percent;
	if (strstr(data, "Unmounting "))
		state->percent = state->percent < 96 ? 96 : state->percent;
	if (strstr(data, "E200 firmware update complete"))
		state->percent = 100;
}

static void schedule_reboot(void)
{
	pid_t pid = fork();

	if (pid < 0)
		return;
	if (pid == 0) {
		setsid();
		sleep(3);
		sync();
		reboot(RB_AUTOBOOT);
		execl("/sbin/reboot", "reboot", "-f", (char *)NULL);
		execl("/bin/reboot", "reboot", "-f", (char *)NULL);
		_exit(127);
	}
}

static int run_update_script(int fd, const char *mode, const char *frm_path,
			     char *output, size_t output_size)
{
	int pipefd[2];
	pid_t pid;
	int status = 0;
	size_t used = 0;
	struct script_progress_state progress = {
		.percent = 55,
	};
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
		dup2(pipefd[1], STDOUT_FILENO);
		dup2(pipefd[1], STDERR_FILENO);
		close(pipefd[0]);
		close(pipefd[1]);
		execl(g_update_script, g_update_script, "--file", frm_path, "--mode", mode, "--yes", (char *)NULL);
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
			ssize_t nread = read(pipefd[0], buf, sizeof(buf));
			if (nread < 0) {
				if (errno == EINTR)
					continue;
				break;
			}
			if (nread == 0)
				break;

			append_output(output, output_size, &used, buf, (size_t)nread);
			send_update_data(fd, "LOG", buf, (size_t)nread);
			{
				char text[4097];
				size_t text_len = (size_t)nread < sizeof(text) - 1 ?
					(size_t)nread : sizeof(text) - 1;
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
	while (waitpid(pid, &status, 0) < 0) {
		if (errno != EINTR) {
			set_status_led("heartbeat");
			return -1;
		}
	}
	set_status_led("heartbeat");
	if (WIFEXITED(status))
		return WEXITSTATUS(status);
	if (WIFSIGNALED(status))
		return 128 + WTERMSIG(status);
	return -1;
}

static int handle_update(int fd, const char *mode, unsigned long long data_len, bool reboot_after)
{
	char frm_path[PATH_MAX];
	char output[MAX_UPDATE_OUTPUT];
	int rc;

	if (!valid_mode(mode)) {
		send_err(fd, unsupported_mode_message(mode));
		return -1;
	}
	if (data_len == 0) {
		send_err(fd, "empty firmware package");
		return -1;
	}
	if (access(g_update_script, X_OK) != 0) {
		send_err(fd, "firmware update script is not executable");
		return -1;
	}
	if (mkdir(g_upload_dir, 0755) != 0 && errno != EEXIST) {
		send_err(fd, "create firmware upload directory failed");
		return -1;
	}

	snprintf(frm_path, sizeof(frm_path), "%s/e200-firmware-update-%ld.frm", g_upload_dir, (long)getpid());
	if (!receive_file_to_path(fd, frm_path, data_len)) {
		send_err(fd, "receive firmware package failed");
		return -1;
	}
	send_progress(fd, 50, "Firmware package uploaded");

	rc = run_update_script(fd, mode, frm_path, output, sizeof(output));
	unlink(frm_path);
	if (rc != 0) {
		char msg[MAX_UPDATE_OUTPUT + 64];
		snprintf(msg, sizeof(msg), "firmware update failed rc=%d\n%s", rc, output);
		send_update_payload(fd, "FAIL", msg);
		return -1;
	}

	send_progress(fd, reboot_after ? 100 : 100,
		      reboot_after ? "Firmware update complete, rebooting" : "Firmware update complete");
	send_update_payload(fd, "DONE", output[0] ? output : "E200 firmware update complete.\n");
	if (reboot_after)
		schedule_reboot();
	return 0;
}

static void handle_status(int fd)
{
	char payload[512];

	snprintf(payload, sizeof(payload),
		 "format=e200-firmware-update-status-v1\n"
		 "supported_modes=sd\n"
		 "qspi_supported=no\n"
		 "qspi_message=E200 QSPI firmware update is disabled; use SD update.\n"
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
	send_payload(fd, payload);
}

static int handle_connection(int fd)
{
	char line[MAX_LINE];
	char mode[16];
	unsigned long long first_num = 0;
	unsigned long long second_num = 0;

	if (!recv_line(fd, line, sizeof(line)))
		return -1;

	if (strncmp(line, "HELLO", 5) == 0) {
		snprintf(line, sizeof(line), "E200 firmware update service ready\n");
		send_payload(fd, line);
		return 0;
	}

	if (strcmp(line, "STATUS") == 0) {
		handle_status(fd);
		return 0;
	}

	if (sscanf(line, "UPDATE %15s %llu %llu", mode, &first_num, &second_num) == 3) {
		if (first_num <= 1)
			return handle_update(fd, mode, second_num, first_num != 0);
		return handle_update(fd, mode, first_num, second_num != 0);
	}

	send_err(fd, "invalid command");
	return -1;
}

int main(int argc, char *argv[])
{
	int listen_fd = -1;
	struct sockaddr_in addr;
	int opt;

	while ((opt = getopt(argc, argv, "p:s:d:n:")) != -1) {
		switch (opt) {
		case 'p':
			g_port = atoi(optarg);
			break;
		case 's':
			g_update_script = optarg;
			break;
		case 'd':
			g_upload_dir = optarg;
			break;
		case 'n':
			g_network_config = optarg;
			break;
		default:
			fprintf(stderr, "Usage: %s [-p port] [-s script] [-d upload_dir] [-n network_config]\n", argv[0]);
			return 1;
		}
	}

	listen_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (listen_fd < 0)
		return 1;

	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_ANY);
	addr.sin_port = htons((uint16_t)g_port);
	if (bind(listen_fd, (struct sockaddr *)&addr, sizeof(addr)) != 0)
		return 1;
	if (listen(listen_fd, 4) != 0)
		return 1;

	printf("E200 firmware update TCP service listening on port %d\n", g_port);
	for (;;) {
		int client_fd = accept(listen_fd, NULL, NULL);
		if (client_fd < 0)
			continue;
		(void)handle_connection(client_fd);
		close(client_fd);
	}
}
