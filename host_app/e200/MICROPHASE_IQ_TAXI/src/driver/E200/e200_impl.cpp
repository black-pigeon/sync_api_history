#include "./e200_impl.hpp"

E200Impl::E200Impl(const std::string port)
    : E100Impl(port)
{
}

std::string E200Impl::get_device_name()
{
    return "E200";
}

const DeviceProfile& E200Impl::get_profile() const
{
    return e200_udp_profile();
}
