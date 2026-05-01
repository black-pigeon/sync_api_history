#include "dfone/dfone_host.hpp"

#include <chrono>
#include <limits>
#include <fstream>
#include <sstream>
#include <thread>

#include "dfone/iq_processing.hpp"
#include "dfone/log.hpp"

namespace dfone {
namespace {

constexpr auto kCalibrationLoSettleDelay = std::chrono::milliseconds(50);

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

std::uint64_t freq_delta_hz(std::uint64_t a, std::uint64_t b)
{
    return a > b ? a - b : b - a;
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

std::uint32_t calibration_tx_atten_db(std::uint64_t freq_hz)
{
    if (freq_hz < 1'400'000'000ULL) {
        return 10;
    }
    if (freq_hz <= 2'200'000'000ULL) {
        return 8;
    }
    return 3;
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
}

bool DfOneHost::apply_stream_config(const StreamConfig &config)
{
    if (!initialized_) {
        log(LogLevel::Error, "device is not initialized");
        return false;
    }

    if (!control_.set_ref_clock_source(config.ref_clock_source)) {
        return false;
    }

    if (!control_.set_sample_rate(config.sample_rate_hz)) {
        return false;
    }

    if (!control_.set_rx_gain(config.rx_gain_db)) {
        return false;
    }

    if (!control_.set_tx_attenuation(config.tx_atten_db)) {
        return false;
    }

    if (!control_.set_tx_cal_source(config.tx_cal_source)) {
        return false;
    }

    if (!control_.set_rx_lo_frequency(config.rx_lo_hz)) {
        return false;
    }

    if (!control_.set_tx_lo_frequency(config.tx_lo_hz)) {
        return false;
    }

    if (!control_.set_factory_phase(config.phase_comp)) {
        return false;
    }

    last_config_ = config;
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
    if (!control_.set_tx_attenuation(atten_db)) {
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
    if (!control_.set_tx_cal_source(source)) {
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

bool DfOneHost::configure_adf4002()
{
    if (!initialized_) {
        log(LogLevel::Error, "device is not initialized");
        return false;
    }
    return control_.configure_adf4002();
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
    return true;
}

bool DfOneHost::set_tx_lo_frequency(std::uint64_t tx_lo_hz)
{
    if (!initialized_) {
        log(LogLevel::Error, "device is not initialized");
        return false;
    }
    if (!control_.set_tx_lo_frequency(tx_lo_hz)) {
        return false;
    }
    last_config_.tx_lo_hz = tx_lo_hz;
    return true;
}

bool DfOneHost::tune_lo_frequency(std::uint64_t lo_hz)
{
    if (!initialized_) {
        log(LogLevel::Error, "device is not initialized");
        return false;
    }

    if (!control_.set_calibration_rx_lo_frequency(lo_hz)) {
        return false;
    }

    last_config_.rx_lo_hz = lo_hz;
    last_config_.tx_lo_hz = lo_hz;
    return true;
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

bool DfOneHost::run_calibration_once(const CaptureRequest &request)
{
    if (!initialized_) {
        log(LogLevel::Error, "device is not initialized");
        return false;
    }

    work_mode_ = WorkMode::kCalibration;

    if (!control_.set_calibration_rx_lo_frequency(last_config_.rx_lo_hz)) {
        return false;
    }
    std::this_thread::sleep_for(kCalibrationLoSettleDelay);

    const std::uint32_t atten_db = calibration_tx_atten_db(last_config_.rx_lo_hz);
    if (!control_.set_tx_attenuation(atten_db)) {
        return false;
    }
    last_config_.tx_atten_db = atten_db;

    IqCapture internal_capture;
    if (!control_.request_internal_uncalibrated_iq(internal_capture, request.sample_count)) {
        return false;
    }

    IqCapture external_capture;
    if (!control_.request_external_uncalibrated_iq(external_capture, request.sample_count)) {
        return false;
    }

    CalibrationEntry entry{};
    entry.key.sample_rate_hz = last_config_.sample_rate_hz;
    entry.key.rx_lo_hz = last_config_.rx_lo_hz;

    if (!compute_relative_phase_counts(internal_capture.payload, entry.internal_phase)) {
        return false;
    }
    if (!compute_relative_phase_counts(external_capture.payload, entry.external_phase)) {
        return false;
    }
    entry.switch_phase_delta = subtract_phase_counts(entry.external_phase, entry.internal_phase);
    last_calibration_ = entry;
    upsert_calibration_entry(calibration_table_, entry);
    last_capture_snapshot_.internal_iq = internal_capture.payload;
    last_capture_snapshot_.external_iq = external_capture.payload;
    last_capture_snapshot_.synchronized_iq.clear();
    last_capture_snapshot_.uncorrected_iq.clear();
    last_capture_snapshot_.synchronized_phase = {};

    if (!request.output_path.empty()) {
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

    CalibrationKey key{};
    key.sample_rate_hz = last_config_.sample_rate_hz;
    key.rx_lo_hz = last_config_.rx_lo_hz;

    CalibrationEntry matched{};
    const auto &phase = find_calibration_entry(key, matched)
                            ? matched.switch_phase_delta
                            : last_config_.phase_comp;
    if (!control_.set_factory_phase(phase)) {
        return false;
    }

    IqCapture capture;
    if (!control_.request_synchronized_iq(capture, request.sample_count)) {
        return false;
    }

    const auto output_payload = limit_capture_payload(capture.payload, request);
    last_capture_snapshot_.synchronized_iq = capture.payload;
    (void)compute_relative_phase_counts(capture.payload, last_capture_snapshot_.synchronized_phase);
    if (!request.output_path.empty() && !write_binary_file(request.output_path, output_payload)) {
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
    if (!control_.request_uncorrected_iq(capture, request.sample_count)) {
        return false;
    }

    const auto output_payload = limit_capture_payload(capture.payload, request);
    last_capture_snapshot_.uncorrected_iq = capture.payload;
    if (!request.output_path.empty() &&
        !write_binary_file(add_suffix_before_extension(request.output_path, "_uncorrected"),
                           output_payload)) {
        return false;
    }

    return true;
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

bool DfOneHost::find_calibration_entry(const CalibrationKey &key, CalibrationEntry &entry) const
{
    const CalibrationEntry *best = nullptr;
    std::uint64_t best_delta = std::numeric_limits<std::uint64_t>::max();

    for (const auto &candidate : calibration_table_) {
        if (candidate.key.sample_rate_hz != key.sample_rate_hz) {
            continue;
        }
        const std::uint64_t delta = freq_delta_hz(candidate.key.rx_lo_hz, key.rx_lo_hz);
        if (!best || delta < best_delta) {
            best = &candidate;
            best_delta = delta;
        }
    }

    if (last_calibration_.key.sample_rate_hz == key.sample_rate_hz) {
        const std::uint64_t delta = freq_delta_hz(last_calibration_.key.rx_lo_hz, key.rx_lo_hz);
        if (!best || delta < best_delta) {
            best = &last_calibration_;
            best_delta = delta;
        }
    }

    if (best) {
        entry = *best;
        std::ostringstream oss;
        oss << "using calibration sample_rate_hz=" << best->key.sample_rate_hz
            << " rx_lo_hz=" << best->key.rx_lo_hz
            << " for requested rx_lo_hz=" << key.rx_lo_hz
            << " delta_hz=" << best_delta;
        log(LogLevel::Info, oss.str());
        return true;
    }

    if (same_calibration_key(last_calibration_, key)) {
        entry = last_calibration_;
        return true;
    }

    return false;
}

std::size_t DfOneHost::calibration_entry_count() const
{
    return calibration_table_.size();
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
