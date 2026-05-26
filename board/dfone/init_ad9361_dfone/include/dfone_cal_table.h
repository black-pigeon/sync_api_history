#ifndef DFONE_CAL_TABLE_H
#define DFONE_CAL_TABLE_H

#include <limits.h>
#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define DFONE_CAL_TABLE_PHASE_COUNT 7
#define DFONE_CAL_TABLE_DEFAULT_PATH "/etc/dfone/calibration/dfone_calibration_table.txt"

typedef struct dfone_cal_table_entry {
	uint32_t sample_rate_hz;
	uint64_t rx_lo_hz;
	int16_t switch_phase_delta[DFONE_CAL_TABLE_PHASE_COUNT];
} dfone_cal_table_entry;

typedef struct dfone_cal_table {
	pthread_mutex_t mutex;
	char path[PATH_MAX];
	dfone_cal_table_entry *entries;
	size_t count;
	size_t capacity;
	bool initialized;
} dfone_cal_table;

int dfone_cal_table_init(dfone_cal_table *table, const char *path);
void dfone_cal_table_destroy(dfone_cal_table *table);
int dfone_cal_table_reload(dfone_cal_table *table);
int dfone_cal_table_find(dfone_cal_table *table,
			 uint32_t sample_rate_hz,
			 uint64_t rx_lo_hz,
			 int16_t phase[DFONE_CAL_TABLE_PHASE_COUNT],
			 dfone_cal_table_entry *matched_entry,
			 uint64_t *matched_delta_hz);
size_t dfone_cal_table_count(dfone_cal_table *table);

#endif
