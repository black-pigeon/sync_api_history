#ifndef SOAPY_XDMA_ZERO_COPY_HPP
#define SOAPY_XDMA_ZERO_COPY_HPP

#include <cstddef>
#include <memory>
#include <string>
#include "zero_copy.hpp"

namespace sdr { namespace core {

        struct xdma_zero_copy_params
        {
            std::string device;
            std::string recv_device;
            std::string send_device;
            size_t packet_bytes = 0;
            size_t packet_stride = 0;
            bool compact_strided_packets = false;
            bool eop_flush = false;
        };

        class API_EXPORT xdma_zero_copy : public zero_copy_if {
        public:
            typedef std::shared_ptr<xdma_zero_copy> sptr;

            static sptr make(const std::string& device,
                    const zero_copy_xport_params& default_buff_args);

            static sptr make(const xdma_zero_copy_params& xdma_params,
                    const zero_copy_xport_params& default_buff_args);

            virtual std::string get_device(void) const = 0;
            virtual size_t get_packet_bytes(void) const = 0;
            virtual size_t get_packet_stride(void) const = 0;
        };

}} // namespace sdr::core

#endif // SOAPY_XDMA_ZERO_COPY_HPP
