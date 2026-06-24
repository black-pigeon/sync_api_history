#ifndef SOAPY_E100_IMPL_HPP
#define SOAPY_E100_IMPL_HPP

#include "../IQTAXI/iqtaxi_udp_impl.hpp"

class E100Impl : public IqtaxiUdpImpl {
public:
    explicit E100Impl(const std::string port);
    ~E100Impl() override = default;

    std::shared_ptr<local_ctrl> get_local_bus();
    std::shared_ptr<local_ctrl> get_rx_stream_bus();
    std::shared_ptr<local_ctrl> get_tx_stream_bus();
};

#endif
