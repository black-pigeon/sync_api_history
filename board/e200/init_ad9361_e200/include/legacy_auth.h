#ifndef LEGACY_AUTH_H
#define LEGACY_AUTH_H

#include "axi_sdr_ctrl.h"

#include <stdint.h>

#define LEGACY_AUTH_SERIAL_LEN 32u
#define LEGACY_AUTH_VERSION_LEN 8u

int legacy_auth_check(axi_sdr_ctrl *sdr_ctrl,
                      uint8_t serial[LEGACY_AUTH_SERIAL_LEN],
                      uint8_t version[LEGACY_AUTH_VERSION_LEN]);

int legacy_auth_program(axi_sdr_ctrl *sdr_ctrl,
                        const uint8_t version[LEGACY_AUTH_VERSION_LEN],
                        uint8_t serial[LEGACY_AUTH_SERIAL_LEN]);

#endif
