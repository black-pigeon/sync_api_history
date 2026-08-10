#include "qec_common.h"
#include "qec_chip.h"
#include "platform.h"
#include "driver.h"
#include "register.h"
#include "qec_tracking_task.h"

#if LINUX_OS
pthread_mutex_t     qec_track_Lock;
#endif

static int rx_qec_tracking(rf_chip_phy_t *phy, int chn, int g_dbfs_th)
{
    double      mag_ratio;
    double      ph_error ;
    double      mag_ratio_adj;
    double      ph_error_adj ;
    long long usv       ;
    double      usv_db;
    rx_qec_tracking_thread_var *ptrack_thread = (rx_qec_tracking_thread_var *) (&phy->rxqec_track_thread[chn]);

    fn_rx_qec_blind_est(phy, chn, 122880*80, 2, &mag_ratio, &ph_error,&usv);
    usv_db = 10*log10((double)usv);
    
    LOG_MAIN("chn:%d, usv_db: %.3f,  g_dbfs_th: %d\n", chn, usv_db,  g_dbfs_th);
    LOG_MDEBUG(phy, TRX_QEC_CAL, "chn:%d, usv_db: %.3f,  g_dbfs_th: %d\n", chn, usv_db,  g_dbfs_th);
    if(usv_db  > (141.4 + (double)g_dbfs_th ))
    {
        ptrack_thread->thread.tracking_times++;

        mag_ratio_adj = mag_ratio * phy->rx_qec[chn].mag_ratio_adj;
        ph_error_adj  = ph_error + phy->rx_qec[chn].ph_error_adj;
        fn_rx_qec_update_fiiq_coeff(phy, chn, mag_ratio_adj, ph_error_adj);
    } else {
        ptrack_thread->thread.tracking_times = 0;
    }
    
    return 0;
}

static void *rx1_qec_tracking_task(void *arg)
{
    rf_chip_phy_t *phy = (rf_chip_phy_t *)arg;
    rx_qec_tracking_thread_var *ptrack_thread = (rx_qec_tracking_thread_var *) (&phy->rxqec_track_thread[TRX_CHN1]);

    while (!ptrack_thread->thread.need_exit)
    {
        #if LINUX_OS
		pthread_mutex_lock(&qec_track_Lock);
        #endif
		rx_qec_tracking(phy, TRX_CHN1, ptrack_thread->dbfs_threshold);
        #if LINUX_OS
		pthread_mutex_unlock(&qec_track_Lock);
		#endif
        CHIP_SDELAY(1);
    }
}


static void *rx2_qec_tracking_task(void *arg)
{
    rf_chip_phy_t *phy = (rf_chip_phy_t *)arg;
    rx_qec_tracking_thread_var *ptrack_thread = (rx_qec_tracking_thread_var *) (&phy->rxqec_track_thread[TRX_CHN2]);

    while (!ptrack_thread->thread.need_exit)
    {
        #if LINUX_OS
		pthread_mutex_lock(&qec_track_Lock);
        #endif
        rx_qec_tracking(phy, TRX_CHN2, ptrack_thread->dbfs_threshold);
        #if LINUX_OS
		pthread_mutex_unlock(&qec_track_Lock);
		#endif
        CHIP_SDELAY(1);
    }
}

int qec_tracking_action_start(rf_chip_phy_t *phy, int chn, int tracking_dbfs_th)
{
    int ret = 0;
    rx_qec_tracking_thread_var *ptrack_thread = NULL;

    ret = valid_channel(chn, phy->config->mode);
    if (ret != 0)
    {
        LOG_ERROR("%s in line %d REPORTED ERR for invalid TRX_CHN%d.\n", __FUNCTION__, __LINE__, chn + 1);
        return -1;
    }

    ptrack_thread = (rx_qec_tracking_thread_var *) (&phy->rxqec_track_thread[chn]);
    if (TASK_HANDLE_VALID(ptrack_thread->thread.tid))
    {
        LOG_MAIN("%s in line %d TRX_CHN%d task has been started.\n", __FUNCTION__, __LINE__, chn + 1);
        return 0;
    }
    
    ptrack_thread->thread.need_exit = 0;
    ptrack_thread->dbfs_threshold = tracking_dbfs_th;

    ret =  (chn == TRX_CHN1) ? create_task(&ptrack_thread->thread.tid, rx1_qec_tracking_task, phy) :
        create_task(&ptrack_thread->thread.tid, rx2_qec_tracking_task, phy) ;
    if (ret != 0)
    {
        LOG_ERROR("%s in line %d REPORTED ERR careate rx qec tracking task for TRX_CHN%d fail\n", 
            __FUNCTION__, __LINE__, chn + 1);
    }   

    return ret;
}

int qec_tracking_action_stop(rf_chip_phy_t *phy, int chn)
{
    int ret = 0;
    rx_qec_tracking_thread_var *ptrack_thread = NULL;

    ret = valid_channel(chn, phy->config->mode);
    if (ret != 0)
    {
        LOG_ERROR("%s in line %d REPORTED ERR for invalid TRX_CHN%d.\n", __FUNCTION__, __LINE__, chn + 1);
        return -1;
    }

    ptrack_thread = (rx_qec_tracking_thread_var *) (&phy->rxqec_track_thread[chn]);   

    if (TASK_HANDLE_VALID(ptrack_thread->thread.tid)) {
        ptrack_thread->thread.need_exit = 1;
        stop_task(&ptrack_thread->thread.tid);
        TASK_HANDLE_INVALID(ptrack_thread->thread.tid);
    }
    return 0;
}

int qec_tracking_action_restart(rf_chip_phy_t *phy, int chn, int tracking_dbfs_th)
{
    int ret = 0;

    ret = qec_tracking_action_stop(phy, chn);
    if (ret != 0)
    {
        LOG_ERROR("%s in line %d REPORTED ERR for stop qec tracking fail.\n", __FUNCTION__, __LINE__);

    }
    ret != qec_tracking_action_start(phy, chn, tracking_dbfs_th);
    if (ret != 0)
    {
        LOG_ERROR("%s in line %d REPORTED ERR for start qec tracking fail.\n", __FUNCTION__, __LINE__);

    }
    return ret;
}
