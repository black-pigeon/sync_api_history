#ifndef DFONE_CAL_TABLE_SERVICE_H
#define DFONE_CAL_TABLE_SERVICE_H

#include <signal.h>

#define DFONE_CAL_TABLE_SERVICE_PORT 49310

typedef void (*dfone_cal_table_service_updated_cb)(const char *path, void *ctx);

int dfone_cal_table_service_start(volatile sig_atomic_t *keep_running,
				  int port,
				  dfone_cal_table_service_updated_cb updated_cb,
				  void *updated_ctx);

#endif
