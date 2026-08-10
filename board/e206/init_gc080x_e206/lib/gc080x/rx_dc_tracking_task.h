#ifndef   __QEC_TRACKING_TASK_H
#define   __QEC_TRACKING_TASK_H

#include "platform.h"

int rx_dc_tracking_action_start(rf_chip_phy_t *phy, int chn, int tia, int debug);
int rx_dc_tracking_action_stop(rf_chip_phy_t *phy, int chn);
int rx_dc_tracking_action_restart(rf_chip_phy_t *phy, int chn, int tia, int debug);
void *rx1_dc_tracking_task(void *arg);
void *rx2_dc_tracking_task(void *arg);

#endif //__QEC_TRACKING_TASK_H

