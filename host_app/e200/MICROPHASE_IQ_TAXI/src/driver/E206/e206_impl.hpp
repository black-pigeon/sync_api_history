#ifndef SOAPY_E206_IMPL_HPP
#define SOAPY_E206_IMPL_HPP

#include "../E100/e100_impl.hpp"

class E206Impl : public E100Impl {
public:
    explicit E206Impl(const std::string port);
    ~E206Impl() override = default;
};

#endif
