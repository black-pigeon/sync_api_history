#pragma once

#include <array>
#include <string>
#include <vector>

#include "dfone/internal/control_client.hpp"
#include "dfone/internal/protocol.hpp"
#include "dfone/internal/stream_client.hpp"

namespace dfone {

// Low-level host/factory interface used below the common API layer.
// Customer applications and normal GUI capture should prefer dfone/session.hpp,
// which hides calibration tables and phase calculation.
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
    bool set_rx_lo_frequency(std::uint64_t rx_lo_hz);
    bool set_tx_lo_frequency(std::uint64_t tx_lo_hz);
    bool tune_lo_frequency(std::uint64_t lo_hz);
    bool set_work_mode(WorkMode mode);
    bool get_record_storage_has_ssd(bool &has_ssd);
    bool run_calibration_once(const CaptureRequest &request);
    bool capture_once(const CaptureRequest &request);
    bool capture_internal_calibrated_once(const CaptureRequest &request);
    bool capture_uncorrected_once(const CaptureRequest &request);
    bool record_iq(const RecordRequest &request);
    void set_calibration_entry(const CalibrationEntry &entry);
    // Host-side table I/O is for factory/refinement workflows; normal capture
    // uses the board active calibration table.
    bool load_calibration_table(const std::string &path);
    bool save_calibration_table(const std::string &path) const;
    std::size_t calibration_entry_count() const;
    const std::vector<CalibrationEntry> &calibration_entries() const;
    std::uint32_t current_rx_gain_db() const;
    std::uint32_t current_tx_attenuation_db() const;
    std::uint32_t last_calibration_iq_peak() const;

    const CalibrationEntry &last_calibration() const;
    const CaptureSnapshot &last_capture_snapshot() const;
    std::string describe_state() const;

private:
    bool auto_set_calibration_tx_attenuation(const CaptureRequest &request);

    DeviceEndpoint endpoint_;
    StreamConfig last_config_{};
    CalibrationEntry last_calibration_{};
    std::vector<CalibrationEntry> calibration_table_;
    CaptureSnapshot last_capture_snapshot_{};
    WorkMode work_mode_ = WorkMode::kNormal;
    bool initialized_ = false;
    bool stream_config_valid_ = false;
    bool calibration_lo_valid_ = false;
    std::uint64_t calibration_lo_hz_ = 0;
    std::uint32_t last_calibration_iq_peak_ = 0;
    ControlClient control_;
    StreamClient stream_;
};

}  // namespace dfone
