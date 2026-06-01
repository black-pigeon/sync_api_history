#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace dfone {

constexpr std::uint16_t kDefaultCommandPort = 49208;
constexpr std::uint16_t kDefaultDataPort = 49209;
constexpr std::size_t kPacketHeaderBytes = 32;
constexpr std::size_t kControlFrameBytes = 32;
constexpr std::size_t kPacketHeaderExtensionWords = 4;
constexpr std::uint32_t kCommandWriteReg = 0x0002;
constexpr std::uint32_t kCommandReadReg = 0x0003;
constexpr std::uint32_t kCommandFlagRead = 0x01;
constexpr std::uint32_t kCommandFlagWrite = 0x02;
constexpr std::size_t kPhaseCompCount = 7;
constexpr std::size_t kIqChannelCount = 8;

enum class PacketType : std::uint16_t {
    kControl = 0x5501,
    kResponse = 0x5502,
    kRxIq = 0x5503,
    kTxIq = 0x5504,
    kTxFlowControl = 0x5505,
    kCalibration = 0x5506,
    kRecordIq = 0x5507,
};

enum class CommandAddress : std::uint32_t {
    kSetRxGain = 0x0000,
    kSetSampleClockRate = 0x0001,
    kSetRxLoFreqLow = 0x0002,
    kSetRxLoFreqHigh = 0x0003,
#ifdef DFONE_FACTORY_HOST
    kSetCalPhaseFactory = 0x0004,
    kSetCalPhaseInternal = 0x0005,
#endif
    kGetIq = 0x0006,
#ifdef DFONE_FACTORY_HOST
    kSetTxAtten = 0x0007,
    kSetTxCalSource = 0x0008,
    kSetSwitchPhase0 = 0x0010,
    kSetSwitchPhase1 = 0x0011,
    kSetSwitchPhase2 = 0x0012,
    kSetSwitchPhase3 = 0x0013,
    kSetSwitchPhase4 = 0x0014,
    kSetSwitchPhase5 = 0x0015,
    kSetSwitchPhase6 = 0x0016,
    kSetDmaSource = 0x0017,
    kSetRfSwitch = 0x0018,
    kGetInternalUncalIq = 0x0019,
    kGetExternalUncalIq = 0x001A,
#endif
    kGetUncorrectedIq = 0x001B,
#ifdef DFONE_FACTORY_HOST
    kSetCalRxLoFreqLow = 0x001C,
    kSetCalRxLoFreqHigh = 0x001D,
#endif
    kSetRefClockSource = 0x001E,
    kSetRecordEnableChan = 0x0020,
    kGetRecordStorageHasSsd = 0x0021,
    kStartRecordMb = 0x0022,
#ifdef DFONE_FACTORY_HOST
    kGetInternalCalOnlyIq = 0x0023,
#endif
    kSetRxLoFreq = 0x0031,
#ifdef DFONE_FACTORY_HOST
    kSetCalRxLoFreq = 0x0032,
#endif
};

#ifdef DFONE_FACTORY_HOST
enum class WorkMode {
    kCalibration,
    kNormal,
};

enum class RfSwitchMode : std::uint32_t {
    kInternal = 0,
    kExternal = 1,
};
#endif

struct DeviceEndpoint {
    std::string device_ip = "192.168.7.2";
    std::uint16_t command_port = kDefaultCommandPort;
    std::uint16_t data_port = kDefaultDataPort;
};

struct StreamConfig {
    std::uint32_t sample_rate_hz = 30'720'000;
    std::uint32_t rx_gain_db = 0;
    std::uint32_t tx_atten_db = 0;
    std::uint32_t tx_cal_source = 0;
    std::uint32_t ref_clock_source = 0;
    std::uint64_t rx_lo_hz = 2'400'000'000ULL;
#ifdef DFONE_FACTORY_HOST
    std::uint64_t tx_lo_hz = 2'400'000'000ULL;
    std::array<std::int16_t, kPhaseCompCount> phase_comp{};
#endif
};

#ifdef DFONE_FACTORY_HOST
struct CalibrationKey {
    std::uint32_t sample_rate_hz = 0;
    std::uint64_t rx_lo_hz = 0;
};

struct CalibrationEntry {
    CalibrationKey key{};
    std::array<std::int16_t, kPhaseCompCount> internal_phase{};
    std::array<std::int16_t, kPhaseCompCount> external_phase{};
    std::array<std::int16_t, kPhaseCompCount> switch_phase_delta{};
};

struct CaptureSnapshot {
    std::vector<std::uint8_t> internal_iq;
    std::vector<std::uint8_t> external_iq;
    std::vector<std::uint8_t> synchronized_iq;
    std::vector<std::uint8_t> internal_calibrated_iq;
    std::vector<std::uint8_t> uncorrected_iq;
    std::array<std::int16_t, kPhaseCompCount> synchronized_phase{};
};
#endif

struct CaptureRequest {
    std::size_t sample_count = 65'536;
    std::size_t phase_repeat_count = 1;
    std::string output_path = "iq_once.cs16";
    // Explicit opt-in for writing .cs16 files. Captures normally stay in memory.
    bool save_to_file = false;
    bool continuous = false;
};

struct RecordRequest {
    std::uint8_t channel_mask = 0x1;
    std::uint32_t length_mb = 4;
    std::string output_path = "dfone_record.cs16";
};

using RecordProgressCallback = std::function<void(std::uint64_t, std::uint64_t)>;

struct PacketHeader {
    std::uint16_t magic_type = 0;
    std::uint16_t seq = 0;
    std::uint8_t sid = 0;
    std::uint32_t packet_len = 0;
    std::uint64_t timestamp = 0;
    std::array<std::uint32_t, kPacketHeaderExtensionWords> extension_words{};
};

struct IqCapture {
    PacketHeader header{};
    std::vector<std::uint8_t> payload;
};

struct CommandWord {
    std::uint32_t addr = 0;
    std::uint32_t data = 0;
};

}  // namespace dfone
