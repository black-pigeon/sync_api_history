#pragma once

#include <cstdint>
#include <string>

namespace embedded_iqtaxi {

constexpr const char* kDefaultControlHost = "127.0.0.1";
constexpr std::uint16_t kDefaultControlPort = 49208;

class ControlClient {
public:
    ControlClient(std::string host = kDefaultControlHost,
                  std::uint16_t port = kDefaultControlPort,
                  double timeout_sec = 1.0);
    ~ControlClient();

    ControlClient(const ControlClient&) = delete;
    ControlClient& operator=(const ControlClient&) = delete;

    ControlClient(ControlClient&& other) noexcept;
    ControlClient& operator=(ControlClient&& other) noexcept;

    void open();
    void close() noexcept;

    void poke32(std::uint32_t addr, std::uint32_t data);
    void poke64(std::uint32_t addr, std::uint64_t data);
    std::uint32_t peek32(std::uint32_t addr);
    std::uint64_t peek64(std::uint32_t addr);

    void set_timeout(double timeout_sec);

private:
    std::uint64_t command(std::uint32_t addr, std::uint64_t data, bool read_back);
    std::uint64_t wait_response(std::uint16_t expected_seq, bool read_back);

    std::string host_;
    std::uint16_t port_;
    double timeout_sec_;
    int fd_ = -1;
    std::uint16_t seq_ = 0;
};

} // namespace embedded_iqtaxi
