#ifndef INCLUDE_IQTAXI_TX_STREAMER_HPP
#define INCLUDE_IQTAXI_TX_STREAMER_HPP

#include "iqtaxi_impl.hpp"

using namespace uhd;
using namespace uhd::transport;


class iqtaxi_tx_streamer : public uhd::tx_streamer {
public:
    iqtaxi_tx_streamer(sdr::api::tx_streamer::sptr tx_stream,
        local_ctrl::sptr local_bus,
        const size_t max_num_samps,
        bool big_endian,
        sdr::api::Device::sptr device = sdr::api::Device::sptr(),
        bool manage_stream = false):
    _tx_stream(tx_stream),
    _local_bus(local_bus),
    _device(device),
    _manage_stream(manage_stream),
    _max_num_samps(max_num_samps),
    _bige(big_endian)
    {
        _max_num_samps = max_num_samps;
        _header_offset_words32 = 0;
        _queue_error_for_next_call = false;
        this->resize(1);
        if (_manage_stream) {
            _tx_stream->set_tx_source(1u);
            _tx_stream->set_stream_tx_start();
        }
    }

    ~iqtaxi_tx_streamer(){
        if (_manage_stream && _tx_stream) {
            try {
                _tx_stream->set_stream_tx_stop();
            } catch (...) {
            }
        }
    }

    size_t get_num_channels(void) const override
    {
        return _channel;
    }

    size_t get_max_num_samps(void) const override
    {
        return _max_num_samps;
    }

    //! Resize the number of transport channels
    void resize(const size_t size)
    {
        if (this->size() == size)
            return;
        _props.resize(size);
        static const uint64_t zero = 0;
        _zero_buffs.resize(size, &zero);
        _channel = size;
    }

    //! Get the channel width of this handler
    size_t size(void) const
    {
        return _props.size();
    }

    //! Set the rate of ticks per second
    void set_tick_rate(const double rate)
    {
        _tick_rate = rate;
        _samp_rate = rate;
    }

    //! Set the rate of samples per second
    void set_samp_rate(const double rate)
    {
        _samp_rate = rate;
    }

    void get_output_format(std::string id_output_format){
        output_format = id_output_format;
    }

    void get_input_format(std::string id_input_format){
        input_format = id_input_format;
    }

    void set_converter(const uhd::convert::id_type& id)
    {
        _num_outputs = id.num_outputs;
        _converter   = uhd::convert::get_converter(id)();
        this->set_scale_factor(1 / 32767.); // update after setting converter
        _bytes_per_otw_item = uhd::convert::get_bytes_per_item(id.input_format);
        _bytes_per_cpu_item = uhd::convert::get_bytes_per_item(id.output_format);
    }

    //! Set the scale factor used in float conversion
    void set_scale_factor(const double scale_factor)
    {
        _converter->set_scalar(scale_factor);
    }

    UHD_INLINE size_t send(const uhd::tx_streamer::buffs_type& buffs,
        const size_t nsamps_per_buff,
        const uhd::tx_metadata_t& metadata,
        const double timeout) override
    {
        (void)timeout;
        uint32_t sent = 0;
        uint64_t send_timestamp = timestamp;

        if (metadata.has_time_spec) {
            send_timestamp = metadata.time_spec.to_ticks(_tick_rate);
            has_time = true;
        } else if (!has_time && _local_bus) {
            has_time = true;
            send_timestamp = _local_bus->peek64(CUSTOM_RB_GET_VITA_TIME_ADDR);
        } else if (!has_time && _device) {
            has_time = true;
            send_timestamp = _device->getTimeTicks();
        }

        if (input_format == "sc16" || input_format == "cs16") {
            sent = _tx_stream->send(
                sdr::api::ref_vector<const void*>(&buffs[0], buffs.size()),
                nsamps_per_buff,
                send_timestamp,
                MICRORF_FORMAT_INT16);
        } else if (input_format == "fc32" || input_format == "cf32") {
            sent = _tx_stream->send(
                sdr::api::ref_vector<const void*>(&buffs[0], buffs.size()),
                nsamps_per_buff,
                send_timestamp,
                MICRORF_FORMAT_FLOAT32);
        } else {
            std::cout << "template cannot support this format" << std::endl;
            return 0;
        }

        timestamp = send_timestamp + sent;
        return sent;
    }

    bool recv_async_msg(uhd::async_metadata_t&, double){
        return false;
    }

    void post_output_action(const std::shared_ptr<uhd::rfnoc::action_info>& action, const size_t port){

    }


private:
size_t _header_offset_words32;
    double _tick_rate, _samp_rate;
    bool _queue_error_for_next_call;
    size_t _alignment_failure_threshold;
    rx_metadata_t _queue_metadata;
    struct xport_chan_props_type
    {
        xport_chan_props_type(void)
            : packet_count(0)
        {
        }
        size_t packet_count;
    };
    std::vector<xport_chan_props_type> _props;
    size_t _num_outputs;
    size_t _bytes_per_otw_item; // used in conversion
    size_t _bytes_per_cpu_item; // used in conversion
    uhd::convert::converter::sptr _converter; // used in conversion
    std::string input_format,output_format;

    //! Shared variables for the worker threads
    size_t _convert_nsamps;
    const uhd::tx_streamer::buffs_type* _convert_buffs;
    size_t _convert_buffer_offset_bytes;
    size_t _convert_bytes_to_copy;

    std::atomic<bool> _rx_stopped{true};

    size_t _max_num_samps;

    const void * _copy_buff;
    uint32_t _max_sample_per_packet;
    size_t _request_num_samples;
    size_t _channel;
    sdr::api::tx_streamer::sptr _tx_stream;
    // double _tick_rate;
    const bool _bige;
    sdr_header_t _hdr;
    std::vector<const void*> _zero_buffs;
    uint64_t timestamp = 0; 
    local_ctrl::sptr _local_bus;
    sdr::api::Device::sptr _device;
    bool _manage_stream = false;
    bool has_time = false;
};

#endif
