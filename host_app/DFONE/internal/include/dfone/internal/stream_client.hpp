#pragma once

#include "dfone/internal/protocol.hpp"

namespace dfone {

class StreamClient {
public:
    explicit StreamClient(DeviceEndpoint endpoint);

    bool open();
    void close();

    bool is_open() const;
    bool capture_once(const CaptureRequest &request);
    bool read_capture_packet(IqCapture &capture);

private:
    bool read_packet(PacketHeader &header, std::vector<std::uint8_t> &payload);

    DeviceEndpoint endpoint_;
    int socket_fd_ = -1;
    bool open_ = false;
};

}  // namespace dfone
