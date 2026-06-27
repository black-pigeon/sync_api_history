#include "./e100_rf_profiles.h"

#include <stddef.h>

#define E100_ARRAY_SIZE(arr)                  (sizeof(arr) / sizeof((arr)[0]))
#define E100_RF_MAX_GROUP_PROFILES            9u

#if defined(__GNUC__)
#define E100_MAYBE_UNUSED                   __attribute__((unused))
#else
#define E100_MAYBE_UNUSED
#endif

/*
 * FIR coefficient LUTs and custom filters.
 *
 * This file is the boundary between the application server and the GC080x /
 * FPGA hardware. The large tables below are part of that boundary: they define
 * the per-base-rate FIR profiles that are loaded into GC080x during
 * initialization or cross-group reconfiguration.
 */
static const int16_t E100_MAYBE_UNUSED fir_coeff_lut_rx_lte1p4m[64] =
{
2, 2, 0, -4, -6, -3, 4, 8,
3, -8, -15, -9, 8, 19, 10, -14,
-30, -18, 17, 42, 27, -23, -63, -47,
20, 78, 64, -21, -97, -78, 37, 144,
128, -19, -165, -153, 36, 233, 228, -20,
-301, -330, -33, 343, 423, 75, -411, -552,
-137, 498, 722, 209, -662, -1048, -420, 816,
1509, 744, -1155, -2556, -1632, 2111, 7139, 10710
};


static const int16_t E100_MAYBE_UNUSED fir_coeff_lut_tx_lte1p4m[64] =
{
1, 1, 1, -1, -3, -4, 0, 4,
7, 4, -5, -12, -10, 1, 15, 19,
7, -16, -31, -21, 11, 41, 42, 4,
-47, -67, -31, 41, 92, 71, -18, -110,
-122, -27, 111, 177, 98, -83, -225, -193,
16, 250, 305, 99, -234, -422, -270, 151,
520, 499, 25, -573, -788, -337, 537, 1156,
881, -325, -1688, -1996, -381, 2994, 6843, 9396
};


static const int16_t E100_MAYBE_UNUSED fir_coeff_lut_rx_lte3m[64] =
{
-1, -1, 2, 4, 2, -4, -6, -2,
6, 6, -5, -16, -9, 12, 24, 7,
-25, -32, 1, 38, 27, -29, -65, -24,
58, 81, 3, -90, -74, 53, 141, 60,
-117, -170, -2, 209, 192, -69, -271, -135,
212, 338, 26, -395, -388, 113, 531, 299,
-387, -681, -99, 763, 797, -251, -1243, -832,
807, 1803, 571, -2010, -2834, 509, 6902, 12047
};


static const int16_t E100_MAYBE_UNUSED fir_coeff_lut_tx_lte3m[64] =
{
-1, 4, 7, 6, -3, -9, -5, 8,
14, 3, -16, -19, 3, 28, 22, -15,
-41, -18, 34, 54, 6, -61, -62, 18,
90, 57, -58, -120, -37, 110, 141, -5,
-170, -140, 78, 234, 113, -175, -285, -44,
292, 304, -79, -426, -281, 253, 550, 184,
-485, -642, 15, 787, 685, -344, -1151, -608,
918, 1650, 303, -2092, -2625, 775, 6907, 11755
};



static const int16_t E100_MAYBE_UNUSED fir_coeff_lut_rx_lte5m[64] =
{
-2, -9, -8, -3, 7, 12, 6, -8,
-19, -14, 7, 27, 24, -5, -37, -41,
-4, 45, 60, 17, -53, -85, -39, 57,
115, 70, -54, -147, -111, 42, 183, 168,
-15, -214, -234, -25, 246, 321, 94, -261,
-415, -181, 274, 539, 320, -250, -669, -497,
203, 835, 761, -88, -1029, -1145, -126, 1292,
1791, 582, -1708, -3199, -2034, 2126, 7542, 11335
};

static const int16_t E100_MAYBE_UNUSED fir_coeff_lut_tx_lte5m[64] =
{
-2, -6, -6, -2, 5, 9, 5, -6,
-14, -10, 6, 20, 18, -3, -27, -29,
-2, 33, 43, 12, -39, -61, -27, 42,
83, 49, -41, -107, -80, 32, 132, 120,
-14, -157, -169, -16, 178, 228, 61, -196,
-302, -127, 202, 387, 221, -192, -486, -349,
163, 608, 532, -96, -763, -808, -38, 978,
1271, 312, -1353, -2265, -1041, 2501, 6943, 10012
};


static const int16_t E100_MAYBE_UNUSED fir_coeff_lut_rx_lte10m[64] =
{
3, -2, -7, -10, -6, 5, 13, 10,
-6, -21, -18, 5, 29, 29, -2, -40,
-45, -4, 50, 64, 14, -62, -90, -30,
74, 122, 53, -84, -159, -84, 93, 206,
129, -93, -257, -184, 91, 320, 262, -73,
-386, -355, 45, 468, 484, 10, -555, -650,
-96, 657, 875, 235, -778, -1202, -471, 925,
1701, 866, -1215, -2784, -1890, 1989, 7236, 10968
};

static const int16_t E100_MAYBE_UNUSED fir_coeff_lut_tx_lte10m[64] =
{
2, -2, -6, -8, -5, 4, 11, 8,
-5, -17, -14, 4, 24, 23, -3, -32,
-35, -2, 42, 51, 10, -52, -72, -21,
63, 98, 39, -72, -130, -65, 79, 167,
99, -84, -212, -145, 82, 262, 203, -74,
-322, -280, 57, 393, 384, -20, -474, -521,
-38, 575, 711, 136, -704, -993, -301, 896,
1477, 638, -1219, -2494, -1486, 2201, 7058, 10482
};


static const int16_t E100_MAYBE_UNUSED fir_coeff_lut_rx_lte20m[64] =
{
    3,      -2,      -8,     -11,      -6,       5,      14,      10,      -6,     -21,     -19,       4,      29,      29,      -2,     -40,
    -45,      -5,      50,      65,      14,     -63,     -91,     -31,      74,     123,      54,     -84,    -161,     -86,      92,     207,
    131,     -92,    -259,    -187,      89,     322,     266,     -70,    -387,    -361,      40,     467,     489,      17,    -552,    -655,
-105,     651,     880,     248,    -767,   -1205,    -492,     898,    1690,     888,   -1159,   -2712,   -1839,    1991,    7179,   10872
};
uint8_t rx_fir_coeff_num_lte20m = sizeof(fir_coeff_lut_rx_lte20m) / sizeof(fir_coeff_lut_rx_lte20m[0])*2;

static const int16_t E100_MAYBE_UNUSED fir_coeff_lut_tx_lte20m[64] =
{
    2,       1,      -1,      -5,      -5,      -1,       5,       8,       2,      -8,     -14,      -5,      12,      21,      10,     -15,
    -31,     -17,      19,      44,      28,     -22,     -61,     -43,      25,      81,      62,     -27,    -107,     -89,      26,     136,
    123,     -22,    -171,    -168,      12,     212,     223,       2,    -261,    -296,     -27,     319,     391,      65,    -389,    -517,
-122,     479,     695,     216,    -597,    -956,    -365,     788,    1420,     677,   -1117,   -2405,   -1461,    2167,    7003,   10430
};
uint8_t tx_fir_coeff_num_lte20m = sizeof(fir_coeff_lut_tx_lte20m) / sizeof(fir_coeff_lut_tx_lte20m[0])*2;


static const int16_t E100_MAYBE_UNUSED fir_coeff_lut_rx_lte40m[64] =
{
-4, 1, 7, 11, 7, -5, -13, -7,
11, 22, 11, -18, -34, -15, 26, 48,
20, -39, -67, -25, 56, 91, 31, -77,
-120, -35, 106, 155, 38, -144, -198, -39,
191, 247, 36, -251, -306, -28, 328, 377,
15, -423, -463, 5, 544, 567, -38, -705,
-705, 78, 914, 885, -140, -1217, -1158, 216,
1669, 1583, -372, -2527, -2350, 1344, 7020, 11256
};

static const int16_t E100_MAYBE_UNUSED fir_coeff_lut_tx_lte40m[64] =
{
-5, 2, 10, 15, 8, -9, -19, -9,
16, 32, 15, -25, -47, -20, 37, 67,
27, -55, -93, -34, 78, 125, 40, -109,
-165, -45, 150, 213, 47, -203, -270, -45,
272, 341, 41, -356, -422, -28, 463, 518,
5, -598, -633, 34, 776, 779, -89, -1012,
-970, 167, 1337, 1241, -271, -1816, -1676, 396,
2597, 2544, -338, -3760, -4131, 337, 7675, 13251
};


static const int16_t E100_MAYBE_UNUSED fir_coeff_lut_rx_lte60m[64] =
{
3, -3, -8, -11, -11, -3, 9, 18,
18, 5, -15, -30, -29, -6, 27, 49,
42, 4, -46, -76, -60, 1, 74, 111,
79, -13, -114, -157, -99, 37, 173, 216,
121, -73, -250, -289, -140, 127, 352, 377,
152, -211, -492, -490, -160, 328, 676, 629,
154, -506, -943, -828, -139, 774, 1346, 1124,
80, -1280, -2105, -1621, 432, 3576, 6741, 8719
};

static const int16_t E100_MAYBE_UNUSED fir_coeff_lut_tx_lte60m[64] =
{
-8, -11, -11, -4, 7, 17, 18, 7,
-12, -30, -33, -14, 21, 52, 57, 26,
-30, -80, -89, -41, 45, 121, 136, 66,
-61, -174, -197, -98, 82, 244, 279, 142,
-108, -333, -385, -200, 142, 452, 526, 279,
-185, -610, -721, -395, 234, 823, 995, 572,
-286, -1121, -1408, -867, 330, 1580, 2138, 1524,
-143, -2104, -3257, -2681, -136, 3730, 7589, 9988
};


static const int16_t E100_MAYBE_UNUSED fir_coeff_lut_rx_lte80m[64] =
{
10, -13, -28, -35, -21, 8, 29, 22,
-11, -40, -34, 8, 50, 48, -4, -62,
-68, -5, 73, 90, 17, -85, -118, -35,
96, 151, 61, -104, -187, -92, 112, 232,
136, -110, -277, -186, 109, 338, 260, -90,
-394, -339, 73, 475, 458, -26, -556, -601,
-35, 669, 811, 141, -812, -1119, -312, 1041,
1660, 649, -1519, -3031, -1975, 2086, 7468, 11267
};


static const int16_t E100_MAYBE_UNUSED fir_coeff_lut_tx_lte80m[64] =
{
4, -4, -13, -19, -11, 8, 24, 18,
-9, -35, -31, 8, 50, 50, -3, -67,
-76, -7, 87, 111, 24, -107, -155, -50,
130, 212, 93, -145, -278, -150, 155, 354,
224, -161, -449, -329, 146, 549, 459, -114,
-662, -623, 61, 800, 847, 38, -951, -1144,
-201, 1127, 1561, 489, -1306, -2153, -980, 1506,
3143, 2087, -1353, -4500, -4157, 779, 8066, 13398
};


static const int16_t E100_MAYBE_UNUSED fir_coeff_lut_rx_lte100m[64] =
{
-71, -276, -188, -51, 103, 80, -53, -101,
7, 114, 54, -94, -111, 42, 147, 37,
-141, -119, 86, 177, 0, -199, -113, 156,
215, -51, -266, -95, 238, 238, -130, -339,
-49, 344, 248, -240, -407, 43, 482, 228,
-408, -487, 182, 654, 171, -643, -568, 401,
876, 37, -1007, -639, 815, 1251, -247, -1717,
-766, 1742, 2149, -1081, -4196, -1711, 6694, 14442,
};


static const int16_t E100_MAYBE_UNUSED fir_coeff_lut_tx_lte100m[64] =
{
3, 22, 17, -7, -24, -3, 31, 22,
-30, -46, 15, 68, 17, -78, -61, 67,
112, -26, -151, -43, 165, 136, -133, -231,
47, 301, 95, -312, -267, 237, 429, -72,
-541, -179, 546, 470, -415, -756, 116, 939,
323, -939, -837, 684, 1309, -159, -1611, -603,
1604, 1513, -1152, -2385, 199, 3040, 1363, -3078,
-3405, 2192, 6121, 1194, -7702, -7591, 5752, 20102
};


static const int16_t E100_MAYBE_UNUSED gc080x_fir_coeff_custom_80p0m_bw72m[64] = {
         -1,       1,       2,      -1,      -4,       0,       6,       3,
         -7,      -8,       5,      14,       1,     -18,     -11,      18,
         23,     -12,     -36,      -3,      43,      26,     -41,     -52,
         24,      76,       8,     -88,     -54,      80,     104,     -44,
       -146,     -19,     163,     103,    -143,    -192,      74,     262,
         41,    -288,    -190,     247,     345,    -122,    -468,     -86,
        514,     357,    -441,    -651,     213,     911,     196,   -1059,
       -804,     995,    1654,    -541,   -2952,    -890,    6269,   12978
};


static const int16_t E100_MAYBE_UNUSED gc080x_fir_coeff_custom_20p0m_bw18m[64] = {
         -1,       1,       2,      -1,      -4,       0,       6,       3,
         -7,      -8,       5,      14,       1,     -18,     -11,      18,
         23,     -12,     -36,      -3,      43,      26,     -41,     -52,
         24,      76,       8,     -88,     -54,      80,     104,     -44,
       -146,     -19,     163,     103,    -143,    -192,      74,     262,
         41,    -288,    -190,     247,     345,    -122,    -468,     -86,
        514,     357,    -441,    -651,     213,     911,     196,   -1059,
       -804,     995,    1654,    -541,   -2952,    -890,    6269,   12978
};


static const int16_t E100_MAYBE_UNUSED gc080x_fir_coeff_custom_46p08m_bw40m[64] = {
          1,      -1,      -2,       1,       4,       2,      -5,      -6,
          3,      10,       2,     -13,     -11,      10,      21,       0,
        -27,     -16,      25,      36,      -9,     -50,     -19,      51,
         54,     -29,     -84,     -15,      93,      73,     -68,    -128,
          5,     155,      86,    -133,    -180,      51,     242,      83,
       -236,    -237,     138,     361,      50,    -396,    -294,     296,
        525,     -41,    -656,    -344,     593,     784,    -264,   -1160,
       -381,    1311,    1381,   -1001,   -2905,    -401,    6466,   12583
};

static const int16_t E100_MAYBE_UNUSED gc080x_fir_coeff_custom_11p52m_bw10m[64] = {
          1,      -1,      -2,       1,       4,       2,      -5,      -6,
          3,      10,       2,     -13,     -11,      10,      21,       0,
        -27,     -16,      25,      36,      -9,     -50,     -19,      51,
         54,     -29,     -84,     -15,      93,      73,     -68,    -128,
          5,     155,      86,    -133,    -180,      51,     242,      83,
       -236,    -237,     138,     361,      50,    -396,    -294,     296,
        525,     -41,    -656,    -344,     593,     784,    -264,   -1160,
       -381,    1311,    1381,   -1001,   -2905,    -401,    6466,   12583
};

static const int16_t E100_MAYBE_UNUSED gc080x_fir_coeff_custom_16p0m_bw14m[64] = {
          1,       0,      -2,      -1,       3,       4,      -2,      -7,
         -2,       9,       8,      -8,     -16,       1,      21,      12,
        -20,     -27,      10,      40,      11,     -44,     -40,      31,
         67,       0,     -81,     -47,      71,      98,     -29,    -134,
        -42,     136,     127,     -88,    -201,     -10,     231,     143,
       -191,    -277,      67,     364,     128,    -357,    -355,     221,
        548,      51,    -630,    -425,     522,     830,    -165,   -1154,
       -479,    1252,    1449,    -904,   -2922,    -508,    6426,   12670
};

#define E100_SAMPLE_RATE_1P92M         1920000u
#define E100_SAMPLE_RATE_2P00M         2000000u
#define E100_SAMPLE_RATE_3P84M         3840000u
#define E100_SAMPLE_RATE_4P00M         4000000u
#define E100_SAMPLE_RATE_5P00M         5000000u
#define E100_SAMPLE_RATE_5P76M         5760000u
#define E100_SAMPLE_RATE_7P68M         7680000u
#define E100_SAMPLE_RATE_8P00M         8000000u
#define E100_SAMPLE_RATE_10P00M       10000000u
#define E100_SAMPLE_RATE_11P52M       11520000u
#define E100_SAMPLE_RATE_15P36M       15360000u
#define E100_SAMPLE_RATE_16P00M       16000000u
#define E100_SAMPLE_RATE_20P00M       20000000u
#define E100_SAMPLE_RATE_23P04M       23040000u
#define E100_SAMPLE_RATE_30P72M       30720000u
#define E100_SAMPLE_RATE_32P00M       32000000u
#define E100_SAMPLE_RATE_40P00M       40000000u
#define E100_SAMPLE_RATE_46P08M       46080000u
#define E100_SAMPLE_RATE_61P44M       61440000u
#define E100_SAMPLE_RATE_64P00M       64000000u
#define E100_SAMPLE_RATE_80P00M       80000000u
#define E100_SAMPLE_RATE_122P88M     122880000u
#define E100_ACTIVE_BW_INDEX                0u

#define E100_BW_SAMPLE_RATE_1P92M         1400000u
#define E100_BW_SAMPLE_RATE_2P00M         1600000u
#define E100_BW_SAMPLE_RATE_3P84M         3456000u
#define E100_BW_SAMPLE_RATE_4P00M         3600000u
#define E100_BW_SAMPLE_RATE_5P00M         4500000u
#define E100_BW_SAMPLE_RATE_5P76M         5184000u
#define E100_BW_SAMPLE_RATE_7P68M         6912000u
#define E100_BW_SAMPLE_RATE_8P00M         7200000u
#define E100_BW_SAMPLE_RATE_10P00M        9000000u
#define E100_BW_SAMPLE_RATE_11P52M       10368000u
#define E100_BW_SAMPLE_RATE_15P36M       13824000u
#define E100_BW_SAMPLE_RATE_16P00M       14400000u
#define E100_BW_SAMPLE_RATE_20P00M       18000000u
#define E100_BW_SAMPLE_RATE_23P04M       20736000u
#define E100_BW_SAMPLE_RATE_30P72M       27648000u
#define E100_BW_SAMPLE_RATE_32P00M       28800000u
#define E100_BW_SAMPLE_RATE_40P00M       36000000u
#define E100_BW_SAMPLE_RATE_46P08M       41472000u
#define E100_BW_SAMPLE_RATE_61P44M       55296000u
#define E100_BW_SAMPLE_RATE_64P00M       57600000u
#define E100_BW_SAMPLE_RATE_80P00M       72000000u
/*
 * 122.88 MSPS would map to 110.592 MHz at 0.9 * Fs, but V25 efuse bandwidth
 * validation can cap this chip family at 100 MHz.
 */
#define E100_BW_SAMPLE_RATE_122P88M     100000000u

#define E100_RF_TAP_BYTES(coeff) \
    (sizeof(coeff) / sizeof((coeff)[0]) * 2u)
#define E100_RF_PROFILE(rate, bw, rx_coeff, tx_coeff) \
    { rate, bw, bw, rx_coeff, E100_RF_TAP_BYTES(rx_coeff), tx_coeff, E100_RF_TAP_BYTES(tx_coeff) }
#define E100_RF_WIDEBAND_PROFILE(rate, bw) \
    E100_RF_PROFILE(rate, bw, gc080x_fir_coeff_custom_80p0m_bw72m, gc080x_fir_coeff_custom_80p0m_bw72m)

/*
 * Per-rate FIR/bandwidth selection.
 *
 * The default is the wideband custom_80 profile plus the per-rate bandwidth
 * above. To tune one rate independently, change only that rate's macro to
 * E100_RF_PROFILE(rate, bandwidth_hz, rx_coeff, tx_coeff).
 */
#define E100_RF_PROFILE_122P88M \
    E100_RF_WIDEBAND_PROFILE(E100_SAMPLE_RATE_122P88M, E100_BW_SAMPLE_RATE_122P88M)
#define E100_RF_PROFILE_80P00M \
    E100_RF_WIDEBAND_PROFILE(E100_SAMPLE_RATE_80P00M, E100_BW_SAMPLE_RATE_80P00M)
#define E100_RF_PROFILE_64P00M \
    E100_RF_WIDEBAND_PROFILE(E100_SAMPLE_RATE_64P00M, E100_BW_SAMPLE_RATE_64P00M)
#define E100_RF_PROFILE_61P44M \
    E100_RF_WIDEBAND_PROFILE(E100_SAMPLE_RATE_61P44M, E100_BW_SAMPLE_RATE_61P44M)
#define E100_RF_PROFILE_46P08M \
    E100_RF_WIDEBAND_PROFILE(E100_SAMPLE_RATE_46P08M, E100_BW_SAMPLE_RATE_46P08M)
#define E100_RF_PROFILE_40P00M \
    E100_RF_WIDEBAND_PROFILE(E100_SAMPLE_RATE_40P00M, E100_BW_SAMPLE_RATE_40P00M)
#define E100_RF_PROFILE_32P00M \
    E100_RF_WIDEBAND_PROFILE(E100_SAMPLE_RATE_32P00M, E100_BW_SAMPLE_RATE_32P00M)
#define E100_RF_PROFILE_30P72M \
    E100_RF_WIDEBAND_PROFILE(E100_SAMPLE_RATE_30P72M, E100_BW_SAMPLE_RATE_30P72M)
#define E100_RF_PROFILE_23P04M \
    E100_RF_WIDEBAND_PROFILE(E100_SAMPLE_RATE_23P04M, E100_BW_SAMPLE_RATE_23P04M)
#define E100_RF_PROFILE_20P00M \
    E100_RF_WIDEBAND_PROFILE(E100_SAMPLE_RATE_20P00M, E100_BW_SAMPLE_RATE_20P00M)
#define E100_RF_PROFILE_16P00M \
    E100_RF_WIDEBAND_PROFILE(E100_SAMPLE_RATE_16P00M, E100_BW_SAMPLE_RATE_16P00M)
#define E100_RF_PROFILE_15P36M \
    E100_RF_WIDEBAND_PROFILE(E100_SAMPLE_RATE_15P36M, E100_BW_SAMPLE_RATE_15P36M)
#define E100_RF_PROFILE_11P52M \
    E100_RF_WIDEBAND_PROFILE(E100_SAMPLE_RATE_11P52M, E100_BW_SAMPLE_RATE_11P52M)
#define E100_RF_PROFILE_10P00M \
    E100_RF_WIDEBAND_PROFILE(E100_SAMPLE_RATE_10P00M, E100_BW_SAMPLE_RATE_10P00M)
#define E100_RF_PROFILE_8P00M \
    E100_RF_WIDEBAND_PROFILE(E100_SAMPLE_RATE_8P00M, E100_BW_SAMPLE_RATE_8P00M)
#define E100_RF_PROFILE_7P68M \
    E100_RF_WIDEBAND_PROFILE(E100_SAMPLE_RATE_7P68M, E100_BW_SAMPLE_RATE_7P68M)
#define E100_RF_PROFILE_5P76M \
    E100_RF_WIDEBAND_PROFILE(E100_SAMPLE_RATE_5P76M, E100_BW_SAMPLE_RATE_5P76M)
#define E100_RF_PROFILE_5P00M \
    E100_RF_WIDEBAND_PROFILE(E100_SAMPLE_RATE_5P00M, E100_BW_SAMPLE_RATE_5P00M)
#define E100_RF_PROFILE_4P00M \
    E100_RF_WIDEBAND_PROFILE(E100_SAMPLE_RATE_4P00M, E100_BW_SAMPLE_RATE_4P00M)
#define E100_RF_PROFILE_3P84M \
    E100_RF_WIDEBAND_PROFILE(E100_SAMPLE_RATE_3P84M, E100_BW_SAMPLE_RATE_3P84M)
#define E100_RF_PROFILE_2P00M \
    E100_RF_WIDEBAND_PROFILE(E100_SAMPLE_RATE_2P00M, E100_BW_SAMPLE_RATE_2P00M)
#define E100_RF_PROFILE_1P92M \
    E100_RF_PROFILE(E100_SAMPLE_RATE_1P92M, E100_BW_SAMPLE_RATE_1P92M, fir_coeff_lut_rx_lte1p4m, fir_coeff_lut_tx_lte1p4m)

typedef struct e100_rf_bw_group {
    uint8_t profile_count;
    uint32_t sample_rates[E100_RF_MAX_GROUP_PROFILES];
} e100_rf_bw_group_t;

static const e100_rf_base_profile_t e100_rf_base_profiles[E100_LVDS_PROFILE_NUM] =
{
    E100_RF_PROFILE_122P88M,
    E100_RF_PROFILE_80P00M,
    E100_RF_PROFILE_64P00M,
    E100_RF_PROFILE_61P44M,
    E100_RF_PROFILE_46P08M,
    E100_RF_PROFILE_40P00M,
    E100_RF_PROFILE_32P00M,
    E100_RF_PROFILE_30P72M,
    E100_RF_PROFILE_23P04M,
    E100_RF_PROFILE_20P00M,
    E100_RF_PROFILE_16P00M,
    E100_RF_PROFILE_15P36M,
    E100_RF_PROFILE_11P52M,
    E100_RF_PROFILE_10P00M,
    E100_RF_PROFILE_8P00M,
    E100_RF_PROFILE_7P68M,
    E100_RF_PROFILE_5P76M,
    E100_RF_PROFILE_5P00M,
    E100_RF_PROFILE_4P00M,
    E100_RF_PROFILE_3P84M,
    E100_RF_PROFILE_2P00M,
    E100_RF_PROFILE_1P92M
};

static const e100_rf_bw_group_t e100_rf_bw_groups[] =
{
    {7u, {E100_SAMPLE_RATE_122P88M, E100_SAMPLE_RATE_61P44M, E100_SAMPLE_RATE_30P72M, E100_SAMPLE_RATE_15P36M, E100_SAMPLE_RATE_7P68M, E100_SAMPLE_RATE_3P84M, E100_SAMPLE_RATE_1P92M}},
    {4u, {E100_SAMPLE_RATE_46P08M, E100_SAMPLE_RATE_23P04M, E100_SAMPLE_RATE_11P52M, E100_SAMPLE_RATE_5P76M}},
    {5u, {E100_SAMPLE_RATE_80P00M, E100_SAMPLE_RATE_40P00M, E100_SAMPLE_RATE_20P00M, E100_SAMPLE_RATE_10P00M, E100_SAMPLE_RATE_5P00M}},
    {6u, {E100_SAMPLE_RATE_64P00M, E100_SAMPLE_RATE_32P00M, E100_SAMPLE_RATE_16P00M, E100_SAMPLE_RATE_8P00M, E100_SAMPLE_RATE_4P00M, E100_SAMPLE_RATE_2P00M}}
};

size_t e100_rf_profile_count(void)
{
    return E100_ARRAY_SIZE(e100_rf_base_profiles);
}

const e100_rf_base_profile_t *e100_rf_profile_at(size_t index)
{
    if (index >= E100_ARRAY_SIZE(e100_rf_base_profiles)) {
        return NULL;
    }

    return &e100_rf_base_profiles[index];
}

int e100_rf_profile_index_from_sample_rate(uint32_t sample_rate_hz, uint8_t *profile_index)
{
    uint8_t i;

    if (profile_index == NULL) {
        return -1;
    }

    for (i = 0; i < (uint8_t)E100_ARRAY_SIZE(e100_rf_base_profiles); ++i) {
        if (e100_rf_base_profiles[i].sample_rate_hz == sample_rate_hz) {
            *profile_index = i;
            return 0;
        }
    }

    return -1;
}

const e100_rf_base_profile_t *e100_rf_find_base_profile(uint32_t sample_rate_hz)
{
    uint8_t profile_index;

    if (e100_rf_profile_index_from_sample_rate(sample_rate_hz, &profile_index) != 0) {
        return NULL;
    }

    return &e100_rf_base_profiles[profile_index];
}

int e100_rf_group_for_sample_rate(uint32_t sample_rate_hz, uint8_t *group_index, uint8_t *bw_index)
{
    uint8_t i;
    uint8_t j;

    if (group_index == NULL || bw_index == NULL) {
        return -1;
    }

    for (i = 0; i < (uint8_t)E100_ARRAY_SIZE(e100_rf_bw_groups); ++i) {
        for (j = 0; j < e100_rf_bw_groups[i].profile_count; ++j) {
            if (e100_rf_bw_groups[i].sample_rates[j] == sample_rate_hz) {
                *group_index = i;
                *bw_index = j;
                return 0;
            }
        }
    }

    return -1;
}

int e100_rf_configure_bw_group_profiles(e100_rf_adapter_t *adapter, uint8_t group_index)
{
    const e100_rf_bw_group_t *group;
    uint8_t i;

    if (adapter == NULL || group_index >= E100_ARRAY_SIZE(e100_rf_bw_groups)) {
        return -1;
    }

    group = &e100_rf_bw_groups[group_index];
    if (group->profile_count > MAX_BW_NUM) {
        return -1;
    }

    adapter->phy.config.cfg_basic.bw_num = group->profile_count;

    for (i = 0; i < group->profile_count; ++i) {
        const e100_rf_base_profile_t *profile = e100_rf_find_base_profile(group->sample_rates[i]);

        if (profile == NULL) {
            return -1;
        }

        adapter->phy.config.cfg_basic.bw_cfg[i].bb_sample_rate = profile->sample_rate_hz;
        adapter->phy.config.cfg_basic.bw_cfg[i].rx_ana_bw_hz = profile->rx_ana_bw_hz;
        adapter->phy.config.cfg_basic.bw_cfg[i].tx_ana_bw_hz = profile->tx_ana_bw_hz;
        adapter->phy.config.cfg_basic.bw_cfg[i].rx_fir_coeff[0] = profile->rx_fir_coeff;
        adapter->phy.config.cfg_basic.bw_cfg[i].rx_fir_coeff[1] = profile->rx_fir_coeff;
        adapter->phy.config.cfg_basic.bw_cfg[i].rx_fir_tap_n = profile->rx_fir_tap_n;
        adapter->phy.config.cfg_basic.bw_cfg[i].tx_fir_coeff[0] = profile->tx_fir_coeff;
        adapter->phy.config.cfg_basic.bw_cfg[i].tx_fir_coeff[1] = profile->tx_fir_coeff;
        adapter->phy.config.cfg_basic.bw_cfg[i].tx_fir_tap_n = profile->tx_fir_tap_n;
    }

    return 0;
}

int e100_rf_configure_single_profile(e100_rf_adapter_t *adapter, uint32_t sample_rate_hz)
{
    const e100_rf_base_profile_t *profile;

    if (adapter == NULL) {
        return -1;
    }

    profile = e100_rf_find_base_profile(sample_rate_hz);
    if (profile == NULL) {
        return -1;
    }

    adapter->phy.config.cfg_basic.bw_num = 1u;
    adapter->phy.config.cfg_basic.init_bw_index = 0u;
    adapter->phy.config.cfg_basic.bw_cfg[0].bb_sample_rate = profile->sample_rate_hz;
    adapter->phy.config.cfg_basic.bw_cfg[0].rx_ana_bw_hz = profile->rx_ana_bw_hz;
    adapter->phy.config.cfg_basic.bw_cfg[0].tx_ana_bw_hz = profile->tx_ana_bw_hz;
    adapter->phy.config.cfg_basic.bw_cfg[0].rx_fir_coeff[0] = profile->rx_fir_coeff;
    adapter->phy.config.cfg_basic.bw_cfg[0].rx_fir_coeff[1] = profile->rx_fir_coeff;
    adapter->phy.config.cfg_basic.bw_cfg[0].rx_fir_tap_n = profile->rx_fir_tap_n;
    adapter->phy.config.cfg_basic.bw_cfg[0].tx_fir_coeff[0] = profile->tx_fir_coeff;
    adapter->phy.config.cfg_basic.bw_cfg[0].tx_fir_coeff[1] = profile->tx_fir_coeff;
    adapter->phy.config.cfg_basic.bw_cfg[0].tx_fir_tap_n = profile->tx_fir_tap_n;

    return 0;
}
