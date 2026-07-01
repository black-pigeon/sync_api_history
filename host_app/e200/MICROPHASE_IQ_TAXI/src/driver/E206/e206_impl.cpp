#include "./e206_impl.hpp"

E206Impl::E206Impl(const std::string port)
    : E100Impl(port, sdr::api::e206_udp_profile())
{
}
