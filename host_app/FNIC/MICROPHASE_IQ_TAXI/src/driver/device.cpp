#include "include/sdr/api/Device.hpp"
#include "./E100/e100_impl.hpp"
#include "./M300/m300_xdma_impl.hpp"

using namespace sdr::api;
using namespace sdr::core;

namespace sdr::api {
    Device::sptr Device::makeDevice(const std::string device,const std::string addr) {
        if(device == "E100"){
            auto dev = std::make_shared<E100Impl>(addr);
            if(dev->isInitialSuccess())
                return dev;              
        } else if (device == "M300_XDMA" || device == "FNIC_XDMA") {
            auto dev = std::make_shared<M300XdmaImpl>(addr);
            if (dev->isInitialSuccess()) {
                return dev;
            }
        }
        return nullptr;    
    }

}
