#include "e100Device.hpp"

#include <exception>
#include <mutex>

std::vector<double> E100Device::listSampleRates( const int direction, const size_t channel ) const
{
    SoapySDR_logf(SOAPY_SDR_DEBUG, "listSampleRates");
	std::vector<double> options;

    options.push_back(122.88e6);
    options.push_back(61.44e6);
    options.push_back(30.72e6);
    options.push_back(15.36e6);
    options.push_back(7.68e6);
    options.push_back(3.84e6);
    options.push_back(1.92e6);
    options.push_back(46.08e6);
    options.push_back(23.04e6);
    options.push_back(11.52e6);
    options.push_back(5.76e6);
    options.push_back(80.00e6);
    options.push_back(40.00e6);
    options.push_back(20.00e6);
    options.push_back(10.00e6);
    options.push_back(5.00e6);
    options.push_back(64.00e6);
    options.push_back(32.00e6);
    options.push_back(16.00e6);
    options.push_back(8.00e6);
    options.push_back(4.00e6);
    options.push_back(2.00e6);

	return(options);
}

void E100Device::setSampleRate(int direction, size_t channel, const double rate ){
    SoapySDR_logf(SOAPY_SDR_DEBUG, "setSampleRate");
    std::cout << "setSampleRate" << std::endl;
    long long samplerate =(long long) rate;
    std::lock_guard<std::mutex> ctrl_lock(_ctrl_mutex);
    std::unique_lock<std::mutex> rx_lock(_stream_rx_mutex, std::defer_lock);
    std::unique_lock<std::mutex> tx_lock(_stream_tx_mutex, std::defer_lock);
    std::lock(rx_lock, tx_lock);

    const bool restart_rx = _rx_stream_active;
    const bool restart_tx = _tx_stream_active;

    if (restart_tx) {
        stopTxStreamLocked();
    }
    if (restart_rx) {
        stopRxStreamLocked();
    }

    auto restart_active_streams = [&]() {
        if (restart_rx) {
            startRxStreamLocked();
        }
        if (restart_tx) {
            startTxStreamLocked();
        }
    };

    try {
        device->setSampleRate(samplerate);
    } catch (...) {
        const std::exception_ptr sample_rate_error = std::current_exception();
        try {
            restart_active_streams();
        } catch (const std::exception& ex) {
            SoapySDR_logf(SOAPY_SDR_ERROR,
                          "failed to restart streams after sample-rate error: %s",
                          ex.what());
        } catch (...) {
            SoapySDR_logf(SOAPY_SDR_ERROR,
                          "failed to restart streams after sample-rate error");
        }
        std::rethrow_exception(sample_rate_error);
    }

    restart_active_streams();
    std::cout << samplerate << std::endl;
}


double E100Device::getSampleRate(int direction, size_t channel){
    std::lock_guard<std::mutex> lock(_ctrl_mutex);
    uint32_t sampleRate = device->getSampleRate();
    SoapySDR_logf(SOAPY_SDR_WARNING, "getSampleRate:%d",sampleRate);
    std::cout << "getSampleRate:" << sampleRate << std::endl;
    return sampleRate;
}

std::vector<std::string> E100Device::listAntennas( const int direction, const size_t channel ) const
{
	std::vector<std::string> options;
	if(direction == SOAPY_SDR_RX) options.push_back( "RX1" );
	if(direction == SOAPY_SDR_TX) options.push_back( "TX1" );
	return(options);
}

void E100Device::setAntenna( const int direction, const size_t channel, const std::string &name )
{
    std::cout << "setAntenna" <<std::endl;
    if (direction == SOAPY_SDR_RX) {
       
	}

	else if (direction == SOAPY_SDR_TX) {
        

	}
}

std::string E100Device::getAntenna( const int direction, const size_t channel ) const
{
	std::string options;

	if (direction == SOAPY_SDR_RX) {
		options = "RX1";
	}
	else if (direction == SOAPY_SDR_TX) {

		options = "TX1";
	}
	return options;
}

std::vector<std::string> E100Device::listFrequencies( const int direction, const size_t channel ) const
{
	std::vector<std::string> names;
	names.push_back( "RF" );
	return(names);
}

SoapySDR::RangeList E100Device::getFrequencyRange( const int direction, const size_t channel, const std::string &name ) const
{
	return(SoapySDR::RangeList( 1, SoapySDR::Range( 70000000, 6000000000ull ) ) );

}

void E100Device::setFrequency(int direction, size_t channel, const std::string &name, double frequency, const SoapySDR::Kwargs &args)
{
    std::lock_guard<std::mutex> lock(_ctrl_mutex);
    uint64_t freq;
    freq = (uint64_t)frequency; 
    if (name == "RF"){
        std::cout << "setFrequency" << frequency << std::endl;
        if (direction == SOAPY_SDR_RX) {
            device->set_rx_freq(freq,channel+1);
        } else {
            device->set_tx_freq(freq,channel+1);
        }
    }
    
}

double E100Device::getFrequency(int direction, size_t channel, const std::string &name) const
{
    std::lock_guard<std::mutex> lock(_ctrl_mutex);
    double lo_freq = 0.0;
    if (name == "RF"){
        if (direction == SOAPY_SDR_RX) {
            lo_freq = device->get_rx_freq(channel+1);
        } else {
            lo_freq = device->get_tx_freq(channel+1);
        }
        std::cout << "getFrequency:" << lo_freq <<std::endl;
        return lo_freq;
    } else {
        return 0.0;
    }
}

std::vector<std::string> E100Device::listGains( const int direction, const size_t channel ) const
{
	std::vector<std::string> options;
	options.push_back("PGA");
	return(options);
}

void E100Device::setGain(int direction, size_t channel, const std::string &name, double value) {
    std::cout << "setGain" << value << std::endl;
    std::lock_guard<std::mutex> lock(_ctrl_mutex);
    uint32_t gain_value = (uint32_t)value;
    if (direction== SOAPY_SDR_TX){
		device->set_tx_gain(gain_value,channel);
	} else
	{
		device->set_rx_gain(gain_value,channel);
	}
}

double E100Device::getGain(int direction, size_t channel, const std::string &name) const{
    std::lock_guard<std::mutex> lock(_ctrl_mutex);
    uint32_t gain_value = 0;
    if (direction== SOAPY_SDR_TX){
		gain_value = device->get_tx_gain(channel+1);
	} else
	{
		gain_value = device->get_rx_gain(channel+1);
	}
    std::cout << "getGain" << gain_value <<std::endl;
    return (double) gain_value;
}

SoapySDR::Range E100Device::getGainRange(int direction, size_t channel, const std::string &name) const{
    std::lock_guard<std::mutex> lock(_ctrl_mutex);
    if (direction == SOAPY_SDR_RX) {
        return SoapySDR::Range(0.0, 41, 1.0);
    } else {
        return SoapySDR::Range(0.0, 50, 1.0);
    }
}
