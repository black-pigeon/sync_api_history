#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#include <arpa/inet.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <glob.h>
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "dfone_hardware_auth_pubkey.h"

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

#define DEFAULT_PORT 49311
#define DEFAULT_AUTH_PATH "/etc/dfone/hardware-auth.txt"
#define DEFAULT_DATA_AUTH_PATH "/data/dfone/auth/hardware-auth.txt"
#define QSPI_SPI_NOR_GLOB "/sys/bus/spi/devices/*/spi-nor"
#define ZYNQMP_NVMEM_GLOB "/sys/bus/nvmem/devices/zynqmp-nvmem*/nvmem"
#define NVMEM_GLOB "/sys/bus/nvmem/devices/*/nvmem"
#define ZYNQMP_NVMEM_COMPATIBLE "xlnx,zynqmp-nvmem-fw"
#define ZYNQMP_DNA_OFFSET 0x0c
#define ZYNQMP_DNA_LEN 12
#define MAX_AUTH_FILE_SIZE 8192
#define MAX_SIGNED_TEXT_SIZE 2048
#define MAX_SIGNATURE_SIZE 1024
#define MAX_LINE 256
#define DFONE_BOARD_ID_HEX_LEN 32

struct board_identity {
	bool qspi_ok;
	char qspi_uid[128];
	bool dna_ok;
	uint8_t dna[ZYNQMP_DNA_LEN];
	char error[256];
};

struct auth_record {
	char format[64];
	char vendor[64];
	char product[64];
	char qspi_uid[128];
	char dna[ZYNQMP_DNA_LEN * 2 + 1];
	char signature[MAX_SIGNATURE_SIZE * 2 + 1];
};

static const char *g_auth_path = DEFAULT_AUTH_PATH;
static int g_port = DEFAULT_PORT;

static void trim(char *s)
{
	char *start = s;
	size_t len;

	while (*start && isspace((unsigned char)*start))
		start++;
	if (start != s)
		memmove(s, start, strlen(start) + 1);

	len = strlen(s);
	while (len > 0 && isspace((unsigned char)s[len - 1]))
		s[--len] = '\0';
}

static int join_path(char *dst, size_t dst_size, const char *dir,
		     const char *leaf)
{
	int ret = snprintf(dst, dst_size, "%s/%s", dir, leaf);
	return (ret < 0 || (size_t)ret >= dst_size) ? -1 : 0;
}

static int read_text_file(const char *path, char *buf, size_t buf_size)
{
	int fd;
	ssize_t n;

	if (buf_size == 0)
		return -1;

	fd = open(path, O_RDONLY);
	if (fd < 0)
		return -1;

	n = read(fd, buf, buf_size - 1);
	close(fd);
	if (n < 0)
		return -1;

	buf[n] = '\0';
	trim(buf);
	return 0;
}

static size_t normalize_hex(const char *in, char *out, size_t out_size)
{
	size_t j = 0;

	if (out_size == 0)
		return 0;

	for (; *in && j + 1 < out_size; in++) {
		unsigned char c = (unsigned char)*in;
		if (isxdigit(c))
			out[j++] = (char)tolower(c);
	}

	out[j] = '\0';
	return j;
}

static bool hex_is_empty_or_constant(const char *hex)
{
	bool all_zero = true;
	bool all_ff = true;

	if (!hex[0])
		return true;

	for (size_t i = 0; hex[i]; i++) {
		if (hex[i] != '0')
			all_zero = false;
		if (hex[i] != 'f')
			all_ff = false;
	}

	return all_zero || all_ff;
}

static bool bytes_are_constant(const uint8_t *bytes, size_t len)
{
	bool all_zero = true;
	bool all_ff = true;

	if (len == 0)
		return true;

	for (size_t i = 0; i < len; i++) {
		if (bytes[i] != 0x00)
			all_zero = false;
		if (bytes[i] != 0xff)
			all_ff = false;
	}

	return all_zero || all_ff;
}

static void bytes_to_hex(const uint8_t *bytes, size_t len, char *out,
			 size_t out_size)
{
	size_t pos = 0;

	if (out_size == 0)
		return;

	for (size_t i = 0; i < len && pos + 2 < out_size; i++)
		pos += (size_t)snprintf(out + pos, out_size - pos, "%02x",
					bytes[i]);

	out[pos] = '\0';
}

static bool compute_board_id(const char *qspi_uid, const char *dna_hex,
			     char *out, size_t out_size)
{
	EVP_MD_CTX *ctx;
	uint8_t digest[EVP_MAX_MD_SIZE];
	unsigned int digest_len = 0;
	const char *prefix = "dfone-board-id-v1\nqspi_unique_id=";
	const char *middle = "\nzynqmp_dna=";
	const char *suffix = "\n";

	if (!qspi_uid || !dna_hex || out_size < DFONE_BOARD_ID_HEX_LEN + 1)
		return false;

	ctx = EVP_MD_CTX_new();
	if (!ctx)
		return false;

	if (EVP_DigestInit_ex(ctx, EVP_sha256(), NULL) != 1 ||
	    EVP_DigestUpdate(ctx, prefix, strlen(prefix)) != 1 ||
	    EVP_DigestUpdate(ctx, qspi_uid, strlen(qspi_uid)) != 1 ||
	    EVP_DigestUpdate(ctx, middle, strlen(middle)) != 1 ||
	    EVP_DigestUpdate(ctx, dna_hex, strlen(dna_hex)) != 1 ||
	    EVP_DigestUpdate(ctx, suffix, strlen(suffix)) != 1 ||
	    EVP_DigestFinal_ex(ctx, digest, &digest_len) != 1 ||
	    digest_len < 16) {
		EVP_MD_CTX_free(ctx);
		return false;
	}

	EVP_MD_CTX_free(ctx);
	bytes_to_hex(digest, 16, out, out_size);
	return strlen(out) == DFONE_BOARD_ID_HEX_LEN;
}

static int read_hex_attr(const char *dir, const char *name, char *value,
			 size_t value_size)
{
	char path[PATH_MAX];
	char raw[256];

	if (join_path(path, sizeof(path), dir, name) < 0)
		return -1;
	if (read_text_file(path, raw, sizeof(raw)) < 0)
		return -1;

	normalize_hex(raw, value, value_size);
	return hex_is_empty_or_constant(value) ? -1 : 0;
}

static int find_qspi_uid(char *uid, size_t uid_size)
{
	glob_t matches;
	int ret = -1;

	if (glob(QSPI_SPI_NOR_GLOB, 0, NULL, &matches) != 0)
		return -1;

	for (size_t i = 0; i < matches.gl_pathc; i++) {
		if (read_hex_attr(matches.gl_pathv[i], "unique_id", uid,
				  uid_size) == 0) {
			ret = 0;
			break;
		}
	}

	globfree(&matches);
	return ret;
}

static int read_binary_at(const char *path, off_t offset, uint8_t *buf,
			  size_t len)
{
	int fd;
	ssize_t n;

	fd = open(path, O_RDONLY);
	if (fd < 0)
		return -1;

	n = pread(fd, buf, len, offset);
	if (n < 0 && lseek(fd, offset, SEEK_SET) >= 0)
		n = read(fd, buf, len);

	close(fd);
	return (n == (ssize_t)len) ? 0 : -1;
}

static bool file_contains(const char *path, const char *needle)
{
	char buf[1024];
	size_t needle_len = strlen(needle);
	int fd;
	ssize_t n;

	fd = open(path, O_RDONLY);
	if (fd < 0)
		return false;

	n = read(fd, buf, sizeof(buf));
	close(fd);
	if (n <= 0 || needle_len == 0 || (size_t)n < needle_len)
		return false;

	for (size_t i = 0; i + needle_len <= (size_t)n; i++) {
		if (memcmp(buf + i, needle, needle_len) == 0)
			return true;
	}

	return false;
}

static bool nvmem_path_is_zynqmp(const char *nvmem_path)
{
	char dir[PATH_MAX];
	char compatible[PATH_MAX];
	char *slash;

	if (strstr(nvmem_path, "/zynqmp-nvmem"))
		return true;

	snprintf(dir, sizeof(dir), "%s", nvmem_path);
	slash = strrchr(dir, '/');
	if (!slash)
		return false;
	*slash = '\0';

	if (join_path(compatible, sizeof(compatible), dir,
		      "device/of_node/compatible") < 0)
		return false;

	return file_contains(compatible, ZYNQMP_NVMEM_COMPATIBLE);
}

static bool try_read_dna(const char *path, uint8_t *dna)
{
	if (read_binary_at(path, ZYNQMP_DNA_OFFSET, dna, ZYNQMP_DNA_LEN) < 0)
		return false;

	return !bytes_are_constant(dna, ZYNQMP_DNA_LEN);
}

static int find_dna(uint8_t *dna)
{
	const char *patterns[] = { ZYNQMP_NVMEM_GLOB, NVMEM_GLOB };

	for (size_t p = 0; p < sizeof(patterns) / sizeof(patterns[0]); p++) {
		glob_t matches;

		if (glob(patterns[p], 0, NULL, &matches) != 0)
			continue;

		for (size_t i = 0; i < matches.gl_pathc; i++) {
			if (p == 1 && !nvmem_path_is_zynqmp(matches.gl_pathv[i]))
				continue;
			if (try_read_dna(matches.gl_pathv[i], dna)) {
				globfree(&matches);
				return 0;
			}
		}

		globfree(&matches);
	}

	return -1;
}

static int read_board_identity(struct board_identity *id)
{
	memset(id, 0, sizeof(*id));

	if (find_qspi_uid(id->qspi_uid, sizeof(id->qspi_uid)) == 0)
		id->qspi_ok = true;
	else
		snprintf(id->error, sizeof(id->error), "QSPI unique_id unavailable");

	if (find_dna(id->dna) == 0)
		id->dna_ok = true;
	else if (!id->error[0])
		snprintf(id->error, sizeof(id->error), "ZynqMP DNA unavailable");

	return (id->qspi_ok && id->dna_ok) ? 0 : -1;
}

static bool send_all(int fd, const void *data, size_t size)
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

static bool recv_all(int fd, void *data, size_t size)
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

static bool write_all_fd(int fd, const void *data, size_t size)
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
		if (n == 0)
			return false;
		written += (size_t)n;
	}
	return true;
}

static bool recv_line(int fd, char *line, size_t line_size)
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

static void send_err(int fd, const char *msg)
{
	char line[256];
	snprintf(line, sizeof(line), "ERR %s\n", msg);
	(void)send_all(fd, line, strlen(line));
}

static bool is_hex_string(const char *s)
{
	if (!s[0])
		return false;

	for (; *s; s++) {
		if (!isxdigit((unsigned char)*s))
			return false;
	}

	return true;
}

static int read_whole_file(const char *path, char *buf, size_t buf_size,
			   size_t *len)
{
	int fd;
	ssize_t n;

	fd = open(path, O_RDONLY);
	if (fd < 0)
		return -1;

	n = read(fd, buf, buf_size - 1);
	close(fd);
	if (n < 0 || n >= (ssize_t)(buf_size - 1))
		return -1;

	buf[n] = '\0';
	*len = (size_t)n;
	return 0;
}

static int parse_auth_record(const char *text, struct auth_record *auth)
{
	char copy[MAX_AUTH_FILE_SIZE];
	char *saveptr = NULL;
	char *line;

	memset(auth, 0, sizeof(*auth));
	snprintf(copy, sizeof(copy), "%s", text);

	for (line = strtok_r(copy, "\n", &saveptr); line;
	     line = strtok_r(NULL, "\n", &saveptr)) {
		char *eq;
		char *key;
		char *value;

		trim(line);
		if (!line[0] || line[0] == '#')
			continue;

		eq = strchr(line, '=');
		if (!eq)
			return -1;
		*eq = '\0';
		key = line;
		value = eq + 1;
		trim(key);
		trim(value);

		if (strcmp(key, "format") == 0)
			snprintf(auth->format, sizeof(auth->format), "%s", value);
		else if (strcmp(key, "vendor") == 0)
			snprintf(auth->vendor, sizeof(auth->vendor), "%s", value);
		else if (strcmp(key, "product") == 0)
			snprintf(auth->product, sizeof(auth->product), "%s", value);
		else if (strcmp(key, "qspi_unique_id") == 0)
			normalize_hex(value, auth->qspi_uid,
				      sizeof(auth->qspi_uid));
		else if (strcmp(key, "zynqmp_dna") == 0)
			normalize_hex(value, auth->dna, sizeof(auth->dna));
		else if (strcmp(key, "signature") == 0)
			normalize_hex(value, auth->signature,
				      sizeof(auth->signature));
	}

	if (strcmp(auth->format, "dfone-hardware-auth-v1") != 0)
		return -1;
	if (strcmp(auth->vendor, "microphase") != 0)
		return -1;
	if (strcmp(auth->product, "dfone") != 0)
		return -1;
	if (!is_hex_string(auth->qspi_uid) || !is_hex_string(auth->dna) ||
	    !is_hex_string(auth->signature))
		return -1;
	if (strlen(auth->dna) != ZYNQMP_DNA_LEN * 2)
		return -1;
	if ((strlen(auth->signature) % 2) != 0 ||
	    strlen(auth->signature) / 2 > MAX_SIGNATURE_SIZE)
		return -1;

	return 0;
}

static int build_signed_text(const struct auth_record *auth, char *out,
			     size_t out_size)
{
	int ret = snprintf(out, out_size,
			   "format=%s\n"
			   "vendor=%s\n"
			   "product=%s\n"
			   "qspi_unique_id=%s\n"
			   "zynqmp_dna=%s\n",
			   auth->format, auth->vendor, auth->product,
			   auth->qspi_uid, auth->dna);

	return (ret < 0 || (size_t)ret >= out_size) ? -1 : 0;
}

static int hex_to_bytes(const char *hex, uint8_t *out, size_t out_size,
			size_t *out_len)
{
	size_t len = strlen(hex);

	if ((len % 2) != 0 || len / 2 > out_size)
		return -1;

	for (size_t i = 0; i < len / 2; i++) {
		unsigned int value;

		if (sscanf(hex + i * 2, "%2x", &value) != 1)
			return -1;
		out[i] = (uint8_t)value;
	}

	*out_len = len / 2;
	return 0;
}

static int verify_signature(const char *signed_text, const uint8_t *sig,
			    size_t sig_len)
{
	BIO *bio;
	EVP_PKEY *pkey;
	EVP_MD_CTX *ctx;
	int ok = -1;

	bio = BIO_new_mem_buf(DFONE_HARDWARE_AUTH_PUBLIC_KEY_PEM, -1);
	if (!bio)
		return -1;

	pkey = PEM_read_bio_PUBKEY(bio, NULL, NULL, NULL);
	BIO_free(bio);
	if (!pkey)
		return -1;

	ctx = EVP_MD_CTX_new();
	if (!ctx) {
		EVP_PKEY_free(pkey);
		return -1;
	}

	if (EVP_DigestVerifyInit(ctx, NULL, EVP_sha256(), NULL, pkey) == 1 &&
	    EVP_DigestVerifyUpdate(ctx, signed_text, strlen(signed_text)) == 1 &&
	    EVP_DigestVerifyFinal(ctx, sig, sig_len) == 1)
		ok = 0;

	EVP_MD_CTX_free(ctx);
	EVP_PKEY_free(pkey);
	return ok;
}

static int verify_auth_text(const char *text, const char *path, char *msg,
			    size_t msg_size)
{
	struct board_identity id;
	struct auth_record auth;
	char signed_text[MAX_SIGNED_TEXT_SIZE];
	char dna_hex[ZYNQMP_DNA_LEN * 2 + 1];
	uint8_t sig[MAX_SIGNATURE_SIZE];
	size_t sig_len = 0;

	if (read_board_identity(&id) < 0) {
		snprintf(msg, msg_size, "board identity unavailable: %s",
			 id.error[0] ? id.error : "unknown error");
		return -1;
	}
	if (parse_auth_record(text, &auth) < 0) {
		snprintf(msg, msg_size, "authorization file is invalid");
		return -1;
	}

	bytes_to_hex(id.dna, sizeof(id.dna), dna_hex, sizeof(dna_hex));
	if (strcmp(id.qspi_uid, auth.qspi_uid) != 0 ||
	    strcmp(dna_hex, auth.dna) != 0) {
		snprintf(msg, msg_size,
			 "authorization mismatch board qspi_unique_id=%s zynqmp_dna=%s",
			 id.qspi_uid, dna_hex);
		return -1;
	}
	if (build_signed_text(&auth, signed_text, sizeof(signed_text)) < 0 ||
	    hex_to_bytes(auth.signature, sig, sizeof(sig), &sig_len) < 0) {
		snprintf(msg, msg_size, "authorization signature is invalid");
		return -1;
	}
	if (verify_signature(signed_text, sig, sig_len) < 0) {
		snprintf(msg, msg_size, "authorization signature rejected");
		return -1;
	}

	snprintf(msg, msg_size,
		 "DFONE hardware authorization ok\npath=%s\nqspi_unique_id=%s\nzynqmp_dna=%s\n",
		 path, id.qspi_uid, dna_hex);
	return 0;
}

static bool ensure_parent_dirs(const char *path)
{
	char tmp[PATH_MAX];
	char *p;

	snprintf(tmp, sizeof(tmp), "%s", path);
	p = strrchr(tmp, '/');
	if (!p)
		return true;
	*p = '\0';
	if (!tmp[0])
		return true;

	for (p = tmp + 1; *p; p++) {
		if (*p == '/') {
			*p = '\0';
			if (mkdir(tmp, 0755) != 0 && errno != EEXIST)
				return false;
			*p = '/';
		}
	}

	return mkdir(tmp, 0755) == 0 || errno == EEXIST;
}

static bool auth_path_is_allowed(const char *path)
{
	return strcmp(path, g_auth_path) == 0 ||
	       strcmp(path, DEFAULT_AUTH_PATH) == 0 ||
	       strcmp(path, DEFAULT_DATA_AUTH_PATH) == 0;
}

static bool recv_path(int fd, unsigned long long path_len, char *path,
		      size_t path_size)
{
	if (path_len == 0 || path_len >= path_size)
		return false;
	if (!recv_all(fd, path, (size_t)path_len))
		return false;
	path[path_len] = '\0';
	return auth_path_is_allowed(path);
}

static bool receive_auth_payload(int fd, char *text, size_t text_size,
				 unsigned long long data_len)
{
	if (data_len == 0 || data_len >= text_size)
		return false;
	if (!recv_all(fd, text, (size_t)data_len))
		return false;
	text[data_len] = '\0';
	return true;
}

static bool write_auth_file(const char *path, const char *text, size_t len)
{
	char tmp_path[PATH_MAX];
	int fd;
	bool ok = true;

	if (!ensure_parent_dirs(path))
		return false;
	snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", path);

	fd = open(tmp_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (fd < 0)
		return false;
	if (!write_all_fd(fd, text, len))
		ok = false;
	if (ok && fsync(fd) != 0)
		ok = false;
	if (close(fd) != 0)
		ok = false;
	if (!ok) {
		unlink(tmp_path);
		return false;
	}
	if (rename(tmp_path, path) != 0) {
		unlink(tmp_path);
		return false;
	}
	sync();
	return true;
}

static void mirror_default_auth_to_data(const char *path, const char *text, size_t len)
{
	if (strcmp(path, DEFAULT_AUTH_PATH) != 0)
		return;
	(void)write_auth_file(DEFAULT_DATA_AUTH_PATH, text, len);
}

static void handle_get_key(int fd)
{
	struct board_identity id;
	char dna_hex[ZYNQMP_DNA_LEN * 2 + 1];
	char board_id[DFONE_BOARD_ID_HEX_LEN + 1];
	char payload[512];
	char header[64];

	if (read_board_identity(&id) < 0) {
		send_err(fd, id.error[0] ? id.error : "board identity unavailable");
		return;
	}

	bytes_to_hex(id.dna, sizeof(id.dna), dna_hex, sizeof(dna_hex));
	if (!compute_board_id(id.qspi_uid, dna_hex, board_id, sizeof(board_id))) {
		send_err(fd, "failed to compute board_id");
		return;
	}
	snprintf(payload, sizeof(payload),
		 "format=dfone-board-key-v1\n"
		 "board_id=%s\n"
		 "qspi_unique_id=%s\n"
		 "zynqmp_dna=%s\n",
		 board_id, id.qspi_uid, dna_hex);
	snprintf(header, sizeof(header), "OK %zu\n", strlen(payload));
	(void)send_all(fd, header, strlen(header));
	(void)send_all(fd, payload, strlen(payload));
}

static void handle_put_auth(int fd, const char *line)
{
	unsigned long long path_len = 0;
	unsigned long long data_len = 0;
	char path[PATH_MAX];
	char text[MAX_AUTH_FILE_SIZE];
	char msg[512];

	if (sscanf(line, "PUT_AUTH %llu %llu", &path_len, &data_len) != 2) {
		send_err(fd, "bad PUT_AUTH header");
		return;
	}
	if (!recv_path(fd, path_len, path, sizeof(path))) {
		send_err(fd, "authorization path is not allowed");
		return;
	}
	if (!receive_auth_payload(fd, text, sizeof(text), data_len)) {
		send_err(fd, "receive authorization payload failed");
		return;
	}
	if (verify_auth_text(text, path, msg, sizeof(msg)) < 0) {
		send_err(fd, msg);
		return;
	}
	if (!write_auth_file(path, text, (size_t)data_len)) {
		send_err(fd, "write authorization file failed");
		return;
	}
	mirror_default_auth_to_data(path, text, (size_t)data_len);
	(void)send_all(fd, "OK\n", 3);
}

static void send_verify_response(int fd, const char *msg)
{
	char header[64];
	const size_t len = strlen(msg);
	snprintf(header, sizeof(header), "OK %zu\n", len);
	(void)send_all(fd, header, strlen(header));
	(void)send_all(fd, msg, len);
}

static void handle_verify(int fd, const char *line)
{
	unsigned long long path_len = 0;
	char path[PATH_MAX];
	char text[MAX_AUTH_FILE_SIZE];
	char msg[512];
	size_t len = 0;

	if (sscanf(line, "VERIFY %llu", &path_len) != 1) {
		send_err(fd, "bad VERIFY header");
		return;
	}
	if (!recv_path(fd, path_len, path, sizeof(path))) {
		send_err(fd, "authorization path is not allowed");
		return;
	}
	if (read_whole_file(path, text, sizeof(text), &len) < 0) {
		send_err(fd, "read authorization file failed");
		return;
	}
	(void)len;
	if (verify_auth_text(text, path, msg, sizeof(msg)) < 0) {
		send_err(fd, msg);
		return;
	}
	send_verify_response(fd, msg);
}

static void handle_client(int fd)
{
	char line[MAX_LINE];

	if (!recv_line(fd, line, sizeof(line))) {
		send_err(fd, "read command failed");
		return;
	}

	if (strcmp(line, "GET_KEY") == 0)
		handle_get_key(fd);
	else if (strncmp(line, "PUT_AUTH ", 9) == 0)
		handle_put_auth(fd, line);
	else if (strncmp(line, "VERIFY ", 7) == 0)
		handle_verify(fd, line);
	else
		send_err(fd, "unknown command");
}

static int run_server(void)
{
	const int server_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (server_fd < 0) {
		perror("hardware auth socket");
		return 1;
	}

	const int yes = 1;
	if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) != 0) {
		perror("hardware auth setsockopt");
		close(server_fd);
		return 1;
	}

	struct sockaddr_in addr;
	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_ANY);
	addr.sin_port = htons((uint16_t)g_port);

	if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
		perror("hardware auth bind");
		close(server_fd);
		return 1;
	}
	if (listen(server_fd, 4) != 0) {
		perror("hardware auth listen");
		close(server_fd);
		return 1;
	}

	printf("DFONE hardware authorization TCP service listening on port %d path=%s\n",
	       g_port, g_auth_path);
	fflush(stdout);

	while (true) {
		struct sockaddr_in peer;
		socklen_t peer_len = sizeof(peer);
		const int client_fd = accept(server_fd, (struct sockaddr *)&peer, &peer_len);
		if (client_fd < 0) {
			if (errno == EINTR)
				continue;
			perror("hardware auth accept");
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
	printf("Usage: %s [-p port] [-f auth-path]\n", prog);
}

int main(int argc, char **argv)
{
	int opt;

	while ((opt = getopt(argc, argv, "p:f:h")) != -1) {
		switch (opt) {
		case 'p':
			g_port = atoi(optarg);
			if (g_port <= 0 || g_port > 65535) {
				fprintf(stderr, "invalid port: %s\n", optarg);
				return 2;
			}
			break;
		case 'f':
			g_auth_path = optarg;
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
