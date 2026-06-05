#ifndef SOAPY_FNIC_XDMA_CTRL_HPP
#define SOAPY_FNIC_XDMA_CTRL_HPP

#include <cstdint>
#include <memory>
#include "fnic_xdma_protocol.hpp"
#include "include/sdr/core/xdma_zero_copy.hpp"

namespace sdr { namespace driver {

struct fnic_ctrl_response
{
    fnic_resp_packet pkt;
};

class fnic_xdma_ctrl
{
public:
    using sptr = std::shared_ptr<fnic_xdma_ctrl>;

    fnic_xdma_ctrl(const sdr::core::xdma_zero_copy::sptr& ctrl_xport,
                   const sdr::core::xdma_zero_copy::sptr& resp_xport);

    fnic_ctrl_response send_command(uint16_t cmd_id,
                                    uint8_t flags,
                                    uint8_t target,
                                    uint32_t arg0,
                                    uint32_t arg1,
                                    uint32_t arg2,
                                    uint64_t timestamp,
                                    uint8_t sid,
                                    double timeout_sec);

private:
    fnic_ctrl_response wait_for_response(uint16_t expected_seq,
                                         uint8_t expected_sid,
                                         double timeout_sec);

    sdr::core::xdma_zero_copy::sptr ctrl_xport_;
    sdr::core::xdma_zero_copy::sptr resp_xport_;
    uint16_t seq_ = 0;
};

}} // namespace sdr::driver

#endif // SOAPY_FNIC_XDMA_CTRL_HPP
