#include "e100sdr_impl.hpp"
#include "e100_rx_streamer.hpp"
#include "e100_tx_streamer.hpp"

using namespace uhd;
using namespace uhd::usrp;


/***********************************************************************
 * Receive streamer
 **********************************************************************/
uhd::rx_streamer::sptr e100_impl::get_rx_stream(const uhd::stream_args_t& args_)
{
    std::lock_guard<std::mutex> lock(_transport_setup_mutex);

    UHD_LOGGER_INFO("E100 RX streamer") << (boost::format("get rx streamer."));
    stream_args_t args = args_;

    // setup defaults for unspecified values
    if (args.otw_format.empty())
        args.otw_format = "sc16";
    args.channels = args.channels.empty() ? std::vector<size_t>(1, 0) : args.channels;

    std::shared_ptr<e100_rx_streamer> my_streamer;
    const size_t radio_index =
        _tree->access<std::vector<size_t>>("/mboards/0/rx_chan_dsp_mapping")
            .get()
            .at(args.channels[0]);
    const uint32_t sid =  e100_RX_DATA0_SID;

    radio_perifs_t& perif = _radio_perifs[0];
    // calculate packet size
    static const size_t hdr_size = 16;
    const size_t bpp = _rx_stream_bus->get_xport()->get_recv_frame_size() - hdr_size;
    const size_t bpi = convert::get_bytes_per_item(args.otw_format);
    size_t spp       = unsigned(args.args.cast<double>("spp", bpp / bpi));
    spp = std::min<size_t>(4092, spp); // FPGA FIFO maximum for framing at full rate
    std::cout << "spp:" << spp << std::endl;

    // make the new streamer given the samples per packet
    if (not my_streamer)
        my_streamer = std::make_shared<e100_rx_streamer>(e100_device->get_rx_stream(), spp, false);
    my_streamer->resize(args.channels.size());

    UHD_LOGGER_INFO("E100 RX streamer") << (boost::format("get rx streamer."));

    // set the converter
    uhd::convert::id_type id;
    id.input_format  = args.otw_format + "_item32_le";
    id.num_inputs    = 1;
    id.output_format = args.cpu_format;
    id.num_outputs   = 1;
    my_streamer->set_converter(id);
    my_streamer->get_output_format(id.output_format);

    my_streamer->set_nsamps_per_packet(spp);
    my_streamer->set_rx_enable_chan(args.channels.size());
    my_streamer->set_tick_rate(_tick_rate);
    
    
    // _radio_perifs[0].rx_streamer = my_streamer; // store weak pointer
    perif.rx_streamer = my_streamer; // store weak pointer
    _rx_streamer = my_streamer;

    // sets all tick and samp rates on this streamer
    this->update_tick_rate(this->get_tick_rate());
    _tree
        ->access<double>(
            str(boost::format("/mboards/0/rx_dsps/%u/rate/value") % radio_index))
        .update();

    return my_streamer;
}

uhd::tx_streamer::sptr e100_impl::get_tx_stream(const uhd::stream_args_t& args_){
    std::lock_guard<std::mutex> lock(_transport_setup_mutex);

    stream_args_t args = args_;

    // setup defaults for unspecified values
    if (args.otw_format.empty())
        args.otw_format = "sc16";
    args.channels = args.channels.empty() ? std::vector<size_t>(1, 0) : args.channels;

    UHD_LOGGER_INFO("E100 TX streamer") << (boost::format("get tx streamer."));

    std::shared_ptr<e100_tx_streamer> my_streamer;
    const size_t chan = args.channels[0];

    const size_t radio_index =
        _tree->access<std::vector<size_t>>("/mboards/0/tx_chan_dsp_mapping")
            .get()
            .at(args.channels[0]);
    radio_perifs_t& perif = _radio_perifs[radio_index];
     // calculate packet size
    static const size_t hdr_size = 16;
    static size_t bpp = _rx_stream_bus->get_xport()->get_send_frame_size() - hdr_size;
    const size_t spp        = bpp / convert::get_bytes_per_item(args.otw_format);


    // make the new streamer given the samples per packet
    if (not my_streamer)
        my_streamer = std::make_shared<e100_tx_streamer>(e100_device->get_tx_stream(), _local_bus, spp, false);
    my_streamer->resize(args.channels.size());

    UHD_LOGGER_INFO("E100 TX streamer") << (boost::format("get tx streamer."));

    // set the converter
    uhd::convert::id_type id;
    id.input_format  = args.cpu_format;
    id.num_inputs    = 1;
    id.output_format = args.otw_format + "_item32_le";
    id.num_outputs   = 1;
    my_streamer->set_converter(id);
    my_streamer->get_input_format(id.input_format);
    
    perif.tx_streamer = my_streamer; // store weak pointer
 
    this->update_tick_rate(this->get_tick_rate());
    _tree->access<double>(
                    str(boost::format("/mboards/0/tx_dsps/%u/rate/value") % radio_index))
            .update();

    return my_streamer;
}   

bool e100_impl::recv_async_msg(uhd::async_metadata_t&, double){

}

