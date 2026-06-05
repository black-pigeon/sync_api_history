#include "e100Device.hpp"

E100Device::E100Device(const SoapySDR::Kwargs &args){
    std::string iface = args.count("iface") ? args.at("iface") : "udp";
    if (iface == "udp"){
        device = std::make_shared<E100Impl>(args.at("addr"));
        std::cout << "Making E100Impl" << std::endl;
        //uoe
        device->set_dma_mode(0);
        timestamp = device->getTimeTicks();
    }
    if(device == nullptr)
        std::cout << "makeDevice fail" << std::endl;
}

E100Device::~E100Device(){
    if(rx_stream != nullptr){
       
    }
}

void E100Device::startRxStreamLocked()
{
    if (!rx_stream) {
        return;
    }

    uint64_t timestampe = 0;
    rx_stream->set_rx_mode(STREAM_MODE);
    size_t sample_nums = 1472 - 16;
    rx_stream->set_max_sample_nums_per_packet(sample_nums / 4);
    rx_stream->set_recv_param(STREAM_MODE, 4096, timestampe, 1, 0);
    _rx_stream_active = true;
    _current_mode = MICRORF_TRANSCEIVER_MODE_RX;
}

void E100Device::stopRxStreamLocked()
{
    if (!rx_stream) {
        _rx_stream_active = false;
        return;
    }

    uint64_t time_stampe = 0;
    rx_stream->set_recv_param(STREAM_MODE, 8192, time_stampe, 0, 1);
    rx_stream->set_rx_mode_exit();
    _rx_stream_active = false;
    if (!_tx_stream_active) {
        _current_mode = MICRORF_TRANSCEIVER_MODE_OFF;
    }
}

void E100Device::startTxStreamLocked()
{
    if (!tx_stream) {
        return;
    }

    device->set_channel_enable(1);
    tx_stream->set_tx_source(0);
    _tx_stream_active = true;
    _current_mode = MICRORF_TRANSCEIVER_MODE_TX;
}

void E100Device::stopTxStreamLocked()
{
    if (!tx_stream) {
        _tx_stream_active = false;
        return;
    }

    tx_stream->set_stream_tx_stop();
    _tx_stream_active = false;
    if (!_rx_stream_active) {
        _current_mode = MICRORF_TRANSCEIVER_MODE_OFF;
    }
}

SoapySDR::Stream* E100Device::setupStream(const int direction,const std::string &format,const std::vector<size_t> &channels,const SoapySDR::Kwargs &args)
{
    if ( channels.size() > 1 ||( channels.size() > 0 && channels.at( 0 ) != 0 ) )
	{
		throw std::runtime_error( "setupStream invalid channel selection" );
	}

    if ( format == SOAPY_SDR_CS8 )
    {
        SoapySDR_log( SOAPY_SDR_DEBUG, "Using format CS8." );
        sample_format = MICRORF_FORMAT_INT8;
    }else if ( format == SOAPY_SDR_CS16 )
    {
        std::cout << "Using format CS16." <<std::endl;
        SoapySDR_log( SOAPY_SDR_DEBUG, "Using format CS16." );
        sample_format = MICRORF_FORMAT_INT16;
    }else if ( format == SOAPY_SDR_CF32 )
    {
        std::cout << "Using format CF32." <<std::endl;
        SoapySDR_log( SOAPY_SDR_DEBUG, "Using format CF32." );
        sample_format= MICRORF_FORMAT_FLOAT32;
    }else if(format==SOAPY_SDR_CF64){
        SoapySDR_log( SOAPY_SDR_DEBUG, "Using format CF64." );
        sample_format= MICRORF_FORMAT_FLOAT64;
    }else 
        throw std::runtime_error( "setupStream invalid format " + format );

    uint64_t time_stampe = 0;
    if(direction == SOAPY_SDR_RX){
        std::lock_guard<std::mutex> lock(_stream_rx_mutex);
        rx_stream = device->get_rx_stream();
        device->set_channel_enable(1);
        // rx_stream->set_stream_rx_stop();
        // rx_stream->set_rx_mode_exit();
        rx_stream->set_sample_format(sample_format);
        return reinterpret_cast<SoapySDR::Stream*>(this->rx_stream.get());
    }else{
        std::lock_guard<std::mutex> lock(_stream_tx_mutex);
        tx_stream = device->get_tx_stream();
        return reinterpret_cast<SoapySDR::Stream*>(this->tx_stream.get());
    }
    _current_mode = MICRORF_TRANSCEIVER_MODE_OFF;

    return nullptr;
}

void E100Device::closeStream( SoapySDR::Stream *stream)
{
    if(IsValidRxStreamHandle(stream)){
        std::lock_guard<std::mutex> lock(_stream_rx_mutex);
        SoapySDR_logf(SOAPY_SDR_DEBUG, "Close Rx Stream");
        stopRxStreamLocked();
    }

    if(IsValidTxStreamHandle(stream)){
        std::lock_guard<std::mutex> lock(_stream_tx_mutex);
        stopTxStreamLocked();
        SoapySDR_logf(SOAPY_SDR_DEBUG, "Close Tx Stream");
    }
    std::cout << "Close Stream" << std::endl;
}

size_t E100Device::getStreamMTU( SoapySDR::Stream *stream) const
{
    if(IsValidRxStreamHandle(stream)){
        SoapySDR_log(SOAPY_SDR_INFO, "getRXstreamMTU");
        return 8192;
    }
    
    if(IsValidTxStreamHandle(stream)){
        SoapySDR_log(SOAPY_SDR_INFO, "getTXstreamMTU");
        return 1024*1024;
    }
}

int E100Device::activateStream(SoapySDR::Stream *stream,
                               const int flags,
                               const long long timeNs,
                               const size_t numElems){
    SoapySDR_logf(SOAPY_SDR_WARNING,"activateStream") ;
    if(IsValidRxStreamHandle(stream)){
        // if(_current_mode == MICRORF_TRANSCEIVER_MODE_RX)
        //     return 0;
        std::lock_guard<std::mutex> lock(_stream_rx_mutex);
        SoapySDR_logf(SOAPY_SDR_INFO, "Start RX");
        startRxStreamLocked();
        // rx_stream->_start();
        SoapySDR_logf(SOAPY_SDR_WARNING,"_start") ;
    }
    
    if(IsValidTxStreamHandle(stream)){
        // if(_current_mode == MICRORF_TRANSCEIVER_MODE_TX)
        //     return 0;
        std::lock_guard<std::mutex> lock(_stream_tx_mutex);
        startTxStreamLocked();
        // timestamp = device->getTimeTicks();
        
        std::cout << "Start TX" << std::endl;
    }
    return 0;
}

int E100Device::deactivateStream(SoapySDR::Stream *handle,
                                const int flags,
                                const long long timeNs){
    {
        if(IsValidRxStreamHandle(handle)){
            std::lock_guard<std::mutex> lock(_stream_rx_mutex);
            stopRxStreamLocked();
            std::cout << "deactivateStream Rx Stream" << std::endl;
        }
    
        if(IsValidTxStreamHandle(handle)){
            std::lock_guard<std::mutex> lock(_stream_tx_mutex);
            stopTxStreamLocked();
            std::cout << "deactivateStream TX Stream" << std::endl;
        }
    }
    return 0;
}

int E100Device::readStream(SoapySDR::Stream* stream,void* const *buffs,size_t numElems,
                int &flags,long long &timeNs,long timeoutUs) {
    if(!IsValidRxStreamHandle(stream)){
        return SOAPY_SDR_NOT_SUPPORTED;
    }
    // printf("start read\n");
    // auto recv_once_t1 = std::chrono::high_resolution_clock::now(); 

    std::lock_guard<std::mutex> lock(_stream_rx_mutex);
    uint64_t timestampe = 0;
    size_t received = rx_stream->recv(ref_vector<void*>(buffs,1),numElems,timestampe,sample_format); 
    // std::cout << received << " " << numElems << std::endl;
    // size_t received = rx_stream->recv_from_fifo(buffs,numElems,flags,timeNs,timeoutUs);  
    // float *dst =(float* )buffs[0];
    // std::cout << *dst << std::endl;

    // auto recv_once_t2 = std::chrono::high_resolution_clock::now(); 
    // SoapySDR_logf(SOAPY_SDR_WARNING, "Receive one frame,use time %d,received:%zu",std::chrono::duration_cast<std::chrono::microseconds>(recv_once_t2-recv_once_t1).count(),received);
    // printf("end read\n");
    return (received>0)? received:SOAPY_SDR_TIMEOUT;
}

int E100Device::writeStream(SoapySDR::Stream* stream,const void * const* buffs,size_t numElems,
    int &flags,long long timeNs,long timeoutUs) {
    if(!IsValidTxStreamHandle(stream)){
        return SOAPY_SDR_NOT_SUPPORTED;
    }
    // std::cout << "writeStream:" << timestamp << std::endl;
    // float *src = (float*)buffs[0];
    // std::cout << "first value " << src[0] << " "<< src[1] << " "<< src[2] << " "<< src[3] << " "<< src[4] << " "<< src[5] << " "<< src[6] << std::endl;
    std::lock_guard<std::mutex> lock(_stream_tx_mutex);
    uint32_t sent = tx_stream->send(ref_vector<const void*>(static_cast<const void* const*>(buffs),1),numElems,timestamp,sample_format);
    // std::cout << "over" << std::endl;
    return (sent>0)? sent:SOAPY_SDR_TIMEOUT;
}

bool E100Device::IsValidRxStreamHandle(SoapySDR::Stream* handle) const
{
    if (handle == nullptr) {
        return false;
    }
    std::lock_guard<std::mutex> lock(_stream_rx_mutex);
    //handle is an opaque pointer hiding either rx_stream || tx_streamer:
    //check that the handle matches one of them, consistently with direction:
    if (rx_stream) {
        //test if these handles really belong to us:
        if (reinterpret_cast<rx_streamer*>(handle) == rx_stream.get()) {
            return true;
        }
    }

    return false;
}

bool E100Device::IsValidTxStreamHandle(SoapySDR::Stream* handle) const
{
    if (handle == nullptr) {
        return false;
    }

    std::lock_guard<std::mutex> lock(_stream_tx_mutex);
    //handle is an opaque pointer hiding either rx_stream || tx_streamer:
    //check that the handle matches one of them, consistently with direction:
    if (tx_stream) {
        //test if these handles really belong to us:
        if (reinterpret_cast<tx_streamer*>(handle) == tx_stream.get()) {
            return true;
        }
    }

    return false;
}
