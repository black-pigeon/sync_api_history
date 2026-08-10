#ifndef   __QEC_TRACKING_TASK_H
#define   __QEC_TRACKING_TASK_H

#include "platform.h"

int qec_tracking_action_start(rf_chip_phy_t *phy, int chn, int tracking_dbfs_th);
int qec_tracking_action_stop(rf_chip_phy_t *phy, int chn);
int qec_tracking_action_restart(rf_chip_phy_t *phy, int chn, int tracking_dbfs_th);

#endif //__QEC_TRACKING_TASK_H

