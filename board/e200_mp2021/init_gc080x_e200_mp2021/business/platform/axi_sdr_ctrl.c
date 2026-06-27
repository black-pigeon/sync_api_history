#include <stdio.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>
#include "axi_sdr_ctrl.h"

#define LMX2594_LO_VCO_BYPASS_THRESHOLD_MHZ 7500u
#define LMX2594_LO_MAX_MHZ 15000u

int axi_sdr_ctrl_init(axi_sdr_ctrl *device, uint32_t base_addr, uint32_t reg_len)
{
    int32_t fd_axi = open("/dev/mem", O_RDWR | O_SYNC);
    volatile uint32_t *map_base;
    if (fd_axi < 0)
    {
        perror("open /dev/mem failed");
        return -1;
    }
    map_base = (volatile uint32_t *)mmap(NULL, reg_len, PROT_READ | PROT_WRITE, MAP_SHARED, fd_axi, base_addr);
    if (map_base == MAP_FAILED)
    {
        perror("mmap failed");
        close(fd_axi);
        return -1;
    }
    device->fd_axi = fd_axi;
    device->mem_len = reg_len;
    device->mem_start = base_addr;
    device->map_base = map_base;

    return 0;
}

void axi_sdr_ctrl_exit(axi_sdr_ctrl *device)
{
    if (munmap((void *)device->map_base, device->mem_len) == -1)
    {
        perror("munmap 失败failed");
    }
    close(device->fd_axi);
}

uint32_t axi_sdr_ctrl_peek(axi_sdr_ctrl *device, uint32_t reg)
{
    uint32_t value = *(device->map_base + reg / 4);
    return value;
}

int32_t axi_sdr_ctrl_poke(axi_sdr_ctrl *device, uint32_t reg, uint32_t val)
{
    *(device->map_base + reg / 4) = val;
    return 0;
}

uint64_t axi_sdr_ctrl_get_vita_time(axi_sdr_ctrl *device)
{
    uint64_t time_low, time_high;
    axi_sdr_ctrl_poke(device, GET_VITA_TIME_STROBE, 1);
    time_low = axi_sdr_ctrl_peek(device, GET_VITA_TIME_LOW);
    time_high = axi_sdr_ctrl_peek(device, GET_VITA_TIME_HIGH);

    return ((time_high << 32) | time_low);
}

uint64_t axi_sdr_ctrl_get_vita_time_last_pps(axi_sdr_ctrl *device)
{
    uint64_t time_low, time_high;
    axi_sdr_ctrl_poke(device, GET_VITA_TIME_LAST_PPS_STROBE, 1);
    time_low = axi_sdr_ctrl_peek(device, GET_VITA_TIME_LAST_PPS_LOW);
    time_high = axi_sdr_ctrl_peek(device, GET_VITA_TIME_LAST_PPS_HIGH);

    return ((time_high << 32) | time_low);
}

uint64_t axi_sdr_ctrl_get_dna(axi_sdr_ctrl *device)
{
    uint64_t dna_low, dna_high;
    dna_low = axi_sdr_ctrl_peek(device, GET_DNA_LOW);
    dna_high = axi_sdr_ctrl_peek(device, GET_DNA_HIGH);

    return ((dna_high << 32) | dna_low);
}

// void dump_all_reg(axi_sdr_ctrl * device){
//     printf("address:0x%x---value:0x%x \r\n", VITA_TIME_LOW/4,          axi_sdr_ctrl_peek(device, VITA_TIME_LOW));
//     printf("address:0x%x---value:0x%x \r\n", VITA_TIME_HIGH/4,         axi_sdr_ctrl_peek(device, VITA_TIME_HIGH));
//     printf("address:0x%x---value:0x%x \r\n", VITA_TIME_LAST_PPS_LOW/4, axi_sdr_ctrl_peek(device, VITA_TIME_LAST_PPS_LOW));
//     printf("address:0x%x---value:0x%x \r\n", VITA_TIME_LAST_PPS_HIGH/4,axi_sdr_ctrl_peek(device, VITA_TIME_LAST_PPS_HIGH));
//     printf("address:0x%x---value:0x%x \r\n", SET_VITA_TIMESTAMP_LOW/4, axi_sdr_ctrl_peek(device, SET_VITA_TIMESTAMP_LOW));
//     printf("address:0x%x---value:0x%x \r\n", SET_VITA_TIMESTAMP_HIGH/4,axi_sdr_ctrl_peek(device, SET_VITA_TIMESTAMP_HIGH));
//     printf("address:0x%x---value:0x%x \r\n", SET_TIME_MODE/4,          axi_sdr_ctrl_peek(device, SET_TIME_MODE));
//     printf("address:0x%x---value:0x%x \r\n", SET_TX_TIMESTAMP_LOW/4,   axi_sdr_ctrl_peek(device, SET_TX_TIMESTAMP_LOW));
//     printf("address:0x%x---value:0x%x \r\n", SET_TX_TIMESTAMP_HIGH/4,  axi_sdr_ctrl_peek(device, SET_TX_TIMESTAMP_HIGH));
//     printf("address:0x%x---value:0x%x \r\n", SET_RX_SAMPLE_NUMS/4,     axi_sdr_ctrl_peek(device, SET_RX_SAMPLE_NUMS));
//     printf("address:0x%x---value:0x%x \r\n", SET_CAPTURE_START/4,      axi_sdr_ctrl_peek(device, SET_CAPTURE_START));
//     printf("address:0x%x---value:0x%x \r\n", HW_RX_TIMESTAMP_LOW/4,    axi_sdr_ctrl_peek(device, HW_RX_TIMESTAMP_LOW));
//     printf("address:0x%x---value:0x%x \r\n", HW_RX_TIMESTAMP_HIGH/4,   axi_sdr_ctrl_peek(device, HW_RX_TIMESTAMP_HIGH));
//     printf("address:0x%x---value:0x%x \r\n", RX_SYNC_TIMESTAMP_LOW/4,  axi_sdr_ctrl_peek(device, RX_SYNC_TIMESTAMP_LOW));
//     printf("address:0x%x---value:0x%x \r\n", RX_SYNC_TIMESTAMP_HIGH/4, axi_sdr_ctrl_peek(device, RX_SYNC_TIMESTAMP_HIGH));

// }

int axi_sdr_ctrl_set_vita_timestamp(axi_sdr_ctrl *device, uint64_t val)
{

    uint32_t time_low, time_high;
    time_low = val & 0xFFFFFFFF;
    time_high = (val >> 32);
    axi_sdr_ctrl_poke(device, SET_VITA_TIME_LOW, time_low);
    axi_sdr_ctrl_poke(device, SET_VITA_TIME_HIGH, time_high);

    return 0;
}
int axi_sdr_ctrl_set_time_mode(axi_sdr_ctrl *device, uint32_t val)
{
    axi_sdr_ctrl_poke(device, SET_TIME_MODE, val);
    // strobe the time mode changed
    axi_sdr_ctrl_poke(device, SET_TIME_MODE_STROBE, 1);
    return 0;
}

int axi_sdr_ctrl_set_time_sync(axi_sdr_ctrl *device, uint32_t val)
{
    axi_sdr_ctrl_poke(device, SET_TIME_SYNC, val);
    return 0;
}

int axi_sdr_ctrl_set_tx_timestamp(axi_sdr_ctrl *device, uint64_t val)
{
    uint32_t time_low, time_high;
    time_low = val & 0xFFFFFFFF;
    time_high = (val >> 32);
    axi_sdr_ctrl_poke(device, SET_TX_TIMESTAMPS_LOW, time_low);
    axi_sdr_ctrl_poke(device, SET_TX_TIMESTAMPS_HIGH, time_high);

    return 0;
}

int axi_sdr_ctrl_set_rx_sample_bytes(axi_sdr_ctrl *device, uint32_t val)
{
    axi_sdr_ctrl_poke(device, SET_RX_SAMPL_NUMS, val);
    return 0;
}

int axi_sdr_ctrl_set_packet_capture_start(axi_sdr_ctrl *device, uint32_t val)
{
    axi_sdr_ctrl_poke(device, SET_CAPTURE_ONE_BLOCK, val);
    return 0;
}

int axi_sdr_ctrl_set_sync_rx_timestamps(axi_sdr_ctrl *device, uint64_t val)
{
    uint32_t time_low, time_high;
    time_low = val & 0xFFFFFFFF;
    time_high = (val >> 32);
    axi_sdr_ctrl_poke(device, SET_RX_SYNC_TIMESTAMPS_LOW, time_low);
    axi_sdr_ctrl_poke(device, SET_RX_SYNC_TIMESTAMPS_HIGH, time_high);
    return 0;
}

int axi_sdr_ctrl_set_rx_mode(axi_sdr_ctrl *device, uint32_t val)
{
    axi_sdr_ctrl_poke(device, SET_RX_MODE, val);
    axi_sdr_ctrl_poke(device, SET_RX_MODE_STROBE, 1);
    return 0;
}

int axi_sdr_ctrl_set_rx_mode_exit(axi_sdr_ctrl *device, uint32_t val)
{
    axi_sdr_ctrl_poke(device, SET_RX_MODE_EIXT, 1);
    // printf("-----------mode exit\r\n");
    return 0;
}

int axi_sdr_ctrl_set_rx_stream_start(axi_sdr_ctrl *device, uint32_t val)
{
    axi_sdr_ctrl_poke(device, SET_RX_STREAM_START, 1);
    return 0;
}

int axi_sdr_ctrl_set_channel_enable(axi_sdr_ctrl *device, uint32_t val)
{
    axi_sdr_ctrl_poke(device, SET_CHANNEL_ENABLE, val);
    return 0;
}

int axi_sdr_ctrl_set_dma_s2mm_pkt_per_burst(axi_sdr_ctrl *device, uint32_t val)
{
    axi_sdr_ctrl_poke(device, SET_DMA_S2MM_PKT_PER_BURST, val);
    return 0;
}

int axi_sdr_ctrl_reset_pl(axi_sdr_ctrl *device)
{
    axi_sdr_ctrl_poke(device, SET_DMA_RESET, 1);
    return 0;
}

int axi_sdr_ctrl_set_tx_samples_per_packet(axi_sdr_ctrl *device, uint32_t val)
{
    axi_sdr_ctrl_poke(device, SET_TX_SAMPLES_PER_PACKET, val);
    return 0;
}
int axi_sdr_ctrl_set_tx_source_sel(axi_sdr_ctrl *device, uint32_t val)
{
    axi_sdr_ctrl_poke(device, SET_TX_SOURCE_SEL, val);
    return 0;
}

int axi_sdr_ctrl_set_tx_ignore_timestamps(axi_sdr_ctrl *device, uint32_t val)
{
    axi_sdr_ctrl_poke(device, SET_TX_IGNORE_TIMESTAMPS, val);
    return 0;
}

int axi_sdr_ctrl_set_tx_noise_cfg(axi_sdr_ctrl *device, uint32_t idx_start, uint32_t idx_stop)
{
    axi_sdr_ctrl_poke(device, SET_TX_NOISE_IDX_START, idx_start);
    axi_sdr_ctrl_poke(device, SET_TX_NOISE_IDX_STOP, idx_stop);
    axi_sdr_ctrl_poke(device, SET_TX_NOISE_CFG_UPDATE, 1);
    return 0;
}
int axi_sdr_ctrl_set_tx_dds_ctrl_word(axi_sdr_ctrl *device, uint32_t val)
{
    axi_sdr_ctrl_poke(device, SET_TX_DDS_FREQ_CTRL_WORD, val);
    return 0;
}

int axi_sdr_ctrl_set_swap_iq(axi_sdr_ctrl *device, uint8_t rx_swap, uint8_t tx_swap)
{
    uint8_t swap_ctrl = 0;
    swap_ctrl = (tx_swap << 1 | rx_swap);

    axi_sdr_ctrl_poke(device, SET_SWAP_IQ, swap_ctrl);
    return 0;
}
/*
    0:disable dma mode ,iq data transfer by uoe
    1:enable  dma mode ,iq data transfer by dma
    2:enable  dma test ,iq data distransfer ,only test dma's bandwidth
    3：enable sample & replay mode
*/
int axi_sdr_ctrl_set_dma_mode(axi_sdr_ctrl *device, uint32_t dma_mode)
{
    axi_sdr_ctrl_poke(device, SET_DMA_MODE, dma_mode);
    return 0;
}

int axi_sdr_ctrl_set_max_sample_bytes_per_packet(axi_sdr_ctrl *device, uint32_t packet_bytes)
{
    axi_sdr_ctrl_poke(device, SET_MAX_SAMPLE_BYTES_PER_PACKET, packet_bytes);
    return 0;
}

int axi_sdr_ctrl_set_fc_window(axi_sdr_ctrl *device, uint32_t window)
{
    axi_sdr_ctrl_poke(device, SET_FC_WINDOW, window);
    return 0;
}

int axi_sdr_ctrl_set_sync_config(axi_sdr_ctrl *device, uint8_t sync_in, uint8_t pps_select)
{
    uint32_t sync_cfg = ((uint32_t)(sync_in & 0x1u) << 2) | (uint32_t)(pps_select & 0x3u);
    axi_sdr_ctrl_poke(device, SET_TIME_SYNC, sync_cfg);
    return 0;
}

int axi_sdr_ctrl_set_sample_rate_hb_enable(axi_sdr_ctrl *device, uint32_t hb_enable)
{
    axi_sdr_ctrl_poke(device, SET_SAMP_RATE_CHOISE, hb_enable);
    /*
    0: direct GC080x sample-rate path
    1: legacy FPGA halfband path
    */
    return 0;
}

int axi_sdr_ctrl_set_hb_chain_sel(axi_sdr_ctrl *device, uint32_t hb_chain_sel)
{
    axi_sdr_ctrl_poke(device, SET_HB_CHAIN_SEL, hb_chain_sel);
    return 0;
}

int axi_sdr_ctrl_set_rffront_lna(axi_sdr_ctrl *device, uint32_t en)
{
    axi_sdr_ctrl_poke(device, SET_RF_FRONT_LNA, en);
    return 0;
} // 1:en;0:disen
int axi_sdr_ctrl_set_rffront_pa(axi_sdr_ctrl *device, uint32_t en)
{
    axi_sdr_ctrl_poke(device, SET_RF_FRONT_PA, en);
    return 0;
} // 1:en;0:disen

int axi_sdr_ctrl_set_rffront_rband(axi_sdr_ctrl *device, uint32_t rband)
{
    axi_sdr_ctrl_poke(device, SET_RF_FRONT_RBAND, rband);
    return 0;
} // 0:30-435;1:435-900;2:900-1950;3:1950-6000mhz

int axi_sdr_ctrl_set_rffront_tband(axi_sdr_ctrl *device, uint32_t tband)
{
    axi_sdr_ctrl_poke(device, SET_RF_FRONT_TBAND, tband);
    return 0;
} // 0:50-3000mhz;1:3000-6000mhz

int axi_sdr_ctrl_set_rffront_rdsa_att(axi_sdr_ctrl *device, uint32_t das_att)
{
    axi_sdr_ctrl_poke(device, SET_RF_FRONT_DSA_ATT, das_att);
    return 0;
} /*
     0:ref_statu
     2:0.5db
     4:1db
     8:2db
     16:4db
     32:8db
     64:16db
     126:32db
 */
int axi_sdr_ctrl_set_mac_address(axi_sdr_ctrl *device, uint64_t mac)
{

    uint32_t high = (uint32_t)(mac >> 32) & 0xFFFF;
    uint32_t low = (uint32_t)mac & 0xFFFFFFFF;

    axi_sdr_ctrl_poke(device, SET_MAC_ADDRESS_HIGH, high);
    axi_sdr_ctrl_poke(device, SET_MAC_ADDRESS_LOW, low);
    return 0;
}

int axi_sdr_ctrl_set_ip_address(axi_sdr_ctrl *device, uint32_t ip)
{
    axi_sdr_ctrl_poke(device, SET_IP_ADDRESS, ip);
    return 0;
}

int axi_sdr_ctrl_set_lmx2594_dynamic_en(axi_sdr_ctrl *device, uint32_t en)
{
    axi_sdr_ctrl_poke(device, SET_LMX2594_DYNAMIC_EN, en);
    return 0;
}

int axi_sdr_ctrl_set_lmx2594_dynamic_num(axi_sdr_ctrl *device, uint32_t num)
{
    axi_sdr_ctrl_poke(device, SET_LMX2594_DYNAMIC_NUM, num);
    return 0;
}

int axi_sdr_ctrl_set_lmx2594_dynamic_n(axi_sdr_ctrl *device, uint32_t n)
{
    axi_sdr_ctrl_poke(device, SET_LMX2594_DYNAMIC_N, n);
    return 0;
}

int axi_sdr_ctrl_set_lmx2594_port_a_en(axi_sdr_ctrl *device, uint32_t en)
{
    axi_sdr_ctrl_poke(device, SET_LMX2594_PORT_A_EN, en);
    return 0;
}

int axi_sdr_ctrl_set_lmx2594_port_b_en(axi_sdr_ctrl *device, uint32_t en)
{
    axi_sdr_ctrl_poke(device, SET_LMX2594_PORT_B_EN, en);
    return 0;
}

int axi_sdr_ctrl_set_lmx2594_vco_ena(axi_sdr_ctrl *device, uint32_t en)
{
    axi_sdr_ctrl_poke(device, SET_LMX2594_VCO_ENA, en);
    return 0;
}

int axi_sdr_ctrl_set_lmx2594_vco_enb(axi_sdr_ctrl *device, uint32_t en)
{
    axi_sdr_ctrl_poke(device, SET_LMX2594_VCO_ENB, en);
    return 0;
}

int axi_sdr_ctrl_set_vcxo_dac_mode(axi_sdr_ctrl *device, uint32_t mode)
{
    axi_sdr_ctrl_poke(device, SET_VCXO_DAC_MODE, mode);
    return 0;
}

int axi_sdr_ctrl_set_vcxo_dac_user_value(axi_sdr_ctrl *device, uint32_t val)
{
    axi_sdr_ctrl_poke(device, SET_VCXO_DAC_USER_SET_VALUE, val);
    return 0;
}

int axi_sdr_ctrl_set_vcxo_dac_ref_sel(axi_sdr_ctrl *device, uint32_t ref_sel)
{
    axi_sdr_ctrl_poke(device, SET_VCXO_DAC_REF_SEL, ref_sel);
    return 0;
}

int axi_sdr_ctrl_set_clkin_10mhz_en(axi_sdr_ctrl *device, uint32_t en)
{
    axi_sdr_ctrl_poke(device, SET_CLKIN_10MHZ_EN, en ? 1u : 0u);
    return 0;
}

int axi_sdr_ctrl_set_dma_rx_bytes_len(axi_sdr_ctrl *device, uint32_t bytes_len)
{
    axi_sdr_ctrl_poke(device, SET_DMA_RX_BYTES_LEN, bytes_len);
    return 0;
}

int axi_sdr_ctrl_set_dma_rx_start(axi_sdr_ctrl *device)
{
    axi_sdr_ctrl_poke(device, SET_DMA_RX_START, 1);
    return 0;
}

int axi_sdr_ctrl_set_replay_start(axi_sdr_ctrl *device, uint32_t len)
{
    // Set replay length
    axi_sdr_ctrl_poke(device, SET_REPLAY_LEN, len);
    axi_sdr_ctrl_poke(device, SET_REPLAY_STOP, 0);
    axi_sdr_ctrl_poke(device, SET_REPLAY_START, 0);
    usleep(50);
    // Start replay (pulse high)
    axi_sdr_ctrl_poke(device, SET_REPLAY_START, 1);
    usleep(50);
    // Stop replay (pulse low)
    axi_sdr_ctrl_poke(device, SET_REPLAY_START, 0);

    return 0;
}

int axi_sdr_ctrl_set_replay_stop(axi_sdr_ctrl *device)
{
    axi_sdr_ctrl_poke(device, SET_REPLAY_STOP, 0);
    usleep(50);
    axi_sdr_ctrl_poke(device, SET_REPLAY_STOP, 1);
    usleep(50);
    axi_sdr_ctrl_poke(device, SET_REPLAY_STOP, 0);
    return 0;
}

uint32_t axi_sdr_ctrl_get_transfered_len_rply(axi_sdr_ctrl *device)
{
    return axi_sdr_ctrl_peek(device, GET_TRANSFERED_LEN_RPLY);
}

int axi_sdr_ctrl_set_capture_start(axi_sdr_ctrl *device, uint32_t len, uint32_t size)
{
    // Set capture length
    axi_sdr_ctrl_poke(device, SET_CAPTURE_LEN, len);
    // Set DMA block size
    axi_sdr_ctrl_poke(device, SET_DMA_BLOCK_SIZE, size);
    // Initialize capture start to low
    axi_sdr_ctrl_poke(device, SET_CAPTURE_START, 0);
    usleep(50);
    // Start capture (pulse high)
    axi_sdr_ctrl_poke(device, SET_CAPTURE_START, 1);
    usleep(50);
    // Stop capture (pulse low)
    axi_sdr_ctrl_poke(device, SET_CAPTURE_START, 0);
    return 0;
}

uint32_t axi_sdr_ctrl_get_dma_is_ready(axi_sdr_ctrl *device)
{
    return axi_sdr_ctrl_peek(device, GET_DMA_IS_READY) & 0x1u;
}

uint32_t axi_sdr_ctrl_get_transfered_len_samp(axi_sdr_ctrl *device)
{
    return axi_sdr_ctrl_peek(device, GET_TRANSFERED_LEN_SAMP);
}

int axi_sdr_ctrl_configure_lmx2594_lo(axi_sdr_ctrl *device,
                                      uint32_t target_lo_mhz,
                                      uint32_t port_a_en,
                                      uint32_t port_b_en,
                                      uint32_t dynamic_en)
{
    uint32_t fvco_mhz;
    uint32_t vco_enable;
    uint32_t n_value;
    uint32_t num_value;
    uint32_t remainder_mhz;

    if (device == NULL)
    {
        return -1;
    }

    if ((target_lo_mhz == 0u) || (target_lo_mhz >= LMX2594_LO_MAX_MHZ))
    {
        return -1;
    }

    if (target_lo_mhz < LMX2594_LO_VCO_BYPASS_THRESHOLD_MHZ)
    {
        vco_enable = 0u;
        fvco_mhz = target_lo_mhz * 2u;
    }
    else
    {
        vco_enable = 1u;
        fvco_mhz = target_lo_mhz;
    }

    n_value = fvco_mhz / LMX2594_FPD_MHZ;
    remainder_mhz = fvco_mhz % LMX2594_FPD_MHZ;
    num_value = (remainder_mhz * LMX2594_DEN) / LMX2594_FPD_MHZ;

    axi_sdr_ctrl_set_lmx2594_vco_ena(device, vco_enable);
    axi_sdr_ctrl_set_lmx2594_vco_enb(device, vco_enable);
    axi_sdr_ctrl_set_lmx2594_port_a_en(device, port_a_en ? 1u : 0u);
    axi_sdr_ctrl_set_lmx2594_port_b_en(device, port_b_en ? 1u : 0u);
    axi_sdr_ctrl_set_lmx2594_dynamic_n(device, n_value);
    axi_sdr_ctrl_set_lmx2594_dynamic_num(device, num_value);
    axi_sdr_ctrl_set_lmx2594_dynamic_en(device, dynamic_en ? 1u : 0u);
    if (dynamic_en)
    {
        usleep(1000);
        axi_sdr_ctrl_set_lmx2594_dynamic_en(device, 0u);
    }

    return 0;
}

int axi_sdr_ctrl_eeprom_write(axi_sdr_ctrl *device,
                              uint16_t addr,
                              uint8_t w_num,
                              const uint8_t *w_data)
{
    uint8_t i;

    if ((device == NULL) || (w_data == NULL) || (w_num == 0u))
    {
        return -1;
    }

    for (i = 0u; i < w_num; i++)
    {
        uint32_t waited_us = 0u;
        uint32_t status = 0u;
        uint32_t ctrl = 0x00000100u | (uint32_t)w_data[i];

        axi_sdr_ctrl_poke(device, SET_EEPROM_IIC_ADDR, (uint32_t)(addr + i));

        axi_sdr_ctrl_poke(device, SET_EEPROM_IIC_CTRL, ctrl | 0x00004000u);
        usleep(10);
        axi_sdr_ctrl_poke(device, SET_EEPROM_IIC_CTRL, ctrl);

        while (waited_us < 100000u)
        {
            status = axi_sdr_ctrl_peek(device, GET_EEPROM_IIC_CTRL);
            if ((status & 0x00000200u) != 0u)
            {
                break;
            }
            usleep(10);
            waited_us += 10u;
        }
        if ((status & 0x00000200u) == 0u)
        {
            printf("EEPROM write timeout: addr=0x%04X status=0x%08X\r\n",
                   (uint16_t)(addr + i),
                   status);
            return -1;
        }

        if ((status & 0x00000100u) == 0u)
        {
            waited_us = 0u;
            while (waited_us < 100000u)
            {
                status = axi_sdr_ctrl_peek(device, GET_EEPROM_IIC_CTRL);
                if ((status & 0x00000100u) != 0u)
                {
                    break;
                }
                usleep(10);
                waited_us += 10u;
            }
            if ((status & 0x00000100u) == 0u)
            {
                printf("EEPROM write done timeout: addr=0x%04X status=0x%08X\r\n",
                       (uint16_t)(addr + i),
                       status);
                return -1;
            }
        }

        usleep(5000);
    }

    return 0;
}

int axi_sdr_ctrl_eeprom_read(axi_sdr_ctrl *device,
                             uint16_t addr,
                             uint8_t r_num,
                             uint8_t *r_data)
{
    uint8_t i;

    if ((device == NULL) || (r_data == NULL) || (r_num == 0u))
    {
        return -1;
    }

    for (i = 0u; i < r_num; i++)
    {
        r_data[i] = 0u;
    }

    for (i = 0u; i < r_num; i++)
    {
        uint32_t waited_us = 0u;
        uint32_t status = 0u;

        axi_sdr_ctrl_poke(device, SET_EEPROM_IIC_ADDR, (uint32_t)(addr + i));

        axi_sdr_ctrl_poke(device, SET_EEPROM_IIC_CTRL, 0x00208000u);
        usleep(10);
        axi_sdr_ctrl_poke(device, SET_EEPROM_IIC_CTRL, 0x00008000u);

        while (waited_us < 100000u)
        {
            status = axi_sdr_ctrl_peek(device, GET_EEPROM_IIC_CTRL);
            if ((status & 0x00000400u) != 0u)
            {
                break;
            }
            usleep(10);
            waited_us += 10u;
        }
        if ((status & 0x00000400u) == 0u)
        {
            printf("EEPROM read timeout: addr=0x%04X status=0x%08X\r\n",
                   (uint16_t)(addr + i),
                   status);
            return -1;
        }

        r_data[i] = (uint8_t)(status & 0xFFu);

        if ((status & 0x00000100u) == 0u)
        {
            waited_us = 0u;
            while (waited_us < 100000u)
            {
                status = axi_sdr_ctrl_peek(device, GET_EEPROM_IIC_CTRL);
                if ((status & 0x00000100u) != 0u)
                {
                    break;
                }
                usleep(10);
                waited_us += 10u;
            }
            if ((status & 0x00000100u) == 0u)
            {
                printf("EEPROM read done timeout: addr=0x%04X status=0x%08X\r\n",
                       (uint16_t)(addr + i),
                       status);
                return -1;
            }
        }
    }

    return 0;
}
