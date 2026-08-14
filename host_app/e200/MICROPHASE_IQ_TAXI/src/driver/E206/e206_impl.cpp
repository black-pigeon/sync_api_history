#include "./e206_impl.hpp"
#include "../E100/local_e100_regs.hpp"

#include <stdexcept>

namespace {
void throw_if_vcxo_command_failed(uint64_t result, const char* operation)
{
    if (result != 0u) {
        throw std::runtime_error(std::string("E206 VCXO command failed: ") + operation);
    }
}
} // namespace

E206Impl::E206Impl(const std::string port)
    : E100Impl(port, sdr::api::e206_udp_profile())
{
}

void E206Impl::set_vcxo_reference_source(VcxoReferenceSource source)
{
    throw_if_vcxo_command_failed(
        get_local_bus()->poke32_ack_value(
            e100::CUSTOM_SET_VCXO_REF_SOURCE, static_cast<uint32_t>(source), 1.0),
        "set reference source");
}

void E206Impl::set_vcxo_manual_dac(uint16_t value)
{
    throw_if_vcxo_command_failed(
        get_local_bus()->poke32_ack_value(e100::CUSTOM_SET_VCXO_DAC_VALUE, value, 1.0),
        "set manual DAC");
}

E206Impl::VcxoStatus E206Impl::get_vcxo_status()
{
    VcxoStatus status;
    status.raw = get_local_bus()->peek32(e100::CUSTOM_RB_GET_VCXO_STATUS, 1.0);
    status.locked = (status.raw & (1u << 0)) != 0u;
    status.reference_valid = (status.raw & (1u << 1)) != 0u;
    status.reference_is_10mhz = (status.raw & (1u << 2)) != 0u;
    status.reference_is_pps = (status.raw & (1u << 3)) != 0u;
    const uint32_t source = (status.raw >> 4) & 0x3u;
    status.selected_source = source <= static_cast<uint32_t>(VcxoReferenceSource::manual_dac)
                                 ? static_cast<VcxoReferenceSource>(source)
                                 : VcxoReferenceSource::pps;
    status.dac_value = static_cast<uint16_t>(status.raw >> 16);
    return status;
}
