#pragma once

#include "imgui.h"

#include "dfone/internal/doa_processing.hpp"
#include "dfone/internal/dfone_host.hpp"
#include "dfone/internal/iq_processing.hpp"

#include <array>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace dfone_gui {

namespace fs = std::filesystem;

constexpr int kTextBufLen = 256;
constexpr std::uint64_t kFactoryCalStartHz = 70'000'000ULL;
constexpr std::uint64_t kFactoryCalEndHz = 6'000'000'000ULL;
constexpr std::uint64_t kFactoryCalStepHz = 1'000'000ULL;
constexpr double kHzPerMhz = 1.0e6;
constexpr int kFactoryCalSaveEvery = 50;
constexpr int kFactoryCalDefaultSamples = 65536;
constexpr int kBoardCalibrationDefaultPort = 49310;
constexpr std::size_t kMaxBoardCalibrationTableBytes = 32U * 1024U * 1024U;

struct GuiModel {
    char device_ip[kTextBufLen] = "192.168.7.2";
    int command_port = dfone::kDefaultCommandPort;
    int data_port = dfone::kDefaultDataPort;
    double sample_rate_msps = 30.72;
    int rx_gain_db = 30;
    int tx_cal_source = 0;
    int ref_clock_source = 0;
    double rx_lo_mhz = 2400.0;
    int capture_samples = 65536;
    int capture_continuous_interval_ms = 0;
    char pluto_ip[kTextBufLen] = "192.168.1.10";
    char compensation_verify_output_table_path[kTextBufLen] =
        "dfone_calibration_external_refined.txt";
    char compensation_verify_source_command[kTextBufLen] =
        "iio_attr -q -u ip:{pluto_ip} -c ad9361-phy altvoltage1 frequency {tx_hz} && "
        "iio_attr -q -u ip:{pluto_ip} -o -c ad9361-phy voltage0 hardwaregain {tx_gain_db}";
    long long compensation_verify_source_offset_hz = 0;
    double compensation_verify_start_mhz =
        static_cast<double>(kFactoryCalStartHz) / kHzPerMhz;
    double compensation_verify_end_mhz =
        static_cast<double>(kFactoryCalEndHz) / kHzPerMhz;
    int compensation_verify_repeats = 3;
    int compensation_verify_settle_ms = 50;
    double factory_cal_start_mhz = static_cast<double>(kFactoryCalStartHz) / kHzPerMhz;
    double factory_cal_end_mhz = static_cast<double>(kFactoryCalEndHz) / kHzPerMhz;
    double factory_cal_step_mhz = static_cast<double>(kFactoryCalStepHz) / kHzPerMhz;
    int factory_cal_samples = kFactoryCalDefaultSamples;
    int factory_cal_repeats = 1;
    int plot_samples = 1024;
    int segment_len = 2048;
    bool show_doa_window = false;
    bool focus_doa_window = false;
    int doa_algorithm = 0;
    double doa_center_mhz = 2400.0;
    double doa_element_spacing_m = 0.0625;
    double doa_array_radius_m = 0.065;
    double doa_custom_x_m[dfone::kIqChannelCount] = {
        0.065000,
        0.045962,
        0.000000,
        -0.045962,
        -0.065000,
        -0.045962,
        0.000000,
        0.045962,
    };
    double doa_custom_y_m[dfone::kIqChannelCount] = {
        0.000000,
        0.045962,
        0.065000,
        0.045962,
        0.000000,
        -0.045962,
        -0.065000,
        -0.045962,
    };
    double doa_angle_min_deg = -90.0;
    double doa_angle_max_deg = 90.0;
    double doa_angle_step_deg = 0.5;
    int doa_start_sample = 0;
    int doa_sample_count = 4096;
    int doa_peak_count = 1;
    int doa_signal_count = 1;
    int doa_continuous_interval_ms = 0;
    bool doa_remove_dc = true;
    bool doa_normalize_channels = true;
    bool doa_enabled_channels[dfone::kIqChannelCount] = {true, true, true, true, true, true, true, true};
    bool save_capture_to_file = false;
    char output_path[kTextBufLen] = "dfone_iq.cs16";
    char applied_calibration_table_path[kTextBufLen] = "dfone_calibration_table.txt";
    char factory_calibration_table_path[kTextBufLen] =
        "dfone_calibration_zc_70MHz_6000MHz_step1MHz.txt";
    char factory_rx_gain_table_path[kTextBufLen] =
        "dfone_gain_zc_70MHz_6000MHz_step1MHz.txt";
    int board_calibration_port = kBoardCalibrationDefaultPort;
    char board_calibration_table_path[kTextBufLen] =
        "/etc/dfone/calibration/dfone_calibration_table.txt";
};

struct GuiRuntime {
    struct PendingControlUpdate {
        bool has_sample_rate_hz = false;
        std::uint32_t sample_rate_hz = 0;
        bool has_rx_gain_db = false;
        std::uint32_t rx_gain_db = 0;
        bool has_tx_cal_source = false;
        std::uint32_t tx_cal_source = 0;
        bool has_ref_clock_source = false;
        std::uint32_t ref_clock_source = 0;
        bool has_rx_lo_hz = false;
        std::uint64_t rx_lo_hz = 0;
    };

    std::unique_ptr<dfone::DfOneHost> host;
    dfone::CalibrationEntry last_calibration{};
    std::shared_ptr<const dfone::IqAnalysis> internal_analysis;
    std::shared_ptr<const dfone::IqAnalysis> external_analysis;
    std::shared_ptr<const dfone::IqAnalysis> normal_analysis;
    std::shared_ptr<const dfone::IqAnalysis> internal_calibrated_analysis;
    std::shared_ptr<const dfone::IqAnalysis> uncorrected_analysis;
    std::shared_ptr<const dfone::IqAnalysis> doa_analysis;
    std::shared_ptr<const dfone::DoaResult> doa_result;
    std::size_t calibration_entry_count = 0;
    bool connected = false;
    bool pluto_connected = false;
    bool busy = false;
    bool factory_cal_running = false;
    bool factory_cal_cancel = false;
    bool compensation_verify_running = false;
    bool compensation_verify_cancel = false;
    bool focus_normal_iq_tab = false;
    bool capture_continuous_running = false;
    bool capture_continuous_cancel = false;
    bool doa_continuous_running = false;
    bool doa_continuous_cancel = false;
    std::uint64_t capture_continuous_iterations = 0;
    std::uint64_t doa_continuous_iterations = 0;
    PendingControlUpdate pending_control_update{};
    int factory_cal_step = 0;
    int factory_cal_total = 0;
    std::uint64_t factory_cal_freq_hz = 0;
    int compensation_verify_step = 0;
    int compensation_verify_total = 0;
    std::uint64_t compensation_verify_rx_hz = 0;
    std::uint64_t compensation_verify_tx_hz = 0;
    std::uint32_t compensation_verify_tx_atten_db = 0;
    std::uint32_t compensation_verify_iq_peak_abs = 0;
    double last_sample_rate_update_ms = -1.0;
    std::uint32_t last_sample_rate_update_hz = 0;
    double last_rx_lo_update_ms = -1.0;
    std::uint64_t last_rx_lo_update_hz = 0;
    std::string last_control_timing;
    std::string pluto_ip_connected;
    std::string applied_calibration_source = "local file";
    std::string status = "Idle";
    std::string error;
    std::thread worker;
    std::mutex mutex;
};

struct FilePickerState {
    fs::path current_dir;
    std::string error;
};

struct FactoryRxGainEntry {
    std::uint32_t sample_rate_hz = 0;
    std::uint64_t rx_lo_hz = 0;
    std::uint32_t rx_gain_db = 0;
    std::uint32_t tx_atten_db = 0;
    std::uint32_t iq_peak_abs = 0;
};

constexpr ImU32 kChannelColors[dfone::kIqChannelCount] = {
    IM_COL32(238, 95, 91, 255),
    IM_COL32(245, 166, 35, 255),
    IM_COL32(247, 220, 92, 255),
    IM_COL32(103, 194, 58, 255),
    IM_COL32(55, 190, 190, 255),
    IM_COL32(64, 145, 255, 255),
    IM_COL32(161, 116, 255, 255),
    IM_COL32(237, 106, 194, 255),
};

dfone::DeviceEndpoint make_endpoint(const GuiModel &model);
dfone::StreamConfig make_stream_config(const GuiModel &model);
dfone::CaptureRequest make_capture_request(const GuiModel &model);
dfone::DoaConfig make_doa_config(const GuiModel &model);

bool input_int_commit(const char *label, int *value);
bool input_double_commit(const char *label, double *value);
std::string path_for_input(const fs::path &path);
void copy_path_to_buffer(const std::string &path, char *target, std::size_t target_size);
void draw_file_picker_popup(const char *popup_id,
                            FilePickerState &state,
                            char *target,
                            std::size_t target_size);

std::uint64_t mhz_to_hz(double mhz);
std::string factory_cal_mhz_token(double mhz);
const char *tx_cal_source_token(int source);
const char *tx_cal_source_label(int source);
void update_factory_calibration_table_path(GuiModel &model);
std::int16_t wrap_phase_counts_local(std::int32_t v);
std::array<std::int16_t, dfone::kPhaseCompCount> add_phase_counts_local(
    const std::array<std::int16_t, dfone::kPhaseCompCount> &a,
    const std::array<std::int16_t, dfone::kPhaseCompCount> &b);
std::array<std::int16_t, dfone::kPhaseCompCount> circular_mean_phase_counts(
    const std::vector<std::array<std::int16_t, dfone::kPhaseCompCount>> &values);
void replace_all(std::string &text, const std::string &from, const std::string &to);
std::string format_mhz_fixed(std::uint64_t hz);
std::uint32_t factory_calibration_atten_db_local(std::uint64_t freq_hz);
std::uint32_t factory_calibration_atten_db_for_frequency(const GuiModel &model,
                                                         std::uint32_t sample_rate_hz,
                                                         std::uint64_t freq_hz);
std::string shell_single_quote(const std::string &text);
std::string build_pluto_probe_command(const GuiModel &model);
std::string build_compensation_source_command(const GuiModel &model,
                                              std::uint64_t rx_hz,
                                              std::uint64_t tx_hz,
                                              std::uint32_t atten_db);

bool board_put_calibration_table_tcp(const GuiModel &model,
                                     const char *local_path,
                                     const char *remote_path,
                                     std::string &error);
bool board_get_calibration_table_tcp(const GuiModel &model,
                                     const char *remote_path,
                                     const char *local_path,
                                     std::string &error);
bool write_compensation_verified_table(
    const char *path,
    const std::vector<dfone::CalibrationEntry> &entries,
    const GuiModel &model);
bool write_factory_rx_gain_table(const char *path,
                                 const std::vector<FactoryRxGainEntry> &entries,
                                 const GuiModel &model);

void apply_style();
void draw_status_bar(const GuiRuntime &runtime);
void draw_channel_legend();
void draw_phase_tracking_plot(const char *label, const dfone::IqAnalysis &iq);
void draw_doa_spectrum_plot(const char *label, const dfone::DoaResult &result);
void draw_iq_analysis(const char *label, const dfone::IqAnalysis &iq);
dfone::IqAnalysis build_switch_phase_delta_analysis(const dfone::IqAnalysis &internal_iq,
                                                    const dfone::IqAnalysis &external_iq);

}  // namespace dfone_gui
