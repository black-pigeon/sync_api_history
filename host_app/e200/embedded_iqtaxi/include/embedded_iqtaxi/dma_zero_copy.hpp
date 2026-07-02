#pragma once

#include <cstddef>
#include <memory>
#include <string>

#include "embedded_iqtaxi/axi_dma_channel.hpp"
#include "include/sdr/core/zero_copy.hpp"

namespace embedded_iqtaxi {

struct DmaZeroCopyConfig {
    std::string device = kDefaultEmbeddedIqtaxiDmaNode;
    std::size_t block_bytes = kDefaultDmaBlockBytes;
};

class DmaZeroCopy : public sdr::core::zero_copy_if {
public:
    using sptr = std::shared_ptr<DmaZeroCopy>;

    static sptr make(DmaZeroCopyConfig config = {});

    virtual const std::string& device() const = 0;
    virtual std::size_t block_bytes() const = 0;
};

} // namespace embedded_iqtaxi
