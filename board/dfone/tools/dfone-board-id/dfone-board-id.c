#define _POSIX_C_SOURCE 200809L

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <glob.h>
#include <openssl/evp.h>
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

#define QSPI_SPI_NOR_GLOB "/sys/bus/spi/devices/*/spi-nor"
#define ZYNQMP_NVMEM_GLOB "/sys/bus/nvmem/devices/zynqmp-nvmem*/nvmem"
#define NVMEM_GLOB "/sys/bus/nvmem/devices/*/nvmem"
#define ZYNQMP_NVMEM_COMPATIBLE "xlnx,zynqmp-nvmem-fw"
#define ZYNQMP_DNA_OFFSET 0x0c
#define ZYNQMP_DNA_LEN 12
#define DFONE_BOARD_ID_HEX_LEN 32

struct qspi_info {
	bool found;
	char dir[PATH_MAX];
	bool manufacturer_ok;
	char manufacturer[128];
	bool partname_ok;
	char partname[128];
	bool jedec_id_ok;
	char jedec_id[128];
	bool unique_id_ok;
	char unique_id[128];
	char unique_id_error[256];
};

struct dna_info {
	bool ok;
	char path[PATH_MAX];
	uint8_t bytes[ZYNQMP_DNA_LEN];
	char error[256];
};

static void set_error(char *dst, size_t dst_size, const char *prefix)
{
	if (!dst || dst_size == 0)
		return;

	snprintf(dst, dst_size, "%s: %s", prefix, strerror(errno));
}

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

	if (ret < 0 || (size_t)ret >= dst_size)
		return -1;

	return 0;
}

static int read_text_file(const char *path, char *buf, size_t buf_size,
			  char *err, size_t err_size)
{
	int fd;
	ssize_t n;

	if (buf_size == 0)
		return -1;

	fd = open(path, O_RDONLY);
	if (fd < 0) {
		set_error(err, err_size, path);
		return -1;
	}

	n = read(fd, buf, buf_size - 1);
	if (n < 0) {
		set_error(err, err_size, path);
		close(fd);
		return -1;
	}

	close(fd);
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

		if (!isxdigit(c))
			continue;

		out[j++] = (char)tolower(c);
	}

	out[j] = '\0';
	return j;
}

static bool hex_is_empty_or_constant(const char *hex)
{
	bool all_zero = true;
	bool all_ff = true;
	size_t i;

	if (!hex[0])
		return true;

	for (i = 0; hex[i]; i++) {
		if (hex[i] != '0')
			all_zero = false;
		if (hex[i] != 'f')
			all_ff = false;
	}

	return all_zero || all_ff;
}

static void bytes_to_hex(const uint8_t *bytes, size_t len, char *out,
			 size_t out_size)
{
	size_t i;
	size_t pos = 0;

	if (out_size == 0)
		return;

	for (i = 0; i < len && pos + 2 < out_size; i++)
		pos += (size_t)snprintf(out + pos, out_size - pos, "%02x",
					bytes[i]);

	out[pos] = '\0';
}

static bool bytes_are_constant(const uint8_t *bytes, size_t len)
{
	bool all_zero = true;
	bool all_ff = true;
	size_t i;

	if (len == 0)
		return true;

	for (i = 0; i < len; i++) {
		if (bytes[i] != 0x00)
			all_zero = false;
		if (bytes[i] != 0xff)
			all_ff = false;
	}

	return all_zero || all_ff;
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

static int read_attr(const char *dir, const char *name, char *value,
		     size_t value_size, char *err, size_t err_size)
{
	char path[PATH_MAX];

	if (join_path(path, sizeof(path), dir, name) < 0) {
		snprintf(err, err_size, "path too long: %s/%s", dir, name);
		return -1;
	}

	return read_text_file(path, value, value_size, err, err_size);
}

static int read_hex_attr(const char *dir, const char *name, char *value,
			 size_t value_size, char *err, size_t err_size)
{
	char raw[256];

	if (read_attr(dir, name, raw, sizeof(raw), err, err_size) < 0)
		return -1;

	normalize_hex(raw, value, value_size);
	if (hex_is_empty_or_constant(value)) {
		snprintf(err, err_size, "%s/%s returned an empty or invalid value",
			 dir, name);
		return -1;
	}

	return 0;
}

static void copy_qspi_info(struct qspi_info *dst, const struct qspi_info *src)
{
	memcpy(dst, src, sizeof(*dst));
}

static void read_one_qspi_dir(const char *dir, struct qspi_info *info)
{
	char err[256];

	memset(info, 0, sizeof(*info));
	info->found = true;
	snprintf(info->dir, sizeof(info->dir), "%s", dir);

	info->manufacturer_ok =
		read_attr(dir, "manufacturer", info->manufacturer,
			  sizeof(info->manufacturer), err, sizeof(err)) == 0;
	info->partname_ok =
		read_attr(dir, "partname", info->partname,
			  sizeof(info->partname), err, sizeof(err)) == 0;
	info->jedec_id_ok =
		read_hex_attr(dir, "jedec_id", info->jedec_id,
			      sizeof(info->jedec_id), err, sizeof(err)) == 0;
	info->unique_id_ok =
		read_hex_attr(dir, "unique_id", info->unique_id,
			      sizeof(info->unique_id), info->unique_id_error,
			      sizeof(info->unique_id_error)) == 0;

	if (!info->unique_id_ok && !info->unique_id_error[0])
		snprintf(info->unique_id_error, sizeof(info->unique_id_error),
			 "kernel does not expose spi-nor/unique_id");
}

static void find_qspi_info(struct qspi_info *info)
{
	glob_t matches;
	size_t i;

	memset(info, 0, sizeof(*info));

	if (glob(QSPI_SPI_NOR_GLOB, 0, NULL, &matches) != 0)
		return;

	for (i = 0; i < matches.gl_pathc; i++) {
		struct qspi_info candidate;

		read_one_qspi_dir(matches.gl_pathv[i], &candidate);

		if (!info->found)
			copy_qspi_info(info, &candidate);

		if (candidate.unique_id_ok) {
			copy_qspi_info(info, &candidate);
			break;
		}
	}

	globfree(&matches);
}

static int read_binary_at(const char *path, off_t offset, uint8_t *buf,
			  size_t len, char *err, size_t err_size)
{
	int fd;
	ssize_t n;

	fd = open(path, O_RDONLY);
	if (fd < 0) {
		set_error(err, err_size, path);
		return -1;
	}

	n = pread(fd, buf, len, offset);
	if (n < 0) {
		if (lseek(fd, offset, SEEK_SET) >= 0)
			n = read(fd, buf, len);
	}

	if (n < 0) {
		set_error(err, err_size, path);
		close(fd);
		return -1;
	}

	close(fd);

	if ((size_t)n != len) {
		snprintf(err, err_size, "%s: short read (%zd/%zu)", path, n,
			 len);
		return -1;
	}

	return 0;
}

static bool file_contains(const char *path, const char *needle)
{
	char buf[1024];
	size_t needle_len = strlen(needle);
	int fd;
	ssize_t n;
	size_t i;

	fd = open(path, O_RDONLY);
	if (fd < 0)
		return false;

	n = read(fd, buf, sizeof(buf));
	close(fd);

	if (n <= 0 || needle_len == 0 || (size_t)n < needle_len)
		return false;

	for (i = 0; i + needle_len <= (size_t)n; i++) {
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

static bool try_read_dna(const char *path, struct dna_info *info)
{
	if (read_binary_at(path, ZYNQMP_DNA_OFFSET, info->bytes,
			   sizeof(info->bytes), info->error,
			   sizeof(info->error)) < 0) {
		if (strstr(info->error, "Operation not supported"))
			snprintf(info->error + strlen(info->error),
				 sizeof(info->error) - strlen(info->error),
				 "; PMUFW eFUSE access is disabled");
		return false;
	}

	if (bytes_are_constant(info->bytes, sizeof(info->bytes))) {
		snprintf(info->error, sizeof(info->error),
			 "%s: DNA is all-zero or all-ff", path);
		return false;
	}

	info->ok = true;
	snprintf(info->path, sizeof(info->path), "%s", path);
	return true;
}

static bool find_dna_with_glob(const char *pattern, bool require_zynqmp,
			       struct dna_info *info)
{
	glob_t matches;
	size_t i;

	if (glob(pattern, 0, NULL, &matches) != 0)
		return false;

	for (i = 0; i < matches.gl_pathc; i++) {
		if (require_zynqmp && !nvmem_path_is_zynqmp(matches.gl_pathv[i]))
			continue;
		if (try_read_dna(matches.gl_pathv[i], info)) {
			globfree(&matches);
			return true;
		}
	}

	globfree(&matches);
	return false;
}

static void find_dna_info(struct dna_info *info)
{
	memset(info, 0, sizeof(*info));

	if (find_dna_with_glob(ZYNQMP_NVMEM_GLOB, false, info))
		return;
	if (find_dna_with_glob(NVMEM_GLOB, true, info))
		return;

	if (!info->error[0])
		snprintf(info->error, sizeof(info->error),
			 "no readable zynqmp nvmem device found");
}

static void json_write_string(const char *value)
{
	const unsigned char *p = (const unsigned char *)value;

	putchar('"');
	for (; *p; p++) {
		switch (*p) {
		case '\\':
			printf("\\\\");
			break;
		case '"':
			printf("\\\"");
			break;
		case '\b':
			printf("\\b");
			break;
		case '\f':
			printf("\\f");
			break;
		case '\n':
			printf("\\n");
			break;
		case '\r':
			printf("\\r");
			break;
		case '\t':
			printf("\\t");
			break;
		default:
			if (*p < 0x20)
				printf("\\u%04x", *p);
			else
				putchar(*p);
			break;
		}
	}
	putchar('"');
}

static void json_string_or_null(const char *key, bool ok, const char *value,
				bool comma)
{
	printf("    \"%s\": ", key);
	if (ok)
		json_write_string(value);
	else
		printf("null");
	printf("%s\n", comma ? "," : "");
}

static void print_json(const struct qspi_info *qspi, const struct dna_info *dna)
{
	char dna_hex[ZYNQMP_DNA_LEN * 2 + 1];
	char dna_reversed[ZYNQMP_DNA_LEN * 2 + 1];
	char board_id[DFONE_BOARD_ID_HEX_LEN + 1];
	bool board_id_ok;
	uint8_t reversed[ZYNQMP_DNA_LEN];
	size_t i;

	for (i = 0; i < sizeof(reversed); i++)
		reversed[i] = dna->bytes[sizeof(reversed) - 1 - i];

	bytes_to_hex(dna->bytes, sizeof(dna->bytes), dna_hex, sizeof(dna_hex));
	bytes_to_hex(reversed, sizeof(reversed), dna_reversed,
		     sizeof(dna_reversed));
	board_id_ok = qspi->unique_id_ok && dna->ok &&
		      compute_board_id(qspi->unique_id, dna_hex, board_id,
				       sizeof(board_id));

	printf("{\n");
	printf("  \"board_id\": ");
	if (board_id_ok)
		json_write_string(board_id);
	else
		printf("null");
	printf(",\n");
	printf("  \"qspi\": {\n");
	json_string_or_null("sysfs", qspi->found, qspi->dir, true);
	json_string_or_null("manufacturer", qspi->manufacturer_ok,
			    qspi->manufacturer, true);
	json_string_or_null("partname", qspi->partname_ok, qspi->partname,
			    true);
	json_string_or_null("jedec_id", qspi->jedec_id_ok, qspi->jedec_id,
			    true);
	json_string_or_null("unique_id", qspi->unique_id_ok,
			    qspi->unique_id, true);
	json_string_or_null("unique_id_error",
			    qspi->found && !qspi->unique_id_ok,
			    qspi->unique_id_error, false);
	printf("  },\n");
	printf("  \"zynqmp_dna\": {\n");
	json_string_or_null("sysfs", dna->ok, dna->path, true);
	printf("    \"offset\": %u,\n", ZYNQMP_DNA_OFFSET);
	printf("    \"length\": %u,\n", ZYNQMP_DNA_LEN);
	json_string_or_null("raw", dna->ok, dna_hex, true);
	json_string_or_null("byte_reversed", dna->ok, dna_reversed, true);
	json_string_or_null("error", !dna->ok, dna->error, false);
	printf("  }\n");
	printf("}\n");
}

static void print_text(const struct qspi_info *qspi, const struct dna_info *dna)
{
	char dna_hex[ZYNQMP_DNA_LEN * 2 + 1];
	char dna_reversed[ZYNQMP_DNA_LEN * 2 + 1];
	char board_id[DFONE_BOARD_ID_HEX_LEN + 1];
	bool board_id_ok;
	uint8_t reversed[ZYNQMP_DNA_LEN];
	size_t i;

	for (i = 0; i < sizeof(reversed); i++)
		reversed[i] = dna->bytes[sizeof(reversed) - 1 - i];

	bytes_to_hex(dna->bytes, sizeof(dna->bytes), dna_hex, sizeof(dna_hex));
	bytes_to_hex(reversed, sizeof(reversed), dna_reversed,
		     sizeof(dna_reversed));
	board_id_ok = qspi->unique_id_ok && dna->ok &&
		      compute_board_id(qspi->unique_id, dna_hex, board_id,
				       sizeof(board_id));

	printf("DFONE board identity\n");
	printf("Board ID:\n");
	if (board_id_ok)
		printf("  board_id: %s\n", board_id);
	else
		printf("  board_id: unavailable (requires QSPI UID and ZynqMP DNA)\n");
	printf("QSPI flash:\n");
	if (!qspi->found) {
		printf("  sysfs: unavailable (%s)\n", QSPI_SPI_NOR_GLOB);
	} else {
		printf("  sysfs: %s\n", qspi->dir);
		printf("  manufacturer: %s\n",
		       qspi->manufacturer_ok ? qspi->manufacturer : "unavailable");
		printf("  partname: %s\n",
		       qspi->partname_ok ? qspi->partname : "unavailable");
		printf("  jedec_id: %s\n",
		       qspi->jedec_id_ok ? qspi->jedec_id : "unavailable");
		if (qspi->unique_id_ok)
			printf("  unique_id: %s\n", qspi->unique_id);
		else
			printf("  unique_id: unavailable (%s)\n",
			       qspi->unique_id_error[0] ?
				       qspi->unique_id_error :
				       "kernel does not expose spi-nor/unique_id");
	}

	printf("ZynqMP DNA:\n");
	if (dna->ok) {
		printf("  sysfs: %s\n", dna->path);
		printf("  offset: 0x%02x length: %u\n", ZYNQMP_DNA_OFFSET,
		       ZYNQMP_DNA_LEN);
		printf("  raw: %s\n", dna_hex);
		printf("  byte_reversed: %s\n", dna_reversed);
	} else {
		printf("  raw: unavailable (%s)\n", dna->error);
	}
}

static void usage(const char *prog)
{
	printf("Usage: %s [--json|--key-material|--board-id]\n", prog);
	printf("Read DFONE QSPI flash UID and ZynqMP eFUSE DNA from Linux sysfs.\n");
}

static int print_board_id(const struct qspi_info *qspi, const struct dna_info *dna)
{
	char dna_hex[ZYNQMP_DNA_LEN * 2 + 1];
	char board_id[DFONE_BOARD_ID_HEX_LEN + 1];

	if (!qspi->unique_id_ok) {
		fprintf(stderr, "QSPI flash unique_id is unavailable: %s\n",
			qspi->unique_id_error[0] ? qspi->unique_id_error :
						   "kernel does not expose spi-nor/unique_id");
		return -1;
	}
	if (!dna->ok) {
		fprintf(stderr, "ZynqMP DNA is unavailable: %s\n", dna->error);
		return -1;
	}

	bytes_to_hex(dna->bytes, sizeof(dna->bytes), dna_hex, sizeof(dna_hex));
	if (!compute_board_id(qspi->unique_id, dna_hex, board_id, sizeof(board_id))) {
		fprintf(stderr, "failed to compute board_id\n");
		return -1;
	}

	printf("%s\n", board_id);
	return 0;
}

static int print_key_material(const struct qspi_info *qspi,
			      const struct dna_info *dna)
{
	char dna_hex[ZYNQMP_DNA_LEN * 2 + 1];
	char board_id[DFONE_BOARD_ID_HEX_LEN + 1];

	if (!qspi->unique_id_ok) {
		fprintf(stderr, "QSPI flash unique_id is unavailable: %s\n",
			qspi->unique_id_error[0] ? qspi->unique_id_error :
						   "kernel does not expose spi-nor/unique_id");
		return -1;
	}

	if (!dna->ok) {
		fprintf(stderr, "ZynqMP DNA is unavailable: %s\n", dna->error);
		return -1;
	}

	bytes_to_hex(dna->bytes, sizeof(dna->bytes), dna_hex, sizeof(dna_hex));
	if (!compute_board_id(qspi->unique_id, dna_hex, board_id, sizeof(board_id))) {
		fprintf(stderr, "failed to compute board_id\n");
		return -1;
	}

	printf("format=dfone-board-key-v1\n");
	printf("board_id=%s\n", board_id);
	printf("qspi_unique_id=%s\n", qspi->unique_id);
	printf("zynqmp_dna=%s\n", dna_hex);
	return 0;
}

int main(int argc, char **argv)
{
	struct qspi_info qspi;
	struct dna_info dna;
	bool json = false;
	bool key_material = false;
	bool board_id = false;
	int i;

	for (i = 1; i < argc; i++) {
		if (strcmp(argv[i], "--json") == 0) {
			json = true;
		} else if (strcmp(argv[i], "--key-material") == 0) {
			key_material = true;
		} else if (strcmp(argv[i], "--board-id") == 0) {
			board_id = true;
		} else if (strcmp(argv[i], "-h") == 0 ||
			   strcmp(argv[i], "--help") == 0) {
			usage(argv[0]);
			return EXIT_SUCCESS;
		} else {
			fprintf(stderr, "Unknown option: %s\n", argv[i]);
			usage(argv[0]);
			return 2;
		}
	}

	if ((json ? 1 : 0) + (key_material ? 1 : 0) + (board_id ? 1 : 0) > 1) {
		fprintf(stderr, "--json, --key-material and --board-id are mutually exclusive\n");
		usage(argv[0]);
		return 2;
	}

	find_qspi_info(&qspi);
	find_dna_info(&dna);

	if (board_id)
		return print_board_id(&qspi, &dna) == 0 ? EXIT_SUCCESS :
							 EXIT_FAILURE;
	else if (key_material)
		return print_key_material(&qspi, &dna) == 0 ? EXIT_SUCCESS :
							      EXIT_FAILURE;
	else if (json)
		print_json(&qspi, &dna);
	else
		print_text(&qspi, &dna);

	return (qspi.unique_id_ok || dna.ok) ? EXIT_SUCCESS : EXIT_FAILURE;
}
