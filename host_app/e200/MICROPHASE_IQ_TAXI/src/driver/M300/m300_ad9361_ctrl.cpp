#include "m300_ad9361_ctrl.hpp"

#include <algorithm>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

#include "m300_xdma_protocol.hpp"

extern "C" {
#include "ad9361.h"
#include "ad9361_api.h"
#include "axi_dac_core.h"
#include "m300_ad9361_defaults.h"
}

using namespace sdr::driver;

namespace {
constexpr uint32_t kM300Ad9361BaseAddr = 0x44a00000u;
constexpr uint32_t kM300Ad9361RxBaseAddr = kM300Ad9361BaseAddr;
constexpr uint32_t kM300Ad9361TxBaseAddr = kM300Ad9361BaseAddr + 0x4000u;
constexpr uint32_t kDefaultBandwidthHz = 18000000u;
constexpr uint8_t kVcoLockMask = 0x02u;

class scoped_noos_context
{
public:
    explicit scoped_noos_context(m300_noos_context* context)
        : _previous(m300_noos_get_active_context())
    {
        m300_noos_set_active_context(context);
    }

    ~scoped_noos_context()
    {
        m300_noos_set_active_context(_previous);
    }

private:
    m300_noos_context* _previous;
};

void check_noos(int32_t ret, const char* what)
{
    if (ret < 0) {
        throw std::runtime_error(std::string("M300 AD9361 ") + what +
                                 " failed, ret=" + std::to_string(ret));
    }
}

uint32_t bandwidth_for_rate(uint32_t rate_hz)
{
    const uint32_t bw = static_cast<uint32_t>(
        std::min<uint64_t>(static_cast<uint64_t>(rate_hz) * 3u / 4u,
                           kDefaultBandwidthHz));
    return std::max<uint32_t>(bw, 200000u);
}

void check_rfpll_locks(ad9361_rf_phy* phy)
{
    const uint8_t rx_lock = ad9361_spi_read(phy->spi,
                                            REG_RX_CP_OVERRANGE_VCO_LOCK);
    const uint8_t tx_lock = ad9361_spi_read(phy->spi,
                                            REG_TX_CP_OVERRANGE_VCO_LOCK);

    if (((rx_lock & kVcoLockMask) == 0u) || ((tx_lock & kVcoLockMask) == 0u)) {
        std::ostringstream oss;
        oss << "M300 AD9361 RFPLL lock failed after init, rx[0x247]=0x"
            << std::hex << static_cast<unsigned>(rx_lock)
            << " tx[0x287]=0x" << static_cast<unsigned>(tx_lock);
        throw std::runtime_error(oss.str());
    }
}
}

m300_ad9361_ctrl::m300_ad9361_ctrl(const m300_xdma_ctrl::sptr& ctrl)
    : _context(ctrl)
{
}

m300_ad9361_ctrl::~m300_ad9361_ctrl()
{
    scoped_noos_context active(&_context);
    if (_tx_dac) {
        (void)axi_dac_remove(_tx_dac);
        _tx_dac = nullptr;
    }
    if (_phy) {
        _phy->tx_dac = nullptr;
        (void)ad9361_remove(_phy);
        _phy = nullptr;
    }
}

void m300_ad9361_ctrl::init()
{
    init(m300_ad9361_init_options{});
}

void m300_ad9361_ctrl::init(const m300_ad9361_init_options& options)
{
    if (_initialized) {
        return;
    }

    scoped_noos_context active(&_context);

    m300_default_rx_adc_init.base = kM300Ad9361RxBaseAddr;
    m300_default_tx_dac_init.base = kM300Ad9361TxBaseAddr;

    static axi_dac_channel tx_channels[4] = {};
    for (auto& channel : tx_channels) {
        channel.sel = AXI_DAC_DATA_SEL_DMA;
    }
    m300_default_tx_dac_init.channels = tx_channels;

    AD9361_InitParam init_param = m300_ad9361_default_init_param_template;
    init_param.spi_param.device_id = 0;
    init_param.spi_param.chip_select = 0;
    init_param.gpio_resetb.number = M300_GPIO_AD9361_RESETB;
    init_param.gpio_resetb.platform_ops = &m300_gpio_ops;
    init_param.gpio_sync.number = -1;
    init_param.gpio_sync.platform_ops = &m300_gpio_ops;
    init_param.gpio_cal_sw1.number = -1;
    init_param.gpio_cal_sw1.platform_ops = &m300_gpio_ops;
    init_param.gpio_cal_sw2.number = -1;
    init_param.gpio_cal_sw2.platform_ops = &m300_gpio_ops;
    init_param.rx_adc_init = &m300_default_rx_adc_init;
    init_param.tx_dac_init = &m300_default_tx_dac_init;
    init_param.reference_clk_rate = options.reference_clk_rate_hz;
    init_param.aux_adc_rate = options.reference_clk_rate_hz;
    init_param.rx_synthesizer_frequency_hz = options.rx_lo_hz;
    init_param.tx_synthesizer_frequency_hz = options.tx_lo_hz;
    init_param.rf_rx_bandwidth_hz = options.bandwidth_hz;
    init_param.rf_tx_bandwidth_hz = options.bandwidth_hz;
    init_param.tx_attenuation_mdB = options.tx_attenuation_mdB;
    if (options.skip_initial_digital_tune) {
        init_param.digital_interface_tune_skip_mode = 2;
    }

    std::cout << "noos_init reference_clk_rate=" << init_param.reference_clk_rate
              << " xo_disable_use_ext_refclk_enable="
              << static_cast<uint32_t>(init_param.xo_disable_use_ext_refclk_enable)
              << " aux_adc_rate=" << init_param.aux_adc_rate
              << " digital_tune_skip="
              << static_cast<uint32_t>(init_param.digital_interface_tune_skip_mode)
              << "\n";

    check_noos(ad9361_init(&_phy, &init_param), "init");
    check_rfpll_locks(_phy);
    check_noos(ad9361_set_tx_fir_config(_phy,
                                         m300_ad9361_tx_fir_config_template),
               "TX FIR config");
    check_noos(ad9361_set_rx_fir_config(_phy,
                                         m300_ad9361_rx_fir_config_template),
               "RX FIR config");

    check_noos(axi_dac_init(&_tx_dac, &m300_default_tx_dac_init), "TX DAC init");
    _phy->tx_dac = _tx_dac;
    check_noos(axi_dac_set_datasel(_tx_dac, -1, AXI_DAC_DATA_SEL_DMA),
               "TX DAC DMA select");

    check_noos(ad9361_set_rx_sampling_freq(_phy, options.sample_rate_hz),
               "default RX sample rate");
    check_noos(ad9361_set_tx_sampling_freq(_phy, options.sample_rate_hz),
               "default TX sample rate");
    check_noos(ad9361_set_rx_rf_bandwidth(_phy, options.bandwidth_hz),
               "default RX bandwidth");
    check_noos(ad9361_set_tx_rf_bandwidth(_phy, options.bandwidth_hz),
               "default TX bandwidth");
    check_noos(ad9361_set_rx_gain_control_mode(_phy, RX1, RF_GAIN_MGC),
               "RX1 MGC mode");
    check_noos(ad9361_set_rx_gain_control_mode(_phy, RX2, RF_GAIN_MGC),
               "RX2 MGC mode");
    check_noos(ad9361_set_rx_rf_gain(_phy, RX1, options.rx_gain_db),
               "default RX1 gain");
    check_noos(ad9361_set_rx_rf_gain(_phy, RX2, options.rx_gain_db),
               "default RX2 gain");
    check_noos(ad9361_set_tx_attenuation(_phy, TX1, options.tx_attenuation_mdB),
               "default TX1 attenuation");
    check_noos(ad9361_set_tx_attenuation(_phy, TX2, options.tx_attenuation_mdB),
               "default TX2 attenuation");

    _initialized = true;

    if (options.run_post_init_digital_tune) {
        tune_digital_interface();
    }
}

bool m300_ad9361_ctrl::initialized() const
{
    return _initialized;
}

void m300_ad9361_ctrl::tune_digital_interface()
{
    scoped_noos_context active(&_context);
    require_initialized();

    _phy->pdata->dig_interface_tune_skipmode = 0;
    check_noos(ad9361_dig_tune(
                   _phy, 61440000u,
                   static_cast<dig_tune_flags>(BE_VERBOSE | BE_MOREVERBOSE)),
               "digital interface tune");
}

void m300_ad9361_ctrl::require_initialized()
{
    if (!_initialized) {
        init();
    }
}

uint8_t m300_ad9361_ctrl::rx_channel(size_t channel) const
{
    return channel == 2 ? RX2 : RX1;
}

uint8_t m300_ad9361_ctrl::tx_channel(size_t channel) const
{
    return channel == 2 ? TX2 : TX1;
}

void m300_ad9361_ctrl::set_sample_rate(uint32_t rate_hz)
{
    scoped_noos_context active(&_context);
    require_initialized();
    const uint32_t bandwidth = bandwidth_for_rate(rate_hz);
    check_noos(ad9361_set_rx_sampling_freq(_phy, rate_hz), "set RX sample rate");
    check_noos(ad9361_set_tx_sampling_freq(_phy, rate_hz), "set TX sample rate");
    check_noos(ad9361_set_rx_rf_bandwidth(_phy, bandwidth), "set RX bandwidth");
    check_noos(ad9361_set_tx_rf_bandwidth(_phy, bandwidth), "set TX bandwidth");
}

void m300_ad9361_ctrl::set_rx_freq(uint64_t freq_hz, size_t channel)
{
    (void)channel;
    scoped_noos_context active(&_context);
    require_initialized();
    check_noos(ad9361_set_rx_lo_freq(_phy, freq_hz), "set RX LO");
}

void m300_ad9361_ctrl::set_tx_freq(uint64_t freq_hz, size_t channel)
{
    (void)channel;
    scoped_noos_context active(&_context);
    require_initialized();
    check_noos(ad9361_set_tx_lo_freq(_phy, freq_hz), "set TX LO");
}

void m300_ad9361_ctrl::set_rx_gain(uint32_t gain_db, size_t channel)
{
    scoped_noos_context active(&_context);
    require_initialized();
    const uint8_t ch = rx_channel(channel);
    check_noos(ad9361_set_rx_gain_control_mode(_phy, ch, RF_GAIN_MGC),
               "set RX gain mode");
    check_noos(ad9361_set_rx_rf_gain(_phy, ch, static_cast<int32_t>(gain_db)),
               "set RX gain");
}

void m300_ad9361_ctrl::set_tx_atten(uint32_t atten_db, size_t channel)
{
    scoped_noos_context active(&_context);
    require_initialized();
    const uint32_t attenuation_mdB = atten_db * 1000u;
    check_noos(ad9361_set_tx_attenuation(_phy, tx_channel(channel), attenuation_mdB),
               "set TX attenuation");
}
