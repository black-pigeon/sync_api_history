#ifndef SOAPY_E200_IMPL_HPP
#define SOAPY_E200_IMPL_HPP

#include "../IQTAXI/iqtaxi_udp_impl.hpp"
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#define MICROPHASE_E200_UDP_RECORD_PORT 49209

class E200Impl : public IqtaxiUdpImpl {
public:
    static constexpr uint32_t RECORD_STATUS_DONE = 0x1u;
    static constexpr uint32_t RECORD_STATUS_ACTIVE = 0x2u;
    static constexpr uint32_t RECORD_STATUS_ERROR = 0x4u;

    explicit E200Impl(const std::string port);
    ~E200Impl() override = default;

    void configure_iq_record(uint32_t length_bytes, uint32_t dma_block_size);
    void start_iq_record(uint32_t length_bytes = 0);
    uint32_t get_iq_record_status();
    bool is_iq_record_done();
    uint32_t get_iq_record_transfered_len();
    uint32_t get_iq_record_dma_offset();
    uint32_t get_iq_record_last_chunk_bytes();
    size_t read_iq_record_chunk(void* dst, size_t max_bytes, double timeout_sec = 1.0);
    std::vector<uint8_t> read_iq_record_all(double timeout_sec = 1.0);

private:
    zero_copy_if::sptr _record_udp;
    std::shared_ptr<local_ctrl> _record_data_bus;
};

#endif
