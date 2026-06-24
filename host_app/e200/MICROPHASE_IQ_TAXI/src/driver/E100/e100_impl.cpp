#include "./e100_impl.hpp"

E100Impl::E100Impl(const std::string port)
    : IqtaxiUdpImpl(port, e100_udp_profile())
{
}

std::shared_ptr<local_ctrl> E100Impl::get_local_bus()
{
    return IqtaxiUdpImpl::get_local_bus();
}

std::shared_ptr<local_ctrl> E100Impl::get_rx_stream_bus()
{
    return IqtaxiUdpImpl::get_rx_stream_bus();
}

std::shared_ptr<local_ctrl> E100Impl::get_tx_stream_bus()
{
    return IqtaxiUdpImpl::get_tx_stream_bus();
}
