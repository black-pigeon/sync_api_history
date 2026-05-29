#define _POSIX_C_SOURCE 200809L

#include "dfone_hardware_auth.h"
#include "dfone_hardware_auth_pubkey.h"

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
#include <sys/types.h>
#include <unistd.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

#ifndef DFONE_HARDWARE_AUTH_PATH
#define DFONE_HARDWARE_AUTH_PATH "/etc/dfone/hardware-auth.txt"
#endif

#define QSPI_SPI_NOR_GLOB "/sys/bus/spi/devices/*/spi-nor"
#define ZYNQMP_NVMEM_GLOB "/sys/bus/nvmem/devices/zynqmp-nvmem*/nvmem"
#define NVMEM_GLOB "/sys/bus/nvmem/devices/*/nvmem"
#define ZYNQMP_NVMEM_COMPATIBLE "xlnx,zynqmp-nvmem-fw"
#define ZYNQMP_DNA_OFFSET 0x0c
#define ZYNQMP_DNA_LEN 12
#define MAX_AUTH_FILE_SIZE 8192
#define MAX_SIGNED_TEXT_SIZE 2048
#define MAX_SIGNATURE_SIZE 1024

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
	if (!pkey) {
		fprintf(stderr, "DFONE hardware auth embedded public key is invalid\n");
		return -1;
	}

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

int dfone_hardware_auth_check_default(void)
{
	struct board_identity id;
	struct auth_record auth;
	char file_text[MAX_AUTH_FILE_SIZE];
	char signed_text[MAX_SIGNED_TEXT_SIZE];
	char dna_hex[ZYNQMP_DNA_LEN * 2 + 1];
	uint8_t sig[MAX_SIGNATURE_SIZE];
	size_t file_len = 0;
	size_t sig_len = 0;

	if (read_board_identity(&id) < 0) {
		fprintf(stderr, "DFONE hardware authorization failed: %s\n",
			id.error[0] ? id.error : "board identity unavailable");
		return -1;
	}

	if (read_whole_file(DFONE_HARDWARE_AUTH_PATH, file_text,
			    sizeof(file_text), &file_len) < 0) {
		fprintf(stderr, "DFONE hardware authorization file missing: %s\n",
			DFONE_HARDWARE_AUTH_PATH);
		return -1;
	}
	(void)file_len;

	if (parse_auth_record(file_text, &auth) < 0) {
		fprintf(stderr, "DFONE hardware authorization file is invalid\n");
		return -1;
	}

	bytes_to_hex(id.dna, sizeof(id.dna), dna_hex, sizeof(dna_hex));
	if (strcmp(id.qspi_uid, auth.qspi_uid) != 0 ||
	    strcmp(dna_hex, auth.dna) != 0) {
		fprintf(stderr, "DFONE hardware authorization mismatch\n");
		fprintf(stderr, "  board qspi_unique_id=%s zynqmp_dna=%s\n",
			id.qspi_uid, dna_hex);
		return -1;
	}

	if (build_signed_text(&auth, signed_text, sizeof(signed_text)) < 0 ||
	    hex_to_bytes(auth.signature, sig, sizeof(sig), &sig_len) < 0) {
		fprintf(stderr, "DFONE hardware authorization signature is invalid\n");
		return -1;
	}

	if (verify_signature(signed_text, sig, sig_len) < 0) {
		fprintf(stderr, "DFONE hardware authorization signature rejected\n");
		return -1;
	}

	printf("DFONE hardware authorization ok: qspi_unique_id=%s zynqmp_dna=%s\r\n",
	       id.qspi_uid, dna_hex);
	return 0;
}
