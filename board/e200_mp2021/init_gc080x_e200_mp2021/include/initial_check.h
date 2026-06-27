#ifndef INITIAL_CHECK_H
#define INITIAL_CHECK_H

#include "axi_sdr_ctrl.h"

#include <stdint.h>

int check_device_id(axi_sdr_ctrl *sdr_ctrl, int *rf_version);

#endif
