#ifndef SOAPY_E200_IMPL_HPP
#define SOAPY_E200_IMPL_HPP

#include "../E100/e100_impl.hpp"

class E200Impl : public E100Impl {
public:
    explicit E200Impl(const std::string port);
    ~E200Impl() override = default;

    std::string get_device_name() override;
    const DeviceProfile& get_profile() const override;
};

#endif
