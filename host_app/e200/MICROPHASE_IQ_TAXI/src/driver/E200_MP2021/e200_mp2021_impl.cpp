#include "./e200_mp2021_impl.hpp"

E200Mp2021Impl::E200Mp2021Impl(const std::string port)
    : E100Impl(port, sdr::api::e200_mp2021_udp_profile())
{
}
