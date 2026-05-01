#pragma once

#include <string>
#include <vector>

#include "dfone/control_client.hpp"
#include "dfone/protocol.hpp"
#include "dfone/stream_client.hpp"

namespace dfone {

class DfOneHost {
public:
    explicit DfOneHost(DeviceEndpoint endpoint);

    bool initialize();
    void shutdown();

    bool apply_stream_config(const StreamConfig &config);
    bool set_sample_rate(std::uint32_t sample_rate_hz);
    bool set_rx_gain(std::uint32_t gain_db);
    bool set_tx_attenuation(std::uint32_t atten_db);
    bool set_tx_cal_source(std::uint32_t source);
    bool set_ref_clock_source(std::uint32_t source);
    bool configure_adf4002();
    bool set_rx_lo_frequency(std::uint64_t rx_lo_hz);
    bool set_tx_lo_frequency(std::uint64_t tx_lo_hz);
    bool tune_lo_frequency(std::uint64_t lo_hz);
    bool set_work_mode(WorkMode mode);
    bool run_calibration_once(const CaptureRequest &request);
    bool capture_once(const CaptureRequest &request);
    bool capture_uncorrected_once(const CaptureRequest &request);
    bool load_calibration_table(const std::string &path);
    bool save_calibration_table(const std::string &path) const;
    bool find_calibration_entry(const CalibrationKey &key, CalibrationEntry &entry) const;
    std::size_t calibration_entry_count() const;

    const CalibrationEntry &last_calibration() const;
    const CaptureSnapshot &last_capture_snapshot() const;
    std::string describe_state() const;

private:
    DeviceEndpoint endpoint_;
    StreamConfig last_config_{};
    CalibrationEntry last_calibration_{};
    std::vector<CalibrationEntry> calibration_table_;
    CaptureSnapshot last_capture_snapshot_{};
    WorkMode work_mode_ = WorkMode::kNormal;
    bool initialized_ = false;
    ControlClient control_;
    StreamClient stream_;
};

}  // namespace dfone
