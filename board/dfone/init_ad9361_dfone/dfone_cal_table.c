#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#include "dfone_cal_table.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
	k_initial_capacity = 1024,
	k_line_len = 512,
};

static uint64_t abs_delta_u64(uint64_t a, uint64_t b)
{
	return a > b ? a - b : b - a;
}

static uint64_t abs_delta_u32(uint32_t a, uint32_t b)
{
	return a > b ? (uint64_t)(a - b) : (uint64_t)(b - a);
}

static int reserve_entries(dfone_cal_table_entry **entries, size_t *capacity, size_t required)
{
	if (*capacity >= required)
		return 0;

	size_t next = *capacity ? *capacity : k_initial_capacity;
	while (next < required)
		next *= 2;

	dfone_cal_table_entry *grown =
		(dfone_cal_table_entry *)realloc(*entries, next * sizeof(**entries));
	if (!grown)
		return -1;

	*entries = grown;
	*capacity = next;
	return 0;
}

static int upsert_entry(dfone_cal_table_entry **entries,
			size_t *count,
			size_t *capacity,
			const dfone_cal_table_entry *entry)
{
	for (size_t i = 0; i < *count; ++i) {
		if ((*entries)[i].sample_rate_hz == entry->sample_rate_hz &&
		    (*entries)[i].rx_lo_hz == entry->rx_lo_hz) {
			(*entries)[i] = *entry;
			return 0;
		}
	}

	if (reserve_entries(entries, capacity, *count + 1) != 0)
		return -1;
	(*entries)[*count] = *entry;
	++(*count);
	return 0;
}

static int parse_u64_token(const char *token, uint64_t *out)
{
	char *end = NULL;
	errno = 0;
	unsigned long long v = strtoull(token, &end, 10);
	if (errno != 0 || end == token || *end != '\0')
		return -1;
	*out = (uint64_t)v;
	return 0;
}

static int parse_i16_token(const char *token, int16_t *out)
{
	char *end = NULL;
	errno = 0;
	long v = strtol(token, &end, 10);
	if (errno != 0 || end == token || *end != '\0' || v < -32768 || v > 32767)
		return -1;
	*out = (int16_t)v;
	return 0;
}

static int parse_row(char *line, dfone_cal_table_entry *entry)
{
	char *tokens[24] = {0};
	size_t token_count = 0;
	char *saveptr = NULL;

	for (char *tok = strtok_r(line, " \t\r\n", &saveptr);
	     tok && token_count < sizeof(tokens) / sizeof(tokens[0]);
	     tok = strtok_r(NULL, " \t\r\n", &saveptr)) {
		tokens[token_count++] = tok;
	}

	if (token_count == 0 || tokens[0][0] == '#')
		return 1;
	if (token_count != 9 && token_count != 23)
		return -1;

	uint64_t parsed = 0;
	if (parse_u64_token(tokens[0], &parsed) != 0 || parsed > UINT32_MAX)
		return -1;
	entry->sample_rate_hz = (uint32_t)parsed;

	if (parse_u64_token(tokens[1], &entry->rx_lo_hz) != 0)
		return -1;

	const size_t phase_offset = token_count == 9 ? 2 : 16;
	for (size_t i = 0; i < DFONE_CAL_TABLE_PHASE_COUNT; ++i) {
		if (parse_i16_token(tokens[phase_offset + i], &entry->switch_phase_delta[i]) != 0)
			return -1;
	}
	return 0;
}

int dfone_cal_table_init(dfone_cal_table *table, const char *path)
{
	if (!table)
		return -1;

	memset(table, 0, sizeof(*table));
	if (pthread_mutex_init(&table->mutex, NULL) != 0)
		return -1;

	snprintf(table->path,
		 sizeof(table->path),
		 "%s",
		 path && path[0] ? path : DFONE_CAL_TABLE_DEFAULT_PATH);
	table->initialized = true;
	return 0;
}

void dfone_cal_table_destroy(dfone_cal_table *table)
{
	if (!table || !table->initialized)
		return;

	pthread_mutex_lock(&table->mutex);
	free(table->entries);
	table->entries = NULL;
	table->count = 0;
	table->capacity = 0;
	pthread_mutex_unlock(&table->mutex);
	pthread_mutex_destroy(&table->mutex);
	table->initialized = false;
}

int dfone_cal_table_reload(dfone_cal_table *table)
{
	if (!table || !table->initialized)
		return -1;

	FILE *fp = fopen(table->path, "r");
	if (!fp)
		return -1;

	dfone_cal_table_entry *loaded = NULL;
	size_t loaded_count = 0;
	size_t loaded_capacity = 0;
	char line[k_line_len];
	int ret = 0;

	while (fgets(line, sizeof(line), fp)) {
		dfone_cal_table_entry entry;
		const int row_ret = parse_row(line, &entry);
		if (row_ret > 0)
			continue;
		if (row_ret < 0) {
			ret = -1;
			break;
		}
		if (upsert_entry(&loaded, &loaded_count, &loaded_capacity, &entry) != 0) {
			ret = -1;
			break;
		}
	}

	if (ferror(fp))
		ret = -1;
	fclose(fp);

	if (ret == 0) {
		pthread_mutex_lock(&table->mutex);
		free(table->entries);
		table->entries = loaded;
		table->count = loaded_count;
		table->capacity = loaded_capacity;
		pthread_mutex_unlock(&table->mutex);
		printf("loaded board calibration table entries=%zu path=%s\r\n",
		       loaded_count,
		       table->path);
	} else {
		free(loaded);
	}

	return ret;
}

int dfone_cal_table_find(dfone_cal_table *table,
			 uint32_t sample_rate_hz,
			 uint64_t rx_lo_hz,
			 int16_t phase[DFONE_CAL_TABLE_PHASE_COUNT],
			 dfone_cal_table_entry *matched_entry,
			 uint64_t *matched_delta_hz)
{
	if (!table || !table->initialized || !phase)
		return -1;

	const dfone_cal_table_entry *best = NULL;
	uint64_t best_delta = UINT64_MAX;

	pthread_mutex_lock(&table->mutex);
	for (size_t i = 0; i < table->count; ++i) {
		const dfone_cal_table_entry *candidate = &table->entries[i];
		if (candidate->sample_rate_hz != sample_rate_hz)
			continue;
		const uint64_t delta = abs_delta_u64(candidate->rx_lo_hz, rx_lo_hz);
		if (!best || delta < best_delta) {
			best = candidate;
			best_delta = delta;
		}
	}

	if (!best) {
		uint64_t best_sample_rate_delta = UINT64_MAX;
		for (size_t i = 0; i < table->count; ++i) {
			const dfone_cal_table_entry *candidate = &table->entries[i];
			const uint64_t freq_delta = abs_delta_u64(candidate->rx_lo_hz, rx_lo_hz);
			const uint64_t sample_rate_delta =
				abs_delta_u32(candidate->sample_rate_hz, sample_rate_hz);
			if (!best || freq_delta < best_delta ||
			    (freq_delta == best_delta && sample_rate_delta < best_sample_rate_delta)) {
				best = candidate;
				best_delta = freq_delta;
				best_sample_rate_delta = sample_rate_delta;
			}
		}
	}

	if (!best) {
		pthread_mutex_unlock(&table->mutex);
		return -1;
	}

	for (size_t i = 0; i < DFONE_CAL_TABLE_PHASE_COUNT; ++i)
		phase[i] = best->switch_phase_delta[i];
	if (matched_entry)
		*matched_entry = *best;
	if (matched_delta_hz)
		*matched_delta_hz = best_delta;

	pthread_mutex_unlock(&table->mutex);
	return 0;
}

size_t dfone_cal_table_count(dfone_cal_table *table)
{
	if (!table || !table->initialized)
		return 0;

	pthread_mutex_lock(&table->mutex);
	const size_t count = table->count;
	pthread_mutex_unlock(&table->mutex);
	return count;
}
