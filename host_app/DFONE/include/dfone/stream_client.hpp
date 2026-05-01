#pragma once

#include "dfone/protocol.hpp"

namespace dfone {

class StreamClient {
public:
    explicit StreamClient(DeviceEndpoint endpoint);

    bool open();
    void close();

    bool is_open() const;
    bool capture_once(const CaptureRequest &request);

private:
    DeviceEndpoint endpoint_;
    bool open_ = false;
};

}  // namespace dfone
