#include "dfone/stream_client.hpp"

#include <sstream>

#include "dfone/log.hpp"

namespace dfone {

StreamClient::StreamClient(DeviceEndpoint endpoint)
    : endpoint_(endpoint)
{
}

bool StreamClient::open()
{
    open_ = true;

    std::ostringstream oss;
    oss << "data channel uses the shared TCP stream; data_port=" << endpoint_.data_port
        << " is kept for protocol compatibility";
    log(LogLevel::Info, oss.str());
    return true;
}

void StreamClient::close()
{
    open_ = false;
}

bool StreamClient::is_open() const
{
    return open_;
}

bool StreamClient::capture_once(const CaptureRequest &request)
{
    if (!open_) {
        log(LogLevel::Error, "data channel is not open");
        return false;
    }

    std::ostringstream oss;
    oss << "TODO: capture " << request.sample_count << " samples to "
        << request.output_path;
    log(LogLevel::Info, oss.str());
    return true;
}

}  // namespace dfone
