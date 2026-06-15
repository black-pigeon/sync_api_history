/*
 * t510_ai_factoryd.c
 *
 * Internal T510-AI factory authorization TCP service.
 *
 * Protocol:
 *   STATUS
 *   GET_KEY_MATERIAL
 *   CHECK_AUTH [eeprom_path]
 *   SHOW_AUTH [eeprom_path]
 *   WRITE_AUTH <size> [eeprom_path]
 *
 * Response:
 *   OK <size>\n<payload>
 *   FAIL <size>\n<payload>
 *   ERR <message>\n
 */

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
#define DEFAULT_AUTH_TOOL "/usr/bin/t510-ai-auth"
#define MAX_LINE 512
#define MAX_RESPONSE (64U * 1024U)
#define MAX_AUTH_BYTES 4096U

static int g_port = DEFAULT_PORT;
static const char *g_auth_tool = DEFAULT_AUTH_TOOL;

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

static void send_data(int fd, const char *tag, const char *payload, size_t len)
{
	char header[64];

	snprintf(header, sizeof(header), "%s %zu\n", tag, len);
	(void)send_all(fd, header, strlen(header));
	if (len > 0)
		(void)send_all(fd, payload, len);
}

static void send_text(int fd, const char *tag, const char *payload)
{
	send_data(fd, tag, payload ? payload : "", payload ? strlen(payload) : 0);
}

static bool read_payload_to_file(int fd, const char *path, size_t data_len)
{
	char buffer[512];
	size_t remaining = data_len;
	int out = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0600);

	if (out < 0)
		return false;

	while (remaining > 0) {
		size_t chunk = remaining < sizeof(buffer) ? remaining : sizeof(buffer);
		if (!recv_all(fd, buffer, chunk)) {
			close(out);
			return false;
		}
		if (write(out, buffer, chunk) != (ssize_t)chunk) {
			close(out);
			return false;
		}
		remaining -= chunk;
	}

	if (close(out) != 0)
		return false;
	return true;
}

static int run_process_capture(char *const argv[], char *output, size_t output_size)
{
	int pipefd[2];
	pid_t pid;
	int status = 127;
	size_t used = 0;

	if (output_size > 0)
		output[0] = '\0';

	if (pipe(pipefd) != 0)
		return 127;

	pid = fork();
	if (pid < 0) {
		close(pipefd[0]);
		close(pipefd[1]);
		return 127;
	}

	if (pid == 0) {
		close(pipefd[0]);
		dup2(pipefd[1], STDOUT_FILENO);
		dup2(pipefd[1], STDERR_FILENO);
		close(pipefd[1]);
		execv(argv[0], argv);
		perror("execv");
		_exit(127);
	}

	close(pipefd[1]);
	while (true) {
		char buf[512];
		ssize_t n = read(pipefd[0], buf, sizeof(buf));
		if (n < 0) {
			if (errno == EINTR)
				continue;
			break;
		}
		if (n == 0)
			break;
		if (output_size > 0 && used + 1 < output_size) {
			size_t copy = (size_t)n;
			if (copy > output_size - used - 1)
				copy = output_size - used - 1;
			memcpy(output + used, buf, copy);
			used += copy;
			output[used] = '\0';
		}
	}
	close(pipefd[0]);

	while (waitpid(pid, &status, 0) < 0) {
		if (errno == EINTR)
			continue;
		return 127;
	}

	if (WIFEXITED(status))
		return WEXITSTATUS(status);
	return 128;
}

static int run_auth(const char *arg1,
		    const char *arg2,
		    const char *eeprom,
		    char *output,
		    size_t output_size)
{
	char *argv[8];
	int argc = 0;

	argv[argc++] = (char *)g_auth_tool;
	argv[argc++] = (char *)arg1;
	if (arg2)
		argv[argc++] = (char *)arg2;
	if (eeprom && eeprom[0] != '\0') {
		argv[argc++] = (char *)"--eeprom";
		argv[argc++] = (char *)eeprom;
	}
	argv[argc] = NULL;

	return run_process_capture(argv, output, output_size);
}

static void handle_status(int fd)
{
	char payload[512];
	snprintf(payload,
		 sizeof(payload),
		 "format=t510-ai-factory-status-v1\n"
		 "service=t510-ai-factoryd\n"
		 "port=%d\n"
		 "auth_tool=%s\n",
		 g_port,
		 g_auth_tool);
	send_text(fd, "OK", payload);
}

static void handle_auth_command(int fd, const char *arg, const char *eeprom)
{
	char output[MAX_RESPONSE];
	int rc = run_auth(arg, NULL, eeprom, output, sizeof(output));

	if (rc == 0)
		send_text(fd, "OK", output);
	else
		send_text(fd, "FAIL", output[0] ? output : "t510-ai-auth failed\n");
}

static void handle_write_auth(int fd, const char *line)
{
	unsigned long long data_len = 0;
	const char *p = line + strlen("WRITE_AUTH");
	char eeprom[PATH_MAX] = "";
	char tmp_path[PATH_MAX];
	char output[MAX_RESPONSE];
	int rc;

	while (*p == ' ' || *p == '\t')
		p++;
	if (sscanf(p, "%llu", &data_len) != 1) {
		send_err(fd, "bad WRITE_AUTH header");
		return;
	}
	while (*p >= '0' && *p <= '9')
		p++;
	while (*p == ' ' || *p == '\t')
		p++;
	if (*p != '\0') {
		if (strlen(p) >= sizeof(eeprom)) {
			send_err(fd, "EEPROM path is too long");
			return;
		}
		strcpy(eeprom, p);
	}
	if (data_len == 0 || data_len > MAX_AUTH_BYTES) {
		send_err(fd, "invalid authorization record size");
		return;
	}

	snprintf(tmp_path,
		 sizeof(tmp_path),
		 "/tmp/t510-ai-auth-%ld-%d.txt",
		 (long)time(NULL),
		 getpid());
	if (!read_payload_to_file(fd, tmp_path, (size_t)data_len)) {
		unlink(tmp_path);
		send_err(fd, "receive authorization record failed");
		return;
	}

	rc = run_auth("--write", tmp_path, eeprom, output, sizeof(output));
	unlink(tmp_path);
	if (rc == 0)
		send_text(fd, "OK", output);
	else
		send_text(fd, "FAIL", output[0] ? output : "t510-ai-auth --write failed\n");
}

static void handle_client(int fd)
{
	char line[MAX_LINE];
	char *eeprom = NULL;

	if (!recv_line(fd, line, sizeof(line))) {
		send_err(fd, "read command failed");
		return;
	}

	if (strcmp(line, "STATUS") == 0) {
		handle_status(fd);
	} else if (strcmp(line, "GET_KEY_MATERIAL") == 0 || strcmp(line, "GET_BOARD_KEY") == 0) {
		handle_auth_command(fd, "--key-material", NULL);
	} else if (strncmp(line, "CHECK_AUTH", 10) == 0) {
		eeprom = line + 10;
		while (*eeprom == ' ' || *eeprom == '\t')
			eeprom++;
		handle_auth_command(fd, "--check", eeprom);
	} else if (strncmp(line, "SHOW_AUTH", 9) == 0) {
		eeprom = line + 9;
		while (*eeprom == ' ' || *eeprom == '\t')
			eeprom++;
		handle_auth_command(fd, "--show", eeprom);
	} else if (strncmp(line, "WRITE_AUTH ", 11) == 0) {
		handle_write_auth(fd, line);
	} else {
		send_err(fd, "unknown command");
	}
}

static int run_server(void)
{
	const int server_fd = socket(AF_INET, SOCK_STREAM, 0);
	struct sockaddr_in addr;
	const int yes = 1;

	if (server_fd < 0) {
		perror("factory socket");
		return 1;
	}

	if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) != 0) {
		perror("factory setsockopt");
		close(server_fd);
		return 1;
	}

	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_ANY);
	addr.sin_port = htons((uint16_t)g_port);

	if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
		perror("factory bind");
		close(server_fd);
		return 1;
	}
	if (listen(server_fd, 4) != 0) {
		perror("factory listen");
		close(server_fd);
		return 1;
	}

	printf("T510-AI factory TCP service listening on port %d\n", g_port);
	fflush(stdout);

	while (true) {
		struct sockaddr_in peer;
		socklen_t peer_len = sizeof(peer);
		const int client_fd = accept(server_fd, (struct sockaddr *)&peer, &peer_len);
		if (client_fd < 0) {
			if (errno == EINTR)
				continue;
			perror("factory accept");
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
	printf("Usage: %s [-p port] [-a auth-tool]\n", prog);
	printf("  -p <port>       TCP listen port (default: %d)\n", DEFAULT_PORT);
	printf("  -a <auth-tool>  path to t510-ai-auth (default: %s)\n", DEFAULT_AUTH_TOOL);
}

int main(int argc, char **argv)
{
	int opt;

	while ((opt = getopt(argc, argv, "p:a:h")) != -1) {
		switch (opt) {
		case 'p':
			g_port = atoi(optarg);
			if (g_port <= 0 || g_port > 65535) {
				fprintf(stderr, "invalid port: %s\n", optarg);
				return 1;
			}
			break;
		case 'a':
			g_auth_tool = optarg;
			break;
		case 'h':
			usage(argv[0]);
			return 0;
		default:
			usage(argv[0]);
			return 1;
		}
	}

	return run_server();
}
