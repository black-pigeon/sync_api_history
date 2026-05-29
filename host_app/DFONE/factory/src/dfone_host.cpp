#include "dfone/internal/dfone_host.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <fstream>
#include <sstream>
#include <thread>

#include "dfone/internal/iq_processing.hpp"
#include "dfone/internal/log.hpp"

namespace dfone {
namespace {

constexpr auto kCalibrationLoSettleDelay = std::chrono::milliseconds(50);
constexpr auto kTxAttenSettleDelay = std::chrono::milliseconds(10);
constexpr std::uint32_t kCalibrationRxGainDb = 30;
constexpr std::uint32_t kCalibrationTxAttenMinDb = 0;
constexpr std::uint32_t kCalibrationTxAttenMaxDb = 60;
constexpr std::uint32_t kCalibrationIqTargetPeak = 1024;
constexpr std::uint32_t kCalibrationIqLowPeak = 900;
constexpr std::uint32_t kCalibrationIqHardPeak = 1024;
constexpr std::uint32_t kCalibrationIqFailPeak = 1150;
constexpr int kCalibrationTxAttenMaxStepDb = 12;
constexpr int kCalibrationTxAttenMaxIterations = 6;
constexpr int kCalibrationFinalCaptureRetries = 4;
constexpr std::uint32_t kCommandSetTxAtten = 0x0007;
constexpr std::uint32_t kCommandSetTxCalSource = 0x0008;
constexpr std::uint32_t kCommandGetInternalUncalIq = 0x0019;
constexpr std::uint32_t kCommandGetExternalUncalIq = 0x001A;
constexpr std::uint32_t kCommandSetCalRxLoFreq = 0x0032;
constexpr std::uint32_t kCommandGetInternalCalOnlyIq = 0x0023;

std::string add_suffix_before_extension(const std::string &path, const std::string &suffix)
{
    const std::size_t dot = path.find_last_of('.');
    if (dot == std::string::npos) {
        return path + suffix;
    }
    return path.substr(0, dot) + suffix + path.substr(dot);
}

bool same_calibration_key(const CalibrationEntry &entry, const CalibrationKey &key)
{
    return entry.key.sample_rate_hz == key.sample_rate_hz &&
	   entry.key.rx_lo_hz == key.rx_lo_hz;
}

void upsert_calibration_entry(std::vector<CalibrationEntry> &table,
                              const CalibrationEntry &entry)
{
    for (auto &existing : table) {
        if (same_calibration_key(existing, entry.key)) {
            existing = entry;
            return;
        }
    }
    table.push_back(entry);
}

bool copy_phase_values(const std::vector<int> &values,
                       std::size_t offset,
                       std::array<std::int16_t, kPhaseCompCount> &phase)
{
    if (values.size() < offset + kPhaseCompCount) {
        return false;
    }

    for (std::size_t i = 0; i < kPhaseCompCount; ++i) {
        const int parsed = values[offset + i];
        if (parsed < -32768 || parsed > 32767) {
            return false;
        }
        phase[i] = static_cast<std::int16_t>(parsed);
    }
    return true;
}

bool read_calibration_phase_values(std::istream &in, CalibrationEntry &entry)
{
    std::vector<int> values;
    int parsed = 0;
    while (in >> parsed) {
        if (parsed < -32768 || parsed > 32767) {
            return false;
        }
        values.push_back(parsed);
    }
    if (!in.eof()) {
        return false;
    }

    if (values.size() == kPhaseCompCount) {
        return copy_phase_values(values, 0, entry.switch_phase_delta);
    }
    if (values.size() == kPhaseCompCount * 3) {
        return copy_phase_values(values, 0, entry.internal_phase) &&
               copy_phase_values(values, kPhaseCompCount, entry.external_phase) &&
               copy_phase_values(values, kPhaseCompCount * 2, entry.switch_phase_delta);
    }
    return false;
}

void write_phase_array(std::ostream &out,
                       const std::array<std::int16_t, kPhaseCompCount> &phase)
{
    for (const auto v : phase) {
        out << ' ' << static_cast<int>(v);
    }
}

std::vector<std::uint8_t> limit_capture_payload(const std::vector<std::uint8_t> &payload,
                                                const CaptureRequest &request)
{
    constexpr std::size_t kBytesPerFrame = kIqChannelCount * 2 * sizeof(std::int16_t);
    const std::size_t requested_bytes = request.sample_count * kBytesPerFrame;
    if (requested_bytes == 0 || requested_bytes >= payload.size()) {
        return payload;
    }
    return std::vector<std::uint8_t>(payload.begin(), payload.begin() + requested_bytes);
}

std::uint32_t clamp_tx_atten_db(std::uint32_t atten_db)
{
    return std::max(kCalibrationTxAttenMinDb,
                    std::min(kCalibrationTxAttenMaxDb, atten_db));
}

bool set_tx_attenuation_and_wait(ControlClient &control, std::uint32_t atten_db)
{
    if (!control.send_command_raw(kCommandSetTxAtten, atten_db)) {
        return false;
    }
    std::this_thread::sleep_for(kTxAttenSettleDelay);
    return true;
}

bool send_tx_cal_source_command(ControlClient &control, std::uint32_t source)
{
    return control.send_command_raw(kCommandSetTxCalSource, source != 0U ? 1U : 0U);
}

bool send_calibration_rx_lo_command(ControlClient &control, std::uint64_t rx_lo_hz)
{
    return control.send_command_raw(kCommandSetCalRxLoFreq, rx_lo_hz);
}

bool request_internal_uncalibrated_iq(ControlClient &control,
                                      StreamClient &stream,
                                      IqCapture &capture,
                                      std::size_t sample_count)
{
    return control.request_iq_raw(kCommandGetInternalUncalIq, capture, stream, sample_count);
}

bool request_external_uncalibrated_iq(ControlClient &control,
                                      StreamClient &stream,
                                      IqCapture &capture,
                                      std::size_t sample_count)
{
    return control.request_iq_raw(kCommandGetExternalUncalIq, capture, stream, sample_count);
}

bool request_internal_calibrated_iq(ControlClient &control,
                                    StreamClient &stream,
                                    IqCapture &capture,
                                    std::size_t sample_count)
{
    return control.request_iq_raw(kCommandGetInternalCalOnlyIq, capture, stream, sample_count);
}

std::int16_t read_i16_le(const std::uint8_t *p)
{
    const std::uint16_t u = static_cast<std::uint16_t>(p[0]) |
                            static_cast<std::uint16_t>(p[1] << 8U);
    return static_cast<std::int16_t>(u);
}

std::uint32_t max_abs_iq_sample(const std::vector<std::uint8_t> &payload)
{
    std::uint32_t peak = 0;
    const std::size_t samples = payload.size() / sizeof(std::int16_t);
    for (std::size_t i = 0; i < samples; ++i) {
        const auto v = static_cast<int>(read_i16_le(payload.data() + i * sizeof(std::int16_t)));
        const auto mag = static_cast<std::uint32_t>(std::abs(v));
        peak = std::max(peak, mag);
    }
    return peak;
}

std::uint32_t max_abs_iq_sample(const IqCapture &a, const IqCapture &b)
{
    return std::max(max_abs_iq_sample(a.payload), max_abs_iq_sample(b.payload));
}

std::int16_t wrap_phase_counts_local(std::int32_t v)
{
    while (v > 8191) {
        v -= 16384;
    }
    while (v < -8192) {
        v += 16384;
    }
    return static_cast<std::int16_t>(v);
}

std::array<std::int16_t, kPhaseCompCount> circular_mean_phase_counts(
    const std::vector<std::array<std::int16_t, kPhaseCompCount>> &values)
{
    constexpr double kCountsToRad = 2.0 * 3.14159265358979323846 / 16384.0;
    constexpr double kRadToCounts = 16384.0 / (2.0 * 3.14159265358979323846);
    std::array<std::int16_t, kPhaseCompCount> out{};
    for (std::size_t ch = 0; ch < out.size(); ++ch) {
        double sum_re = 0.0;
        double sum_im = 0.0;
        for (const auto &row : values) {
            const double rad = static_cast<double>(row[ch]) * kCountsToRad;
            sum_re += std::cos(rad);
            sum_im += std::sin(rad);
        }
        out[ch] = wrap_phase_counts_local(
            static_cast<std::int32_t>(std::llround(std::atan2(sum_im, sum_re) * kRadToCounts)));
    }
    return out;
}

std::uint32_t adjust_tx_atten_for_peak(std::uint32_t atten_db, std::uint32_t peak)
{
    if (peak == 0) {
        return kCalibrationTxAttenMinDb;
    }

    const double ratio = static_cast<double>(peak) /
                         static_cast<double>(kCalibrationIqTargetPeak);
    int delta_db = static_cast<int>(std::lround(20.0 * std::log10(ratio)));
    delta_db = std::max(-kCalibrationTxAttenMaxStepDb,
                        std::min(kCalibrationTxAttenMaxStepDb, delta_db));
    if (delta_db == 0) {
        delta_db = peak > kCalibrationIqTargetPeak ? 1 : -1;
    }

    const int next = static_cast<int>(atten_db) + delta_db;
    return clamp_tx_atten_db(static_cast<std::uint32_t>(std::max(0, next)));
}

bool should_save_capture_file(const CaptureRequest &request)
{
    return request.save_to_file && !request.output_path.empty();
}

}  // namespace

DfOneHost::DfOneHost(DeviceEndpoint endpoint)
    : endpoint_(endpoint)
    , control_(endpoint)
    , stream_(endpoint)
{
}

bool DfOneHost::initialize()
{
    if (initialized_) {
        return true;
    }

    if (!control_.connect()) {
        return false;
    }

    if (!stream_.open()) {
        control_.disconnect();
        return false;
    }

    initialized_ = true;
    log(LogLevel::Info, "DFONE host initialized");
    return true;
}

void DfOneHost::shutdown()
{
    stream_.close();
    control_.disconnect();
    initialized_ = false;
    stream_config_valid_ = false;
    calibration_lo_valid_ = false;
}

bool DfOneHost::apply_stream_config(const StreamConfig &config)
{
    if (!initialized_) {
        log(LogLevel::Error, "device is not initialized");
        return false;
    }

    if ((!stream_config_valid_ || last_config_.ref_clock_source != config.ref_clock_source) &&
        !control_.set_ref_clock_source(config.ref_clock_source)) {
        return false;
    }

    if ((!stream_config_valid_ || last_config_.sample_rate_hz != config.sample_rate_hz) &&
        !control_.set_sample_rate(config.sample_rate_hz)) {
        return false;
    }

    if ((!stream_config_valid_ || last_config_.rx_gain_db != config.rx_gain_db) &&
        !control_.set_rx_gain(config.rx_gain_db)) {
        return false;
    }

    if ((!stream_config_valid_ || last_config_.tx_cal_source != config.tx_cal_source) &&
        !send_tx_cal_source_command(control_, config.tx_cal_source)) {
        return false;
    }

    if (!stream_config_valid_ || last_config_.rx_lo_hz != config.rx_lo_hz) {
        if (!control_.set_rx_lo_frequency(config.rx_lo_hz)) {
            return false;
        }
        calibration_lo_valid_ = false;
    }

    last_config_ = config;
    stream_config_valid_ = true;
    return true;
}

bool DfOneHost::set_sample_rate(std::uint32_t sample_rate_hz)
{
    if (!initialized_) {
        log(LogLevel::Error, "device is not initialized");
        return false;
    }
    if (!control_.set_sample_rate(sample_rate_hz)) {
        return false;
    }
    last_config_.sample_rate_hz = sample_rate_hz;
    return true;
}

bool DfOneHost::set_rx_gain(std::uint32_t gain_db)
{
    if (!initialized_) {
        log(LogLevel::Error, "device is not initialized");
        return false;
    }
    if (!control_.set_rx_gain(gain_db)) {
        return false;
    }
    last_config_.rx_gain_db = gain_db;
    return true;
}

bool DfOneHost::set_tx_attenuation(std::uint32_t atten_db)
{
    if (!initialized_) {
        log(LogLevel::Error, "device is not initialized");
        return false;
    }
    if (!set_tx_attenuation_and_wait(control_, atten_db)) {
        return false;
    }
    last_config_.tx_atten_db = atten_db;
    return true;
}

bool DfOneHost::set_tx_cal_source(std::uint32_t source)
{
    if (!initialized_) {
        log(LogLevel::Error, "device is not initialized");
        return false;
    }
    source = source != 0U ? 1U : 0U;
    if (!send_tx_cal_source_command(control_, source)) {
        return false;
    }
    last_config_.tx_cal_source = source;
    return true;
}

bool DfOneHost::set_ref_clock_source(std::uint32_t source)
{
    if (!initialized_) {
        log(LogLevel::Error, "device is not initialized");
        return false;
    }
    source &= 0x3U;
    if (!control_.set_ref_clock_source(source)) {
        return false;
    }
    last_config_.ref_clock_source = source;
    return true;
}

bool DfOneHost::set_rx_lo_frequency(std::uint64_t rx_lo_hz)
{
    if (!initialized_) {
        log(LogLevel::Error, "device is not initialized");
        return false;
    }
    if (!control_.set_rx_lo_frequency(rx_lo_hz)) {
        return false;
    }
    last_config_.rx_lo_hz = rx_lo_hz;
    calibration_lo_valid_ = false;
    return true;
}

bool DfOneHost::set_tx_lo_frequency(std::uint64_t tx_lo_hz)
{
    if (!initialized_) {
        log(LogLevel::Error, "device is not initialized");
        return false;
    }
    log(LogLevel::Warn,
        "independent TX LO command is not defined by current DFONE firmware; RX LO command also sets active TX LO");
    last_config_.tx_lo_hz = tx_lo_hz;
    return true;
}

bool DfOneHost::tune_lo_frequency(std::uint64_t lo_hz)
{
    if (!initialized_) {
        log(LogLevel::Error, "device is not initialized");
        return false;
    }

    if (!send_calibration_rx_lo_command(control_, lo_hz)) {
        return false;
    }

    last_config_.rx_lo_hz = lo_hz;
    last_config_.tx_lo_hz = lo_hz;
    calibration_lo_hz_ = lo_hz;
    calibration_lo_valid_ = true;
    return true;
}

bool DfOneHost::auto_set_calibration_tx_attenuation(const CaptureRequest &request)
{
    std::uint32_t atten_db = clamp_tx_atten_db(last_config_.tx_atten_db);
    last_calibration_iq_peak_ = 0;

    for (int iter = 0; iter < kCalibrationTxAttenMaxIterations; ++iter) {
        if (!set_tx_attenuation_and_wait(control_, atten_db)) {
            return false;
        }
        last_config_.tx_atten_db = atten_db;

        IqCapture internal_capture;
        if (!request_internal_uncalibrated_iq(control_,
                                              stream_,
                                              internal_capture,
                                              request.sample_count)) {
            return false;
        }

        IqCapture external_capture;
        if (!request_external_uncalibrated_iq(control_,
                                              stream_,
                                              external_capture,
                                              request.sample_count)) {
            return false;
        }

        const std::uint32_t peak = max_abs_iq_sample(internal_capture, external_capture);
        last_calibration_iq_peak_ = peak;
        if (peak >= kCalibrationIqLowPeak && peak <= kCalibrationIqTargetPeak) {
            return true;
        }

        const std::uint32_t next_atten = adjust_tx_atten_for_peak(atten_db, peak);
        if (next_atten == atten_db) {
            return peak <= kCalibrationIqFailPeak;
        }
        atten_db = next_atten;
    }

    return last_calibration_iq_peak_ <= kCalibrationIqFailPeak;
}

bool DfOneHost::set_work_mode(WorkMode mode)
{
    if (!initialized_) {
        log(LogLevel::Error, "device is not initialized");
        return false;
    }

    work_mode_ = mode;
    return true;
}

bool DfOneHost::get_record_storage_has_ssd(bool &has_ssd)
{
    has_ssd = false;
    if (!initialized_) {
        log(LogLevel::Error, "device is not initialized");
        return false;
    }

    return control_.get_record_storage_has_ssd(has_ssd);
}

bool DfOneHost::run_calibration_once(const CaptureRequest &request)
{
    if (!initialized_) {
        log(LogLevel::Error, "device is not initialized");
        return false;
    }

    work_mode_ = WorkMode::kCalibration;

    if (!calibration_lo_valid_ || calibration_lo_hz_ != last_config_.rx_lo_hz) {
        if (!send_calibration_rx_lo_command(control_, last_config_.rx_lo_hz)) {
            return false;
        }
        calibration_lo_hz_ = last_config_.rx_lo_hz;
        calibration_lo_valid_ = true;
        std::this_thread::sleep_for(kCalibrationLoSettleDelay);
    }

    if (!control_.set_rx_gain(kCalibrationRxGainDb)) {
        return false;
    }
    last_config_.rx_gain_db = kCalibrationRxGainDb;

    if (!auto_set_calibration_tx_attenuation(request)) {
        return false;
    }

    const std::size_t phase_repeat_count = std::max<std::size_t>(1, request.phase_repeat_count);
    IqCapture internal_capture;
    IqCapture external_capture;
    std::vector<std::array<std::int16_t, kPhaseCompCount>> internal_phases;
    std::vector<std::array<std::int16_t, kPhaseCompCount>> external_phases;
    internal_phases.reserve(phase_repeat_count);
    external_phases.reserve(phase_repeat_count);

    for (int retry = 0; retry <= kCalibrationFinalCaptureRetries; ++retry) {
        std::uint32_t peak = 0;
        internal_phases.clear();
        external_phases.clear();

        for (std::size_t repeat = 0; repeat < phase_repeat_count; ++repeat) {
            if (!request_internal_uncalibrated_iq(control_,
                                                  stream_,
                                                  internal_capture,
                                                  request.sample_count)) {
                return false;
            }
            peak = std::max(peak, max_abs_iq_sample(internal_capture.payload));
            std::array<std::int16_t, kPhaseCompCount> phase{};
            if (!compute_relative_phase_counts(internal_capture.payload, phase)) {
                return false;
            }
            internal_phases.push_back(phase);
        }

        for (std::size_t repeat = 0; repeat < phase_repeat_count; ++repeat) {
            if (!request_external_uncalibrated_iq(control_,
                                                  stream_,
                                                  external_capture,
                                                  request.sample_count)) {
                return false;
            }
            peak = std::max(peak, max_abs_iq_sample(external_capture.payload));
            std::array<std::int16_t, kPhaseCompCount> phase{};
            if (!compute_relative_phase_counts(external_capture.payload, phase)) {
                return false;
            }
            external_phases.push_back(phase);
        }

        last_calibration_iq_peak_ = peak;
        if (last_calibration_iq_peak_ <= kCalibrationIqHardPeak) {
            break;
        }
        if (last_calibration_iq_peak_ <= kCalibrationIqFailPeak) {
            std::ostringstream oss;
            oss << "factory calibration IQ peak exceeded preferred limit but is within tolerance: peak_abs="
                << last_calibration_iq_peak_
                << " preferred_limit=" << kCalibrationIqHardPeak
                << " fail_limit=" << kCalibrationIqFailPeak
                << " rx_gain_db=" << last_config_.rx_gain_db
                << " tx_atten_db=" << last_config_.tx_atten_db;
            log(LogLevel::Warn, oss.str());
            break;
        }

        if (last_config_.tx_atten_db == kCalibrationTxAttenMaxDb ||
            retry == kCalibrationFinalCaptureRetries) {
            std::ostringstream oss;
            oss << "factory calibration IQ overflow risk: peak_abs="
                << last_calibration_iq_peak_
                << " fail_limit=" << kCalibrationIqFailPeak
                << " rx_gain_db=" << last_config_.rx_gain_db
                << " tx_atten_db=" << last_config_.tx_atten_db;
            log(LogLevel::Error, oss.str());
            return false;
        }

        const std::uint32_t next_atten =
            std::min(kCalibrationTxAttenMaxDb, last_config_.tx_atten_db + 1);
        std::ostringstream oss;
        oss << "factory calibration IQ peak exceeded limit, retrying with higher TX attenuation: peak_abs="
            << last_calibration_iq_peak_
            << " fail_limit=" << kCalibrationIqFailPeak
            << " rx_gain_db=" << last_config_.rx_gain_db
            << " tx_atten_db=" << last_config_.tx_atten_db
            << " next_tx_atten_db=" << next_atten;
        log(LogLevel::Warn, oss.str());
        if (!set_tx_attenuation_and_wait(control_, next_atten)) {
            return false;
        }
        last_config_.tx_atten_db = next_atten;
    }

    CalibrationEntry entry{};
    entry.key.sample_rate_hz = last_config_.sample_rate_hz;
    entry.key.rx_lo_hz = last_config_.rx_lo_hz;

    entry.internal_phase = circular_mean_phase_counts(internal_phases);
    entry.external_phase = circular_mean_phase_counts(external_phases);
    entry.switch_phase_delta = subtract_phase_counts(entry.external_phase, entry.internal_phase);
    last_calibration_ = entry;
    upsert_calibration_entry(calibration_table_, entry);
    last_capture_snapshot_.internal_iq = internal_capture.payload;
    last_capture_snapshot_.external_iq = external_capture.payload;
    last_capture_snapshot_.synchronized_iq.clear();
    last_capture_snapshot_.uncorrected_iq.clear();
    last_capture_snapshot_.synchronized_phase = {};

    if (should_save_capture_file(request)) {
        const auto internal_payload = limit_capture_payload(internal_capture.payload, request);
        const auto external_payload = limit_capture_payload(external_capture.payload, request);
        if (!write_binary_file(add_suffix_before_extension(request.output_path, "_internal"),
                               internal_payload)) {
            return false;
        }
        if (!write_binary_file(add_suffix_before_extension(request.output_path, "_external"),
                               external_payload)) {
            return false;
        }
    }

    std::ostringstream oss;
    oss << "calibration updated sample_rate_hz=" << entry.key.sample_rate_hz
        << " rx_lo_hz=" << entry.key.rx_lo_hz;
    log(LogLevel::Info, oss.str());
    return true;
}

bool DfOneHost::capture_once(const CaptureRequest &request)
{
    if (!initialized_) {
        log(LogLevel::Error, "device is not initialized");
        return false;
    }

    work_mode_ = WorkMode::kNormal;

    IqCapture capture;
    if (!control_.request_synchronized_iq(capture, stream_, request.sample_count)) {
        return false;
    }

    const auto output_payload = limit_capture_payload(capture.payload, request);
    last_capture_snapshot_.synchronized_iq = capture.payload;
    (void)compute_relative_phase_counts(capture.payload, last_capture_snapshot_.synchronized_phase);
    if (should_save_capture_file(request) && !write_binary_file(request.output_path, output_payload)) {
        return false;
    }

    return true;
}

bool DfOneHost::capture_internal_calibrated_once(const CaptureRequest &request)
{
    if (!initialized_) {
        log(LogLevel::Error, "device is not initialized");
        return false;
    }

    work_mode_ = WorkMode::kNormal;

    IqCapture capture;
    if (!request_internal_calibrated_iq(control_, stream_, capture, request.sample_count)) {
        return false;
    }

    const auto output_payload = limit_capture_payload(capture.payload, request);
    last_capture_snapshot_.internal_calibrated_iq = capture.payload;
    if (should_save_capture_file(request) &&
        !write_binary_file(add_suffix_before_extension(request.output_path, "_internal_cal"),
                           output_payload)) {
        return false;
    }

    return true;
}

bool DfOneHost::capture_uncorrected_once(const CaptureRequest &request)
{
    if (!initialized_) {
        log(LogLevel::Error, "device is not initialized");
        return false;
    }

    work_mode_ = WorkMode::kNormal;

    IqCapture capture;
    if (!control_.request_uncorrected_iq(capture, stream_, request.sample_count)) {
        return false;
    }

    const auto output_payload = limit_capture_payload(capture.payload, request);
    last_capture_snapshot_.uncorrected_iq = capture.payload;
    if (should_save_capture_file(request) &&
        !write_binary_file(add_suffix_before_extension(request.output_path, "_uncorrected"),
                           output_payload)) {
        return false;
    }

    return true;
}

bool DfOneHost::record_iq(const RecordRequest &request)
{
    if (!initialized_) {
        log(LogLevel::Error, "device is not initialized");
        return false;
    }

    work_mode_ = WorkMode::kNormal;
    return control_.start_record(request, stream_);
}

void DfOneHost::set_calibration_entry(const CalibrationEntry &entry)
{
    last_calibration_ = entry;
    upsert_calibration_entry(calibration_table_, entry);
}

bool DfOneHost::load_calibration_table(const std::string &path)
{
    std::ifstream in(path);
    if (!in) {
        log(LogLevel::Error, "open calibration table failed: " + path);
        return false;
    }

    std::vector<CalibrationEntry> loaded;
    std::string line;
    std::size_t line_no = 0;
    while (std::getline(in, line)) {
        ++line_no;
        if (line.empty() || line[0] == '#') {
            continue;
        }

        std::istringstream row(line);
        CalibrationEntry entry{};
        if (!(row >> entry.key.sample_rate_hz >> entry.key.rx_lo_hz) ||
            !read_calibration_phase_values(row, entry)) {
            std::ostringstream oss;
            oss << "invalid calibration table row " << line_no << ": " << path;
            log(LogLevel::Error, oss.str());
            return false;
        }
        upsert_calibration_entry(loaded, entry);
    }

    calibration_table_ = std::move(loaded);

    std::ostringstream oss;
    oss << "loaded calibration table entries=" << calibration_table_.size()
        << " path=" << path;
    log(LogLevel::Info, oss.str());
    return true;
}

bool DfOneHost::save_calibration_table(const std::string &path) const
{
    std::ofstream out(path);
    if (!out) {
        log(LogLevel::Error, "open calibration table for write failed: " + path);
        return false;
    }

    out << "# DFONE calibration table v2\n";
    out << "# tx_cal_source " << last_config_.tx_cal_source << ' '
        << (last_config_.tx_cal_source != 0 ? "tone" : "zc") << '\n';
    out << "# sample_rate_hz rx_lo_hz switch_phase_delta[7]\n";
    for (const auto &entry : calibration_table_) {
        out << entry.key.sample_rate_hz << ' ' << entry.key.rx_lo_hz;
        write_phase_array(out, entry.switch_phase_delta);
        out << '\n';
    }

    if (!out) {
        log(LogLevel::Error, "write calibration table failed: " + path);
        return false;
    }

    std::ostringstream oss;
    oss << "saved calibration table entries=" << calibration_table_.size()
        << " path=" << path;
    log(LogLevel::Info, oss.str());
    return true;
}

std::size_t DfOneHost::calibration_entry_count() const
{
    return calibration_table_.size();
}

const std::vector<CalibrationEntry> &DfOneHost::calibration_entries() const
{
    return calibration_table_;
}

std::uint32_t DfOneHost::current_rx_gain_db() const
{
    return last_config_.rx_gain_db;
}

std::uint32_t DfOneHost::current_tx_attenuation_db() const
{
    return last_config_.tx_atten_db;
}

std::uint32_t DfOneHost::last_calibration_iq_peak() const
{
    return last_calibration_iq_peak_;
}

const CalibrationEntry &DfOneHost::last_calibration() const
{
    return last_calibration_;
}

const CaptureSnapshot &DfOneHost::last_capture_snapshot() const
{
    return last_capture_snapshot_;
}

std::string DfOneHost::describe_state() const
{
    std::ostringstream oss;
    oss << "endpoint=" << endpoint_.device_ip
        << " cmd_port=" << endpoint_.command_port
        << " data_port=" << endpoint_.data_port
        << " sample_rate_hz=" << last_config_.sample_rate_hz
        << " rx_gain_db=" << last_config_.rx_gain_db
        << " tx_atten_db=" << last_config_.tx_atten_db
        << " tx_cal_source=" << last_config_.tx_cal_source
        << " ref_clock_source=" << last_config_.ref_clock_source
        << " rx_lo_hz=" << last_config_.rx_lo_hz
        << " tx_lo_hz=" << last_config_.tx_lo_hz
        << " mode=" << (work_mode_ == WorkMode::kCalibration ? "calibration" : "normal")
        << " initialized=" << (initialized_ ? "yes" : "no");
    return oss.str();
}

}  // namespace dfone
