#ifndef SOAPY_E200_MP2021_IMPL_HPP
#define SOAPY_E200_MP2021_IMPL_HPP

#include "../E100/e100_impl.hpp"

class E200Mp2021Impl : public E100Impl {
public:
    explicit E200Mp2021Impl(const std::string port);
    ~E200Mp2021Impl() override = default;
};

#endif
