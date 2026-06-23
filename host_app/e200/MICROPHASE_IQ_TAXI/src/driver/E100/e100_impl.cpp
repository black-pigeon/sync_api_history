#include "./e100_impl.hpp"
#include "./local_e100_regs.hpp"
#include <cstring>
#include <iostream>
#include <stdexcept>
using namespace e100;

namespace {
constexpr double kSampleRateCommandTimeoutSec = 25.0;
constexpr size_t kControlSocketBufferBytes = 1u * 1024u * 1024u;
constexpr size_t kStreamSocketBufferBytes = 64u * 1024u * 1024u;
constexpr size_t kRxStreamRecvFrames = 2048u;
constexpr size_t kTxStreamSendFrames = 64u;

void send_stream_hello(const zero_copy_if::sptr& xport, const char* payload)
{
    const size_t payload_len = std::strlen(payload);
    managed_send_buffer::sptr send_buffer = xport->get_send_buff(0.1, static_cast<uint32_t>(payload_len));
    if (!send_buffer) {
        throw std::runtime_error("failed to allocate stream hello buffer");
    }

    std::memcpy(send_buffer->cast<void*>(), payload, payload_len);
    send_buffer->commit(payload_len);
}
}

E100Impl::E100Impl(const std::string port) {
    if(! e100_init(port))
    {
        printf("e100 init failed\n");
        initial_success = false;
    }
}

bool E100Impl::isInitialSuccess(){
    return initial_success;
}

E100Impl::~E100Impl() {
    #ifdef _WIN32
        WSACleanup();
    #endif
}

bool E100Impl::e100_init(const std::string port) {
    #ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        throw std::runtime_error("WSAStartup failed");
    }
    #endif
    zero_copy_xport_params default_buff_args;
    default_buff_args.send_frame_size = 1500-20-8;
    default_buff_args.recv_frame_size = 1500-20-8;
    default_buff_args.num_send_frames = 16;
    default_buff_args.num_recv_frames = 16;
    default_buff_args.send_buff_size = kControlSocketBufferBytes;
    default_buff_args.recv_buff_size = kControlSocketBufferBytes;
    _udp_ctrl =  udp_zero_copy::make(port,BOOST_STRINGIZE(MICROPHASE_e100_UDP_CTRL_PORT),default_buff_args);
    _local_bus = std::make_shared<local_ctrl>(_udp_ctrl,0x70,8192);

    default_buff_args.num_send_frames = 16;
    default_buff_args.num_recv_frames = kRxStreamRecvFrames;
    default_buff_args.send_buff_size = kStreamSocketBufferBytes;
    default_buff_args.recv_buff_size = kStreamSocketBufferBytes;
    _udp_rx_stream= udp_zero_copy::make(port, BOOST_STRINGIZE(MICROPHASE_e100_UDP_DATA_RX_PORT),default_buff_args);
    _rx_stream_bus = std::make_shared<local_ctrl>(_udp_rx_stream,0x71,8192);

    default_buff_args.num_send_frames = kTxStreamSendFrames;
    default_buff_args.num_recv_frames = 16;
    _udp_tx_stream= udp_zero_copy::make(port, BOOST_STRINGIZE(MICROPHASE_e100_UDP_DATA_TX_PORT),default_buff_args);
    _tx_stream_bus = std::make_shared<local_ctrl>(_udp_tx_stream,0x72,8192);

    _local_bus->poke32(SET_CMD_PORT, 0);
    // UOE learns the host source IP:port from the first UDP packet on each data socket.
    send_stream_hello(_udp_rx_stream, "E100-RX-HELLO");
    send_stream_hello(_udp_tx_stream, "E100-TX-HELLO");
    set_channel_enable(1);

    return true;
}

std::shared_ptr<local_ctrl> E100Impl::get_local_bus(){
    return _local_bus;
}

std::shared_ptr<local_ctrl> E100Impl::get_rx_stream_bus(){
    return _rx_stream_bus;
}

std::shared_ptr<local_ctrl> E100Impl::get_tx_stream_bus(){
    return _tx_stream_bus;
}

// void E100Impl::setup_ctrl(const std::string& addr=MICROPHASE_e100_UDP_ADDR,const std::string& port=MICROPHASE_e100_UDP_CTRL_PORT,const zero_copy_xport_params& default_buff_args){
//     _udp_ctrl =  udp_zero_copy::make(addr, port, default_buff_args);
//     _local_bus = std::make_shared<local_ctrl>(_udp_ctrl,0x70,8192);
// }

// void E100Impl::setup_recv(const std::string& addr = MICROPHASE_e100_UDP_ADDR,const std::string& port = MICROPHASE_e100_UDP_DATA_RX_PORT,const zero_copy_xport_params& default_buff_args){
//     _udp_rx_stream= udp_zero_copy::make(addr,port,default_buff_args);
//     _rx_stream_bus = std::make_shared<local_ctrl>(_udp_rx_stream,0x71,8192);
// }

// void E100Impl::setup_send(const std::string& addr = MICROPHASE_e100_UDP_ADDR,const std::string& port = MICROPHASE_e100_UDP_DATA_TX_PORT,const zero_copy_xport_params& default_buff_args){
//     _udp_tx_stream= udp_zero_copy::make(addr,port,default_buff_args);
//     _tx_stream_bus = std::make_shared<local_ctrl>(_udp_tx_stream,0x72,8192);
// }

std::string E100Impl::get_device_name(){
    return "E100";
}

const DeviceProfile& E100Impl::get_profile() const
{
    return e100_udp_profile();
}

rx_streamer::sptr E100Impl::get_rx_stream() {
    std::lock_guard<std::mutex> lock(_transport_setup_mutex);

    std::shared_ptr<recv_packet_streamer> my_stream;
    if(! my_stream)
        my_stream = std::make_shared<recv_packet_streamer>(_local_bus,_rx_stream_bus);

    return my_stream;
}

tx_streamer::sptr E100Impl::get_tx_stream(){
    std::lock_guard<std::mutex> lock(_transport_setup_mutex);

    std::shared_ptr<send_packet_streamer> my_stream;
    if(! my_stream)
        my_stream = std::make_shared<send_packet_streamer>(_local_bus,_tx_stream_bus);

    return my_stream;
}

void E100Impl::setTimestamp(uint64_t time_stamp, uint32_t mode) {
    _local_bus->poke64(CUSTOM_SET_VITA_TIMESTAMP_ADDR, time_stamp);
    _local_bus->poke32(CUSTOM_SET_TIME_MODE_ADDR, mode);
}

uint64_t E100Impl::getTimeTicks() {
    return  _local_bus->peek64(CUSTOM_RB_GET_VITA_TIME_ADDR);
}

void E100Impl::set_channel_enable(uint32_t channel_enable) {
    std::lock_guard<std::mutex> lock(_settings_mutex);
    if (_channel_enable_valid && _channel_enable == channel_enable) {
        return;
    }
    _local_bus->poke32(CUSTOM_SET_CHANNEL_ENABLE_ADDR, channel_enable);
    _channel_enable = channel_enable;
    _channel_enable_valid = true;
}

uint32_t E100Impl::getSampleRate(){
    return _local_bus->peek32(CUSTOM_RB_GET_SAMPLE_CLOCK_RATE_ADDR, kSampleRateCommandTimeoutSec);
}

void E100Impl::setSampleRate(double rate){
    // _local_bus->poke32(CUSTOM_SET_SAMPLE_CLOCK_RATE_ADDR,uint32_t(rate));
    const uint32_t target_rate = uint32_t(rate);
    std::lock_guard<std::mutex> lock(_settings_mutex);
    if (_sample_rate_valid && _sample_rate_hz == target_rate) {
        return;
    }
    try {
        _local_bus->poke32(CUSTOM_SET_SAMPLE_RATE_DY, target_rate, kSampleRateCommandTimeoutSec);
        _sample_rate_hz = target_rate;
        _sample_rate_valid = true;
    } catch (const std::runtime_error& ex) {
        std::cerr << "set sample rate command timeout, checking readback: "
                  << ex.what() << std::endl;
        const uint32_t actual_rate =
            _local_bus->peek32(CUSTOM_RB_GET_SAMPLE_CLOCK_RATE_ADDR, kSampleRateCommandTimeoutSec);
        if (actual_rate == target_rate) {
            std::cerr << "set sample rate completed despite missing ACK" << std::endl;
            _sample_rate_hz = target_rate;
            _sample_rate_valid = true;
            return;
        }
        throw;
    }
}

void E100Impl::set_rx_freq(uint64_t rx_lo,size_t channel){
    std::lock_guard<std::mutex> lock(_settings_mutex);
    if (_rx_freq_valid && _rx_freq == rx_lo) {
        return;
    }
    _local_bus->poke64(CUSTOM_SET_RX_CH1_LO_FREQ_ADDR, rx_lo);
    _rx_freq = rx_lo;
    _rx_freq_valid = true;
}
void E100Impl::set_tx_freq(uint64_t tx_lo,size_t channel){
    std::lock_guard<std::mutex> lock(_settings_mutex);
    if (_tx_freq_valid && _tx_freq == tx_lo) {
        return;
    }
    _local_bus->poke64(CUSTOM_SET_TX_CH1_LO_FREQ_ADDR, tx_lo);
    _tx_freq = tx_lo;
    _tx_freq_valid = true;
}

uint64_t E100Impl::get_rx_freq(size_t channel){
    uint64_t lo_freq = 0;
    uint32_t rx0_lo_low  = _local_bus->peek32(CUSTOM_RB_GET_RX_CH1_LO_FREQ_LOW_ADDR);
    uint32_t rx0_lo_high = _local_bus->peek32(CUSTOM_RB_GET_RX_CH1_LO_FREQ_HIGH_ADDR);

    lo_freq = (static_cast<uint64_t>(rx0_lo_high) << 32) |
                static_cast<uint64_t>(rx0_lo_low);
    return lo_freq;
}

uint64_t E100Impl::get_tx_freq(size_t channel){
    uint64_t lo_freq = 0;
    uint32_t tx0_lo_low  = _local_bus->peek32(CUSTOM_RB_GET_TX_CH1_LO_FREQ_LOW_ADDR);
    uint32_t tx0_lo_high = _local_bus->peek32(CUSTOM_RB_GET_TX_CH1_LO_FREQ_HIGH_ADDR);

    lo_freq = (static_cast<uint64_t>(tx0_lo_high) << 32) |
                    static_cast<uint64_t>(tx0_lo_low);

    return lo_freq;
}

uint32_t E100Impl::get_rx_gain(size_t channel){
    uint32_t gain_value = 0;
    gain_value = _local_bus->peek32(CUSTOM_RB_GET_RX_CH1_GAIN_ADDR);

    return gain_value;
}

uint32_t E100Impl::get_tx_atten(size_t channel){
    uint32_t atten_value = 0;
    atten_value = _local_bus->peek32(CUSTOM_RB_GET_TX_CH1_ATTEN_ADDR);
    return atten_value;
}

void E100Impl::set_rx_gain(uint32_t rx_gain, size_t channel){
    uint32_t gain = (uint32_t)(rx_gain);
    std::lock_guard<std::mutex> lock(_settings_mutex);
    if (_rx_gain_valid && _rx_gain == gain) {
        return;
    }
    _local_bus->poke32(CUSTOM_SET_RX_CH1_GAIN_ADDR, gain);
    _rx_gain = gain;
    _rx_gain_valid = true;
}

void E100Impl::set_tx_atten(uint32_t tx_atten, size_t channel){
    std::lock_guard<std::mutex> lock(_settings_mutex);
    if (_tx_atten_valid && _tx_atten == tx_atten) {
        return;
    }
    _local_bus->poke32(CUSTOM_SET_TX_CH1_ATTEN_ADDR, tx_atten);
    _tx_atten = tx_atten;
    _tx_atten_valid = true;
}

void E100Impl::set_dma_mode(uint32_t mode){
    std::lock_guard<std::mutex> lock(_settings_mutex);
    if (_dma_mode_valid && _dma_mode == mode) {
        return;
    }
    _local_bus->poke32(CUSTOM_SET_DMA_MODE,mode);
    _dma_mode = mode;
    _dma_mode_valid = true;
}
