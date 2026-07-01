#ifndef __SYSPLL_CALC_H__
#define __SYSPLL_CALC_H__

#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#define MAX_CONFIGS 64

typedef struct {
    const char* name;
    double target_bw;
    int rx_osr;
    int tx_osr;
} BandwidthProfile;

typedef struct {
    int j;
    double fvco;
    int m;
    int m_hex;
    int n;
    int n_hex;
    double delta;
} Config;

typedef struct {
    int key;
    int value;
} OptionMap;



int get_div_code(int key);

int gcd(int a, int b);


int get_syspll_calc_parameter(unsigned long bb_sample_rate, unsigned long *bandwidth, short *bw_index, 
                                uint64_t *sys_fvco, unsigned char *dac_syspll_lo_div, unsigned char *adc_syspll_lo_div);

#endif