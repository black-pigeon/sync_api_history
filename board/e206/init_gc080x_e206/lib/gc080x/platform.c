#include  "platform.h"
#include  "driver.h"
#include  "main_init.h"
#include  "utility.h"
#include  "regs_init.h"
#include  "efuse.h"

#include <stdarg.h>

#if VENDOR_SPI_RW
#include "spi_rw.h"
#endif


static unsigned int cmd_trigger_num = 0;

/* USE_LOG_BUFFER routes LOG_MAIN away from the service terminal.  LVDS
 * calibration is a board bring-up diagnostic, so mirror the V25 behaviour
 * and always emit it to stdout. */
static void lvds_cal_print(const char *fmt, ...)
{
	va_list args;

	va_start(args, fmt);
	vprintf(fmt, args);
	va_end(args);
	fflush(stdout);
}

/*-------------------------------------------------------------------------------------------------*/
// hal fpga/spi read/write
/*-------------------------------------------------------------------------------------------------*/
unsigned int hal_fpga_read_reg(rf_chip_phy_t *phy, unsigned int reg)
{
	unsigned int ret=0;
	
	#if VENDOR_SPI_RW
	ret = fpga_read_reg(reg);
	#endif
	
	//if (phy->debug_on)
	LOG_MDEBUG(phy, SPI_RW_LOG, "FPGA_R: addr=0x%x, val=0x%x\n", reg, ret);
	return ret;
}

short hal_fpga_write_reg(rf_chip_phy_t *phy, unsigned int reg, unsigned int val)
{
	short ret=0;
	#if VENDOR_SPI_RW
	ret = fpga_write_reg(reg, val);
	#endif
	//if (phy->debug_on)
	LOG_MDEBUG(phy, SPI_RW_LOG, "FPGA_W: addr=0x%x, val=0x%x\n", reg, val);
	return ret;
}

unsigned char hal_spi_read_reg(rf_chip_phy_t *phy, unsigned short reg)
{
	unsigned char ret=0;

	#if VENDOR_SPI_RW
	ret = spi_read_reg(reg);
	#endif
	
	//if (phy->debug_on)
	LOG_MDEBUG(phy, SPI_RW_LOG, "R: addr=0x%x, val=0x%x\n", reg, ret);
	return ret;
}

short hal_spi_write_reg(rf_chip_phy_t *phy, unsigned short reg, unsigned char val)
{
	short ret=0;

	#if VENDOR_SPI_RW
	ret = spi_write_reg(reg, val);
	#endif

	//if (phy->debug_on)
	LOG_MDEBUG(phy, SPI_RW_LOG, "W: addr=0x%x, val=0x%x\n", reg, val);
	return ret;
}

void HAL_CONFIG_REGS(rf_chip_phy_t *phy, const reg_t *setting, short len)
{
	short i;
	for (i=0; i<len; i++)
	{
		if (setting[i].flag == FLG_READ)
			hal_spi_read_reg(phy, setting[i].addr);
		else if (setting[i].flag == FLG_WRITE)
			hal_spi_write_reg(phy, setting[i].addr, setting[i].val);
		else if (setting[i].flag == FLG_DELAY)
			CHIP_DELAY(setting[i].addr);
		else if (setting[i].flag == FLG_FPGA_R)
			hal_fpga_read_reg(phy, setting[i].addr);
		else if (setting[i].flag == FLG_FPGA_W)
			hal_fpga_write_reg(phy, setting[i].val, setting[i].addr);
	}
}

unsigned char HAL_REG_GET_BITS(rf_chip_phy_t *phy, unsigned short reg, REG_BIT bit, char cnt)
{
	unsigned char val;
	unsigned char ret;

	val = hal_spi_read_reg(phy, reg);
	ret = GET_BITS(val, bit, cnt);

	return ret;
}

void  HAL_REG_SET_BITS(rf_chip_phy_t *phy, unsigned short reg, REG_BIT bit, char cnt, unsigned char setval)
{
	unsigned char val;

	val = hal_spi_read_reg(phy, reg);
	val = SET_BITS(val, bit, cnt, setval);
	hal_spi_write_reg(phy, reg, val);
}

char HAL_REG_GET_BIT(rf_chip_phy_t *phy, unsigned short reg, REG_BIT bit)
{
	unsigned char val;
	char ret;

	val = hal_spi_read_reg(phy, reg);
	ret = GET_BIT(val, bit);

	return ret;
}

void  HAL_REG_SET_BIT(rf_chip_phy_t *phy, unsigned short reg, REG_BIT bit)
{
	unsigned char val;

	val = hal_spi_read_reg(phy, reg);
	val = SET_BIT(val, bit);
	hal_spi_write_reg(phy, reg, val);
}

void  HAL_REG_CLR_BIT(rf_chip_phy_t *phy, unsigned short reg, REG_BIT bit)
{
	unsigned char val;

	val = hal_spi_read_reg(phy, reg);
	val = CLR_BIT(val, bit);
	hal_spi_write_reg(phy, reg, val);
}

/*-------------------------------------------------------------------------------------------------*/
// bin handle
/*-------------------------------------------------------------------------------------------------*/
handle_t get_bin_handle(rf_chip_phy_t *phy, short *ok)
{
	handle_t handle;
	char path[100];
	int index=0;
	const char * const lut_bin_filename_d1[] =
	{
		"lut_D1_CH1_FDD.bin",
		"lut_D1_RX1TX2_FDD.bin",
		"lut_D1_RX2TX1_FDD.bin",
		"lut_D1_CH2_FDD.bin",
		"lut_D1_CH1CH2_FDD.bin",
		"lut_D1_CH1_TDD.bin",
		"lut_D1_CH2_TDD.bin",
		"lut_D1_CH1CH2_TDD.bin",
		
		"lut_D1_HYBRID_CH1_FDD.bin",
		"",
		"",
		"lut_D1_HYBRID_CH2_FDD.bin",
		"lut_D1_HYBRID_CH1CH2_FDD.bin",
		"",
		"",
		"lut_D1_HYBRID_CH1CH2_TDD.bin",
	};
	const char * const lut_bin_filename_d2[] =
	{
		"lut_D2_CH1_FDD.bin",
		"lut_D2_RX1TX2_FDD.bin",
		"lut_D2_RX2TX1_FDD.bin",
		"lut_D2_CH2_FDD.bin",
		"lut_D2_CH1CH2_FDD.bin",
		"lut_D2_CH1_TDD.bin",
		"lut_D2_CH2_TDD.bin",
		"lut_D2_CH1CH2_TDD.bin",
		
		"lut_D2_HYBRID_CH1_FDD.bin",
		"",
		"",
		"lut_D2_HYBRID_CH2_FDD.bin",
		"lut_D2_HYBRID_CH1CH2_FDD.bin",
		"",
		"",
		"lut_D2_HYBRID_CH1CH2_TDD.bin",
	};
	const char * const lut_bin_filename_e1[] =
	{
		"lut_E1_CH1_FDD.bin",
		"lut_E1_RX1TX2_FDD.bin",
		"lut_E1_RX2TX1_FDD.bin",
		"lut_E1_CH2_FDD.bin",
		"lut_E1_CH1CH2_FDD.bin",
		"lut_E1_CH1_TDD.bin",
		"lut_E1_CH2_TDD.bin",
		"lut_E1_CH1CH2_TDD.bin",
		
		"lut_E1_HYBRID_CH1_FDD.bin",
		"",
		"",
		"lut_E1_HYBRID_CH2_FDD.bin",
		"lut_E1_HYBRID_CH1CH2_FDD.bin",
		"",
		"",
		"lut_E1_HYBRID_CH1CH2_TDD.bin",
	};
    const char * const lut_bin_filename_gsreda1[] =
    {
        "lut_GSREDA1_CH1_FDD.bin",
        "lut_GSREDA1_RX1TX2_FDD.bin",
        "lut_GSREDA1_RX2TX1_FDD.bin",
        "lut_GSREDA1_CH2_FDD.bin",
        "lut_GSREDA1_CH1CH2_FDD.bin",
        "lut_GSREDA1_CH1_TDD.bin",
        "lut_GSREDA1_CH2_TDD.bin",
        "lut_GSREDA1_CH1CH2_TDD.bin",
        
        "lut_GSREDA1_HYBRID_CH1_FDD.bin",
        "",
        "",
        "lut_GSREDA1_HYBRID_CH2_FDD.bin",
        "lut_GSREDA1_HYBRID_CH1CH2_FDD.bin",
        "",
        "",
        "lut_GSREDA1_HYBRID_CH1CH2_TDD.bin",
    };

	#if HAVE_FS
	//open file
	memset(path, 0, sizeof(path));
	if (phy->config->use_bybrid_mode)
		index = 8 + phy->config->mode;
	else
		index = phy->config->mode;

	if (CHIP_VERSION_D1 == phy->config->chip_ver)
		sprintf(path, "%s/D1/%s", LUT_BIN_PATH, lut_bin_filename_d1[index]);
	else if (CHIP_VERSION_D2 == phy->config->chip_ver)
		sprintf(path, "%s/D2/%s", LUT_BIN_PATH, lut_bin_filename_d2[index]);
	else if (CHIP_VERSION_E1 == phy->config->chip_ver)
		sprintf(path, "%s/E1/%s", LUT_BIN_PATH, lut_bin_filename_e1[index]);
	else if ((CHIP_VERSION_GSREDA1 == phy->config->chip_ver) || (CHIP_VERSION_GSREDB1 == phy->config->chip_ver))
		sprintf(path, "%s/GSREDA1/%s", LUT_BIN_PATH, lut_bin_filename_gsreda1[index]);

    handle.fd = open(path, O_RDONLY);
	if (handle.fd < 0)
		*ok = 0;
	else
		*ok = 1;
	#else
	handle.fd = -1;
	*ok = 0;
	#endif

	return handle;
}

void close_bin_handle(handle_t handle)
{
	#if HAVE_FS
	close(handle.fd);
	#else
	#endif
}

int read_flash(handle_t handle, int addr, unsigned char buffer[], int size)
{
	int read_size=0;
	#if HAVE_FS
	lseek(handle.fd, addr, SEEK_SET);
	read_size = read(handle.fd, buffer, size);
	#else
	#endif
	return read_size;
}


/*-------------------------------------------------------------------------------------------------*/
// create task
/*-------------------------------------------------------------------------------------------------*/
#if LINUX_OS
int create_task(task_t *ptask, void* (*start_rtn)(void*), void *arg)
{
	return pthread_create(&(ptask->pid), NULL, start_rtn, arg);
}

int stop_task(task_t *ptask)
{
	struct timespec ts;
	clock_gettime(CLOCK_REALTIME, &ts);
	ts.tv_sec += 3;
	pthread_timedjoin_np(ptask->pid, NULL, &ts);
	return 0;
}
#else
int create_task(task_t *ptask, void* (*start_rtn)(void*), void *arg)
{
	return 0;
}

int stop_task(task_t *ptask)
{
	return 0;
}
#endif


/*-------------------------------------------------------------------------------------------------*/
// TDD fsm switch
/*-------------------------------------------------------------------------------------------------*/
void wire_control_en(rf_chip_phy_t *phy, short en, WIRE_CTRL_ENUM pulse)
{
	if (en)
	{
		if (pulse == PULSE_CTRL)
		{
			hal_spi_write_reg(phy, 0x0cc, 0x80);
		}
		else
		{
			hal_spi_write_reg(phy, 0x0cc, 0x90);
			hal_spi_write_reg(phy, 0x0cc, 0xf0);
			CHIP_DELAY(10);
			
			hal_spi_write_reg(phy, 0x0cf, 0xfe);
			hal_spi_write_reg(phy, 0x0ce, 0x1f);
			
			hal_spi_write_reg(phy, 0x0d0, 0x00);
			hal_spi_write_reg(phy, 0x0d1, 0x00);
			hal_spi_write_reg(phy, 0x0d2, 0x00);
			hal_spi_write_reg(phy, 0x0d3, 0x00);
			hal_spi_write_reg(phy, 0x0d4, 0x00);
			hal_spi_write_reg(phy, 0x0d5, 0x00);
			hal_spi_write_reg(phy, 0x0d6, 0x00);
		}
	}
	else
	{
		HAL_REG_CLR_BIT(phy, 0x0cc, BIT7);
	}
}

int tdd_wait_to_alert(rf_chip_phy_t *phy)
{
	hal_fpga_write_reg(phy, 0x280, 0);
	HAL_CONFIG_REGS(phy, G_REG_ARRAY_TDD_wirecontrol_WAIT_TO_ALERT, G_REG_ARRAY_TDD_wirecontrol_WAIT_TO_ALERT_LEN);
	return 0;
}

int tdd_alert_to_rx(rf_chip_phy_t *phy)
{
	hal_fpga_write_reg(phy, 0x280, 1);

	if (phy->config->wire_ctrl==PULSE_CTRL)
		HAL_CONFIG_REGS(phy, G_REG_ARRAY_TDD_wirecontrol_ALERT_TO_RX, G_REG_ARRAY_TDD_wirecontrol_ALERT_TO_RX_LEN);
	else
		hal_fpga_write_reg(phy, 0x0c, 0x10);
	return 0;
}

int tdd_rx_to_wait(rf_chip_phy_t *phy)
{
	HAL_CONFIG_REGS(phy, G_REG_ARRAY_TDD_wirecontrol_RX_TO_WAIT, G_REG_ARRAY_TDD_wirecontrol_RX_TO_WAIT_LEN);
	return 0;
}

int tdd_alert_to_tx(rf_chip_phy_t *phy)
{
	HAL_CONFIG_REGS(phy, G_REG_ARRAY_TDD_wirecontrol_ALERT_TO_TX, G_REG_ARRAY_TDD_wirecontrol_ALERT_TO_TX_LEN);
	return 0;
}

int tdd_tx_to_wait(rf_chip_phy_t *phy)
{
	HAL_CONFIG_REGS(phy, G_REG_ARRAY_TDD_wirecontrol_TX_TO_WAIT, G_REG_ARRAY_TDD_wirecontrol_TX_TO_WAIT_LEN);
	return 0;
}

int tdd_rx_to_alert_level(rf_chip_phy_t *phy)
{
	//Rx to alert
	hal_fpga_write_reg(phy, 0x0c, 0x00);
	CHIP_UDELAY(1);
	return 0;
}

int tdd_tx_to_alert_level(rf_chip_phy_t *phy)
{
	//Tx to alert
	hal_fpga_write_reg(phy, 0x0c, 0x20);
	CHIP_UDELAY(1);
	return 0;
}

int tdd_alert_to_tx_level(rf_chip_phy_t *phy)
{
	//alert to Tx
	hal_fpga_write_reg(phy, 0x0c, 0x20);
	hal_fpga_write_reg(phy, 0x0c, 0x30);
	return 0;
}

int tdd_alert_to_rx_level(rf_chip_phy_t *phy)
{
	//alert to Rx
	hal_fpga_write_reg(phy, 0x0c, 0x00);
	hal_fpga_write_reg(phy, 0x0c, 0x10);
	return 0;
}

/*-------------------------------------------------------------------------------------------------*/
// fpga setting & lvds delay cal
/*-------------------------------------------------------------------------------------------------*/
int fpga_and_chip_reset(rf_chip_phy_t *phy)
{
	hal_fpga_write_reg(phy, 0x8, 0x0);
	CHIP_UDELAY(10);
	hal_fpga_write_reg(phy, 0x8, 0x3);
	hal_fpga_write_reg(phy, 0x34, 0x530);
	hal_fpga_write_reg(phy, 0x38, 0x0);
	return 0;
}

void chip_reset_withus(rf_chip_phy_t *phy, unsigned int delay)
{
    // unsigned char reg_val = 0;
    // unsigned char reg_val_low_level = 0;
    // unsigned char reg_val_high_level = 0;
    
    // reg_val = hal_fpga_read_reg(phy, 0x08);
    // reg_val_low_level = reg_val & (~FPGA_CTRL_RST_PERL_MASK);
    // hal_fpga_write_reg(phy, 0x8, reg_val_low_level);
    
    // CHIP_UDELAY(delay);

    // reg_val_high_level = reg_val | FPGA_CTRL_RST_PERL_MASK;    
    // hal_fpga_write_reg(phy, 0x8, reg_val_high_level);
	hal_fpga_write_reg(phy, REG_CAT_RESET_B, 0);
	sleep(1);
	hal_fpga_write_reg(phy, REG_CAT_RESET_B, 1);
	usleep(12000);
	// sleep(1);
	hal_fpga_write_reg(phy, REG_CAT_RESET_B, 0);
}

int fpga_platform_get(rf_chip_phy_t *phy, fpga_board_e *fpga_board)
{
	char command[512];
	char buffer[512];
	FILE *pipe;
	size_t len;

	memset(command, 0, sizeof(command));
	snprintf(command, sizeof(command), "file -b %s", FPGA_BIT_FILE);
	pipe = popen(command, "r");
	if (!pipe) {
		perror("popen failed");
		return -1;
	}

	if (fgets(buffer, sizeof(buffer), pipe) == NULL) {
		pclose(pipe);
		return -1;
	}

	len = strlen(buffer);
	if (len > 0 && buffer[len-1] == '\n') {
		buffer[len-1] = '\0';
	}

	pclose(pipe);

	LOG_MAIN("fpga bit file: %s\n", buffer);
	if (strstr(buffer, "FPGA_706_TOP_PIN") != NULL)
		*fpga_board = FPGA_706;
	else if (strstr(buffer, "FPGA_Z7020_TOP_PIN") != NULL)
		*fpga_board = FPGA_7020;
	return 0;
}

int fpga_tail_set(rf_chip_phy_t *phy, short dir, short chn, short intflag)
{
	fpga_board_e fpga_board;
	
	if (intflag)
	{
		if ((phy->config->mode >= CH1_FDD) && (phy->config->mode <= CH1_CH2_FDD))
		{
			if (phy->config->mode==CH1_CH2_FDD)
				hal_fpga_write_reg(phy, 0x3c, 0x4);
			else
				hal_fpga_write_reg(phy, 0x3c, 0x3);
			hal_fpga_write_reg(phy, 0xa8, 0x31);
			lvds_delay_cal(phy);
		}
		else
		{
			hal_fpga_write_reg(phy, 0x3c, 0x9);
			hal_fpga_write_reg(phy, 0xa8, 0x11);
		}
	}
	else
	{
		if ((phy->config->mode >= CH1_FDD) && (phy->config->mode <= CH1_CH2_FDD))
		{
			if (dir==RX_DIR)
			{
				if (chn==TRX_CHN1)
					hal_fpga_write_reg(phy, 0xa8, 0x31);
				else
					hal_fpga_write_reg(phy, 0xa8, 0x32);
			}
		}
		else
		{
			if (dir==RX_DIR)
			{
				if (chn==TRX_CHN1)
					hal_fpga_write_reg(phy, 0xa8, 0x11);
				else
					hal_fpga_write_reg(phy, 0xa8, 0x12);
			}
			else
			{
				if (chn==TRX_CHN1)
					hal_fpga_write_reg(phy, 0xa8, 0x31);
				else
					hal_fpga_write_reg(phy, 0xa8, 0x32);
			}
		}
	}

	/* fpga_platform_get(phy, &fpga_board);
	if (fpga_board == FPGA_7020) {
		LOG_MAIN("fpga platform: 7020\n");
		hal_fpga_write_reg(phy, 0x8, 0x1);
		hal_fpga_write_reg(phy, 0x8, 0x3);
		if ((phy->config->mode == CH1_CH2_TDD && 
				phy->config->dig_if == LVDS_IF && 
				phy->config->bandwith == BW_LTE100) || 
			(phy->config->mode == CH1_CH2_FDD && 
				phy->config->dig_if == LVDS_IF && 
				phy->config->bandwith == BW_LTE40) || 
			((phy->config->mode == CH1_FDD || 
				phy->config->mode == CH2_FDD ||
				phy->config->mode == RX1_TX2_FDD ||
				phy->config->mode == RX2_TX1_FDD) && 
				phy->config->dig_if == LVDS_IF && 
				phy->config->bandwith == BW_LTE100))
			hal_fpga_write_reg(phy, 0x2c, 0x1f);
		else
			hal_fpga_write_reg(phy, 0x2c, 0x0);
	} else {
		LOG_MAIN("fpga platform: 706\n");
	} */
	return 0;
}

int fn_fpga_set_if(rf_chip_phy_t *phy, short mode, short dif, short port, short rate, short flag)
{
	short chn_flag, phy_flag;
	int r_data=0, w_data;

	if ((mode==CH1_CH2_FDD) || (mode==CH1_CH2_TDD))
		chn_flag = 1;//2r2t
	else
		chn_flag = 0;//1r1t

	if (flag)
		chn_flag = 0;

	if ((mode>=0) && (mode<=4))
		phy_flag = 0;//fdd
	else
		phy_flag = 1;//tdd

	r_data = hal_fpga_read_reg(phy, 0x3c);
	r_data = r_data & 0xf8;
	
	if ((rate==0) && (dif==1) && (phy_flag==0) && (port==0) && (chn_flag==0))
		w_data = 0;
	else if ((rate==0) && (dif==1) && (phy_flag==1) && (port==1) && (chn_flag==0))
		w_data = 1;
	else if ((rate==0) && (dif==1) && (phy_flag==1) && (port==1) && (chn_flag==1))
		w_data = 2;
	else if ((rate==1) && (dif==0) && (phy_flag==0) && (port==0) && (chn_flag==0))
		w_data = 3;
	else if ((rate==1) && (dif==0) && (phy_flag==0) && (port==0) && (chn_flag==1))
		w_data = 4;
	else if ((rate==1) && (dif==1) && (phy_flag==0) && (port==0) && (chn_flag==0))
		w_data = 5;
	else if ((rate==1) && (dif==1) && (phy_flag==1) && (port==0) && (chn_flag==1))
		w_data = 6;
	else if ((rate==0) && (dif==1) && (phy_flag==1) && (port==0) && (chn_flag==0))
		w_data = 7;

	w_data = r_data | w_data;
	hal_fpga_write_reg(phy, 0x3c, w_data);

    hal_fpga_write_reg(phy, 0x38, 0x4);
    hal_fpga_write_reg(phy, 0x34, 0x53B);
    hal_fpga_write_reg(phy, 0x2c, 0x1f);
    hal_fpga_write_reg(phy, 0x8, 0x7);
	
	return 0;
}


/* The 16 delay taps form a phase ring.  Selecting the tap with the largest
 * pass count can pick either edge of the valid eye, especially when several
 * taps all score 16/16.  Find the longest circular run above the threshold
 * and use its center so that both timing margins are maximised. */
static int find_lvds_eye_center(const int pass_times[], int size, int threshold,
                                short *signal, int *window_start,
                                int *window_length)
{
    int best_start = -1;
    int best_length = 0;
    int best_center_score = -1;
    int all_pass = 1;
    int start;

    if (pass_times == NULL || signal == NULL || size <= 0) {
        return -1;
    }

    *signal = -1;
    for (start = 0; start < size; ++start) {
        if (pass_times[start] < threshold) {
            all_pass = 0;
            break;
        }
    }

    if (all_pass) {
        best_start = 0;
        best_length = size;
    } else {
        for (start = 0; start < size; ++start) {
            int length = 0;
            int center;
            int center_score;

            if (pass_times[start] < threshold ||
                pass_times[(start + size - 1) % size] >= threshold) {
                continue;
            }
            while (length < size &&
                   pass_times[(start + length) % size] >= threshold) {
                ++length;
            }
            center = (start + length / 2) % size;
            center_score = pass_times[center];
            if (length > best_length ||
                (length == best_length && center_score > best_center_score)) {
                best_start = start;
                best_length = length;
                best_center_score = center_score;
            }
        }
    }

    if (best_start < 0 || best_length <= 0) {
        return -1;
    }
    if (window_start != NULL) {
        *window_start = best_start;
    }
    if (window_length != NULL) {
        *window_length = best_length;
    }
    *signal = 0;
    return (best_start + best_length / 2) % size;
}


short rx_lvds_delay_cal(rf_chip_phy_t *phy)
{
#define RX_LVDS_RETRY_TIMES 4
#define RX_LVDS_PASS_THRESHOLD 3
	int i;
	int times;
	int pre_index = -1;
	int window_start = -1;
	int window_length = 0;
	short pass = -1;
	unsigned int e8_val;
	unsigned int r3c_val;
	unsigned int rb8_val = 0;
	int pass_times[16] = {0};
	
	if (phy->config->mode == CH1_FDD)
	{
		r3c_val = 2;
	} else if (phy->config->mode == CH1_CH2_FDD) {
		r3c_val = 4;
	}
	
	
	lvds_cal_print("LVDS RX calibration start: bandwidth=%d bb_sample_rate=%lu\n",
			 (int)phy->config->bandwith, phy->config->bb_sample_rate);
	hal_spi_write_reg(phy, 0x70, 0x04);
	for(i = 0; i <= 0xf; i++) {
		for(times = 0; times < RX_LVDS_RETRY_TIMES; times++) {
			hal_spi_write_reg(phy, 0x6a, i << 4);
			// hal_fpga_write_reg(phy, 0x10, 0x0);
			// hal_fpga_write_reg(phy, 0x10, 0x1);
			hal_fpga_write_reg(phy, REG_PRBS_CHECK_START, 0x0);
			hal_fpga_write_reg(phy, REG_PRBS_CHECK_START, 0x1);
			CHIP_DELAY(10);
			e8_val = hal_fpga_read_reg(phy, REG_CH1_PRBS_CHECKER);
			if(r3c_val == 4) {
				rb8_val = hal_fpga_read_reg(phy, REG_CH2_PRBS_CHECKER);
			}
			LOG_MDEBUG(phy, LVDS_DELAY_CAL, "LVDS DELAY rx Cal, %s, reg[6a]=0x%0x, reg[e8] = 0x%0x, reg[b8]=0x%0x\n", 
					r3c_val == 4 ? "2R2T" : "1R1T",  
					i, 
					e8_val, rb8_val);
			if (r3c_val == 4) {
				if(((e8_val & 0x3) == 0x3) && ((rb8_val & 0x3) == 0x3)) {
					pass_times[i]++;
				}
			} else {
				if(((e8_val & 0x3) == 0x3) ) {
					pass_times[i]++;
				}
			}
		}
		LOG_MDEBUG(phy, LVDS_DELAY_CAL, "LVDS DELAY rx Cal,  reg[6a]=0x%0x, pass_times=%d\n", (i << 4), pass_times[i]);
		lvds_cal_print("LVDS RX delay scan: tap=%d reg=0x%02x pass_times=%d/%d\n",
				 i, i << 4, pass_times[i], RX_LVDS_RETRY_TIMES);
	}

	pre_index = find_lvds_eye_center(pass_times, 16,
							 RX_LVDS_PASS_THRESHOLD, &pass,
							 &window_start, &window_length);

	if(pass == 0){
		hal_spi_write_reg(phy, 0x6a, pre_index << 4);
		lvds_cal_print("LVDS RX eye selected: start=%d length=%d center=%d "
				 "threshold=%d/%d reg=0x%02x\n",
				 window_start, window_length, pre_index,
				 RX_LVDS_PASS_THRESHOLD, RX_LVDS_RETRY_TIMES,
				 pre_index << 4);
	} else {
		lvds_cal_print("LVDS RX delay calibration failed: no valid tap window\n");
	}

	// for(i = 0; i<= 0xf; i++) {
	// 	if (pass_times[i] == RX_LVDS_RETRY_TIMES) {
	// 		if (pre_index == -1 ) {
	// 			pre_index = i;
	// 		}
	// 		if (i < 0xf && pass_times[i + 1] == RX_LVDS_RETRY_TIMES) {
	// 			i++;
	// 			hal_spi_write_reg(phy, 0x6a, i << 4);
	// 			pass = 0;	
	// 			break;
	// 		}	
	// 	}	
	// }

    // if ((-1 == pass) && (pre_index != -1)) {
    //     hal_spi_write_reg(phy, 0x6a, pre_index << 4);
    //     pass = 0;
    // }
    
    hal_spi_write_reg(phy, 0x70, 0x00);
    LOG_MDEBUG(phy, LVDS_DELAY_CAL, "LVDS DELAY rx Cal end,  %s\n", (0 == pass) ? "Pass" : "Fail");
    return pass;
}

short tx_lvds_delay_cal(rf_chip_phy_t *phy)
{
#define TX_LVDS_RETRY_TIMES 4
#define TX_LVDS_PASS_THRESHOLD 3
	int i;
	unsigned int e8_val;
	unsigned int r34_val;
	unsigned int r38_val;
	unsigned int r3c_val;
	int times;
	int pre_index = -1;
	int window_start = -1;
	int window_length = 0;
	short pass = -1;
	unsigned int rb8_val = 0;
	int pass_times[16] = {0};
	
	lvds_cal_print("LVDS TX calibration start: bandwidth=%d bb_sample_rate=%lu\n",
			 (int)phy->config->bandwith, phy->config->bb_sample_rate);
	hal_spi_write_reg(phy, 0x70, 0x10);
	if (phy->config->mode == CH1_FDD)
	{
		r3c_val = 2;
	} else if (phy->config->mode == CH1_CH2_FDD) {
		r3c_val = 4;
	}
	

	// r3c_val = 2;

	hal_fpga_write_reg(phy, REG_TX_DATA_SEL, 0x1);
	for(i = 0; i <= 0xf; i++) {
		for(times = 0; times < TX_LVDS_RETRY_TIMES; times++) {
			hal_spi_write_reg(phy, 0x6b, i << 4);
			hal_fpga_write_reg(phy, REG_PRBS_CHECK_START, 0x0);
			hal_fpga_write_reg(phy, REG_PRBS_CHECK_START, 0x1);
			CHIP_DELAY(10);
			e8_val = hal_fpga_read_reg(phy, REG_CH1_PRBS_CHECKER);
			if(r3c_val == 4) {
				rb8_val = hal_fpga_read_reg(phy, REG_CH2_PRBS_CHECKER);
			}
			LOG_MDEBUG(phy, LVDS_DELAY_CAL, "LVDS DELAY tx Cal, %s, i=%d, reg[e8] = 0x%0x, reg[b8]=0x%0x\n", 
					r3c_val == 4 ? "2R2T" : "1R1T",  
					i, 
					e8_val, rb8_val);
			if (r3c_val == 4) {
				if(((e8_val & 0x3) == 0x3) && ((rb8_val & 0x3) == 0x3)) {
					pass_times[i]++;
				}
			} else {
				if(((e8_val & 0x3) == 0x3) ) {
					pass_times[i]++;
				}
			}

		}
		LOG_MDEBUG(phy, LVDS_DELAY_CAL, "LVDS DELAY tx Cal,  reg[6b]=0x%0x, pass_times=%d\n", (i << 4), pass_times[i]);
		lvds_cal_print("LVDS TX delay scan: tap=%d reg=0x%02x pass_times=%d/%d\n",
				 i, i << 4, pass_times[i], TX_LVDS_RETRY_TIMES);
	}
	// for(i = 0; i<= 0xf; i++) {
	// 	if (pass_times[i] == TX_LVDS_RETRY_TIMES ) {
	// 		if (pre_index == -1 ) {
	// 			pre_index = i;
	// 		}
	// 		if (i < 0xf && pass_times[i + 1] == TX_LVDS_RETRY_TIMES) {
	// 			i++;
	// 			hal_spi_write_reg(phy, 0x6b, i << 4);
	// 			pass = 0;	
	// 			break;
	// 		}	
	// 	}	
	// }

    // if ((-1 == pass) && (pre_index != -1)) {
    //     hal_spi_write_reg(phy, 0x6b, pre_index << 4);
    //     pass = 0;
    // } 

	pre_index = find_lvds_eye_center(pass_times, 16,
							 TX_LVDS_PASS_THRESHOLD, &pass,
							 &window_start, &window_length);

	if(pass == 0){
		hal_spi_write_reg(phy, 0x6b, pre_index << 4);
		lvds_cal_print("LVDS TX eye selected: start=%d length=%d center=%d "
				 "threshold=%d/%d reg=0x%02x\n",
				 window_start, window_length, pre_index,
				 TX_LVDS_PASS_THRESHOLD, TX_LVDS_RETRY_TIMES,
				 pre_index << 4);
	} else {
		lvds_cal_print("LVDS TX delay calibration failed: no valid tap window\n");
	}

	//restore
	hal_spi_write_reg(phy, 0x70, 0x00);
	hal_fpga_write_reg(phy, REG_TX_DATA_SEL, 0x0);
	LOG_MDEBUG(phy, LVDS_DELAY_CAL, "LVDS DELAY tx Cal end,  %s\n", (0 == pass) ? "Pass" : "Fail");
	return pass;
}

void lvds_delay_cal(rf_chip_phy_t *phy)
{
	unsigned int ra8_val;
	unsigned int r6a_val;
	unsigned int r6b_val;
	unsigned int tx_rst_readback;
	short pass = -1;

	lvds_cal_print("LVDS calibration entry: enabled=%d cached=%d mode=%d "
			 "interface=%d bandwidth=%d bb_sample_rate=%lu\n",
			 (int)phy->config->lvds_cal_flag,
			 (int)phy->lvds_cal_flag,
			 (int)phy->config->mode,
			 (int)phy->config->dig_if,
			 (int)phy->config->bandwith,
			 phy->config->bb_sample_rate);

    if (1 == phy->config->lvds_cal_flag)
    {
        if (1 == phy->lvds_cal_flag)
        {
            hal_spi_write_reg(phy, 0x6a, phy->lvds_rx);
            hal_spi_write_reg(phy, 0x6b, phy->lvds_tx);
			lvds_cal_print("LVDS delay applied: rx_tap=%u tx_tap=%u reg=0x%02x/0x%02x\n",
					 phy->lvds_rx >> 4, phy->lvds_tx >> 4,
					 phy->lvds_rx, phy->lvds_tx);
        }
        else
        {
			lvds_cal_print("LVDS calibration start: bandwidth=%d bb_sample_rate=%lu\n",
					 (int)phy->config->bandwith,
					 phy->config->bb_sample_rate);
            r6a_val = hal_spi_read_reg(phy, 0x6a);
            r6b_val = hal_spi_read_reg(phy, 0x6b);            
				ra8_val = hal_fpga_read_reg(phy, 0xa8);
				hal_fpga_write_reg(phy, REG_IDELAY_VALUE, 10);
				CHIP_DELAY(1);

				/* Keep the FPGA TX pipeline in reset while calibrating the RX
				 * direction.  Release it only after RX has selected its eye so
				 * the TX valid generator, async FIFO and serializer all start
				 * from a known state before the TX PRBS scan.  This matches the
				 * established new-API calibration sequence. */
				hal_fpga_write_reg(phy, REG_TX_RST, 1u);
				tx_rst_readback = hal_fpga_read_reg(phy, REG_TX_RST);
				lvds_cal_print("LVDS FPGA TX reset asserted: reg=0x%02x "
							 "write=1 readback=0x%08x phase=before_rx_cal\n",
							 REG_TX_RST, tx_rst_readback);
				usleep(100u);
				pass = rx_lvds_delay_cal(phy);
				usleep(100u);
				hal_fpga_write_reg(phy, REG_TX_RST, 0u);
				tx_rst_readback = hal_fpga_read_reg(phy, REG_TX_RST);
				lvds_cal_print("LVDS FPGA TX reset released: reg=0x%02x "
							 "write=0 readback=0x%08x phase=before_tx_cal\n",
							 REG_TX_RST, tx_rst_readback);
				usleep(100u);
				pass |= tx_lvds_delay_cal(phy);

            if (0 == pass)
            {
                /* backup cal result when cal success */
                phy->lvds_cal_flag = 1;
                phy->lvds_rx = hal_spi_read_reg(phy, 0x6a);
                phy->lvds_tx = hal_spi_read_reg(phy, 0x6b);
				lvds_cal_print("LVDS calibration complete: rx_tap=%u tx_tap=%u reg=0x%02x/0x%02x\n",
						 phy->lvds_rx >> 4, phy->lvds_tx >> 4,
						 phy->lvds_rx, phy->lvds_tx);
            }
            else
            {
                /* recover the register when cal fail */
                hal_spi_write_reg(phy, 0x6a, r6a_val);
                hal_spi_write_reg(phy, 0x6b, r6b_val);
                LOG_ERROR("%s REPORTED ERR in line %d cal fail.\n", __FUNCTION__, __LINE__);
            }
            // hal_fpga_write_reg(phy, 0xa8, ra8_val);
        }
    }
	else
	{
		lvds_cal_print("LVDS calibration skipped: lvds_cal_flag=%d\n",
				 (int)phy->config->lvds_cal_flag);
	}
}


int valid_channel(TRX_CHN_ENUM chn, CHIP_MODE_ENUM mode)
{
    if (chn != TRX_CHN1 && chn != TRX_CHN2)
    {
        LOG_ERROR("%s in line %d REPORTED ERR Invalid TRX_CHN%d\n", __FUNCTION__, __LINE__, chn);
        return -1;
    }

    if ((chn == TRX_CHN2) && 
        (mode == CH1_FDD  || mode == RX1_TX2_FDD || mode == CH1_TDD))
    {
        LOG_ERROR("%s in line %d REPORTED ERR Invalid TRX_CHN%d with mode:%d \n", 
            __FUNCTION__, __LINE__, chn, mode);
        return -1;

    }
    if ((chn == TRX_CHN1) && 
        (mode == CH2_FDD  || mode == RX2_TX1_FDD || mode == CH2_TDD))
    {
        LOG_ERROR("%s in line %d REPORTED ERR Invalid TRX_CHN%d with mode:%d \n", 
            __FUNCTION__, __LINE__, chn, mode);
        return -1;
    
    }

    return 0;
}

void set_trigger_num(int num)
{
    cmd_trigger_num = num;
}

int get_trigger_num()
{
    return cmd_trigger_num;
}
