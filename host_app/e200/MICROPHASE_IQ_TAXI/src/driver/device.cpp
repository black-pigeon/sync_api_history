#include "include/sdr/api/Device.hpp"
#include "./E100/e100_impl.hpp"
#include "./E200/e200_impl.hpp"
#include "./E200_MP2021/e200_mp2021_impl.hpp"
#ifndef _WIN32
#include "./M300/m300_xdma_impl.hpp"
#endif

using namespace sdr::api;
using namespace sdr::core;

namespace sdr::api {
    Device::sptr Device::makeDevice(const std::string device,const std::string addr) {
        if(device == "E100"){
            auto dev = std::make_shared<E100Impl>(addr);
            if(dev->isInitialSuccess())
                return dev;
        }
        else if(device == "E200_MP2021" || device == "e200_mp2021" ||
                device == "E200-MP2021" || device == "ANTSDR_E200_MP2021" ||
                device == "ANTSDR-E200-MP2021"){
            auto dev = std::make_shared<E200Mp2021Impl>(addr);
            if(dev->isInitialSuccess())
                return dev;
        }
        else if(device == "E200" || device == "ANTSDR_E200" || device == "ANTSDr_E200"){
            auto dev = std::make_shared<E200Impl>(addr);
            if(dev->isInitialSuccess())
                return dev;
        }
#ifndef _WIN32
        else if (device == "M300_XDMA" || device == "FNIC_XDMA") {
            auto dev = std::make_shared<M300XdmaImpl>(addr);
            if (dev->isInitialSuccess()) {
                return dev;
            }
        }
#endif
        return nullptr;
    }

}
