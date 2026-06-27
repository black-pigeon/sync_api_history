#ifndef _CHDR_TEMP_H
#define _CHDR_TEMP_H

#include <stdint.h>

typedef struct
{
    double a4;
    double a3;
    double a2;
    double a1;
    double a0;
} temp_calibration_coeffs;

typedef struct
{
    uint32_t base_addr;
    uint32_t mem_size;
    volatile uint32_t *mem_map;
    int fd;
    int initialized;
} temp_sensor;

int temp_sensor_init(temp_sensor *device, uint32_t base_addr, uint32_t mem_size);
void temp_sensor_exit(temp_sensor *device);
double temp_sensor_get_celsius(temp_sensor *device);

double chip_temp_get_celsius(void);
void chip_temp_cleanup(void);

#endif
