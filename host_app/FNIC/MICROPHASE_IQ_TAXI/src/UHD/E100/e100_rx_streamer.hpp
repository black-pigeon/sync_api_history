#ifndef INCLUDE_E100_RX_STREAMER_HPP
#define INCLUDE_E100_RX_STREAMER_HPP

using namespace uhd;

class e100_rx_streamer : public uhd::rx_streamer {
    public:
    e100_rx_streamer(sdr::api::rx_streamer::sptr rx_stream, const size_t max_num_samps, bool big_endian):
    _rx_stream(rx_stream),
    _max_num_samps(max_num_samps),
    _bige(big_endian)
    {
        _max_num_samps = max_num_samps;
        _header_offset_words32 = 0;
        _queue_error_for_next_call=false;
        this->resize(1);
    }

    size_t get_num_channels(void) const override
    {
        return _channel;
    }

    size_t get_max_num_samps(void) const override
    {
        return _max_num_samps;
    }

    void issue_stream_cmd(const stream_cmd_t& stream_cmd) override
    {
        std::cout << "------------------------------------ISSUE STREAM CMD: mode=" << stream_cmd.stream_mode
              << " now=" << stream_cmd.stream_now
              << " num_samps=" << stream_cmd.num_samps << std::endl;

        uint32_t rx_mode = 0;
        // _request_num_samples = stream_cmd.num_samps + (8 - stream_cmd.num_samps % 8) % 8;
        if (stream_cmd.stream_mode == stream_cmd_t::STREAM_MODE_NUM_SAMPS_AND_DONE
                || stream_cmd.stream_mode == stream_cmd_t::STREAM_MODE_NUM_SAMPS_AND_MORE)
        {
            if (stream_cmd.stream_now)
            {
                rx_mode = PACKET_MODE;
                std::cout << "=============" << "packet mode start" << std::endl;
                _rx_stream->set_rx_mode(rx_mode);
                _rx_stream->set_rx_sample_nums_per_packet(stream_cmd.num_samps);
                _rx_stream->set_stream_rx_start();
            } else {
                rx_mode = SYNC_MODE;
                std::cout << "=============" << "SYNC mode start" << std::endl;
                _rx_stream->set_rx_mode(rx_mode);
                uint64_t ticks =
                    (stream_cmd.stream_now) ? 0 : stream_cmd.time_spec.to_ticks(_tick_rate);
                _rx_stream->set_recv_param(rx_mode,stream_cmd.num_samps,ticks,1,0);
            }
        } else if (stream_cmd.stream_mode == stream_cmd_t::STREAM_MODE_START_CONTINUOUS) {
                rx_mode = STREAM_MODE;
                std::cout << "=============" << "stream mode start" << std::endl;
                _rx_stream->set_rx_mode(rx_mode);
                uint64_t timestampe = 0;
                _rx_stream->set_recv_param(STREAM_MODE, 4096,
                    timestampe, 1, 0);  
                _rx_stopped = false;
                _rx_stream->set_stream_rx_start();
        } else if (stream_cmd.stream_mode == stream_cmd_t::STREAM_MODE_STOP_CONTINUOUS) {
                _rx_stopped = true;
                _rx_stream->set_stream_rx_stop();
                _rx_stream->set_rx_mode_exit();
        }

        // const uint64_t ticks =
        //     (stream_cmd.stream_now) ? 0 : stream_cmd.time_spec.to_ticks(_tick_rate);
        // _local_xport->poke32(CUSTOM_SET_SYNC_RX_TIMESTAMPS_HI, uint32_t(ticks >> 32));
        // _local_xport->poke32(CUSTOM_SET_SYNC_RX_TIMESTAMPS_LO, uint32_t(ticks >> 0)); // latches the command

    }

    void get_output_format(std::string id_output_format){
        output_format = id_output_format;
    }


    UHD_INLINE size_t recv(const uhd::rx_streamer::buffs_type& buffs,
        const size_t nsamps_per_buff,
        uhd::rx_metadata_t& metadata,
        const double timeout,
        const bool one_packet)override
    {
        if(_rx_stopped.load()){
            double wait_time = (timeout > 0.1) ? 0.1 : timeout; 
            std::this_thread::sleep_for(std::chrono::duration<double>(wait_time));
            metadata.end_of_burst = true;
            metadata.error_code = rx_metadata_t::ERROR_CODE_TIMEOUT;
            return 0;
        }
        metadata.error_code = rx_metadata_t::ERROR_CODE_NONE;
        size_t total_recv_samples;
        uint64_t time_stamp = 0;
        if(output_format == "sc16" || output_format == "cs16")
            total_recv_samples = _rx_stream->recv(sdr::api::ref_vector<void*>(&buffs[0],buffs.size()),nsamps_per_buff,time_stamp,MICRORF_FORMAT_INT16);
        else if(output_format == "fc32" || output_format == "cf32"){
            total_recv_samples = _rx_stream->recv(sdr::api::ref_vector<void*>(&buffs[0],buffs.size()),nsamps_per_buff,time_stamp,MICRORF_FORMAT_FLOAT32);
        }else{
            std::cout << "template cannot support this format" << std::endl;
        }

        if(total_recv_samples == 0 && nsamps_per_buff > 0){
            metadata.error_code = rx_metadata_t::ERROR_CODE_TIMEOUT;
            metadata.end_of_burst = false;
            return 0;
        }
        // std::cout << metadata.time_spec.get_real_secs() << "   " << nsamps_per_buff << std::endl;
        metadata.time_spec = uhd::time_spec_t::from_ticks(time_stamp,_samp_rate);
        metadata.has_time_spec = true;
        return total_recv_samples;
    }

    void set_rx_enable_chan(uint8_t chans) const
    {
        _rx_stream->set_rx_enable_chan(chans);
    }

    void set_max_sample_per_packet(uint32_t max_sample_per_packet){
        _rx_stream->set_rx_sample_nums_per_packet(max_sample_per_packet); 
    }


    void resize(const size_t size)
    {
        _channel = size;
        _props.resize(size);
        // re-initialize all buffers infos by re-creating the vector
        // _buffers_infos = std::vector<buffers_info_type>(4, buffers_info_type(size));
    }
    
    void set_converter(const uhd::convert::id_type& id)
    {
        _num_outputs = id.num_outputs;
        _converter   = uhd::convert::get_converter(id)();
        this->set_scale_factor(1 / 32767.); // update after setting converter
        _bytes_per_otw_item = uhd::convert::get_bytes_per_item(id.input_format);
        _bytes_per_cpu_item = uhd::convert::get_bytes_per_item(id.output_format);
    }

    void set_nsamps_per_user_buffer(const size_t nsamps)
    {
        _rx_stream->set_max_sample_nums_per_packet(nsamps);
    }

    void set_nsamps_per_packet(const size_t nsamps)
    {
        _rx_stream->set_max_sample_nums_per_packet(nsamps);
    }

    //! Set the scale factor used in float conversion
    void set_scale_factor(const double scale_factor)
    {
        _converter->set_scalar(scale_factor);
    }

    //! Set the rate of ticks per second
    void set_tick_rate(const double rate)
    {
        _tick_rate = rate;
        _samp_rate = rate;
    }

    void post_input_action(const std::shared_ptr<uhd::rfnoc::action_info>& action, const size_t port){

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
    std::string output_format;

    //! Shared variables for the worker threads
    size_t _convert_nsamps;
    const rx_streamer::buffs_type* _convert_buffs;
    size_t _convert_buffer_offset_bytes;
    size_t _convert_bytes_to_copy;

    std::atomic<bool> _rx_stopped{true};

    size_t _max_num_samps;

    const void * _copy_buff;
    uint32_t _max_sample_per_packet;
    size_t _request_num_samples;
    size_t _channel;
    sdr::api::rx_streamer::sptr _rx_stream;
    // double _tick_rate;
    const bool _bige;
    sdr_header_t _hdr;
};

#endif