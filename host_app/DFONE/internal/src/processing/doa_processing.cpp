#include "dfone/internal/doa_processing.hpp"

#include <algorithm>
#include <cmath>
#include <complex>
#include <limits>
#include <vector>

namespace dfone {
namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kSpeedOfLight = 299792458.0;
constexpr double kPowerFloor = 1.0e-24;
constexpr int kMusicPowerIterations = 100;
constexpr double kVectorNormFloor = 1.0e-18;

using Complex = std::complex<double>;
using ComplexVector = std::vector<Complex>;
using ComplexMatrix = std::vector<ComplexVector>;

double deg_to_rad(double deg)
{
    return deg * kPi / 180.0;
}

void remove_channel_dc(ComplexVector &samples)
{
    if (samples.empty()) {
        return;
    }

    Complex mean{};
    for (const auto &sample : samples) {
        mean += sample;
    }
    mean /= static_cast<double>(samples.size());
    for (auto &sample : samples) {
        sample -= mean;
    }
}

void normalize_channel_rms(ComplexVector &samples)
{
    if (samples.empty()) {
        return;
    }

    double power = 0.0;
    for (const auto &sample : samples) {
        power += std::norm(sample);
    }
    const double rms = std::sqrt(power / static_cast<double>(samples.size()));
    if (rms <= 1.0e-12) {
        return;
    }
    for (auto &sample : samples) {
        sample /= rms;
    }
}

Complex dot_conj(const ComplexVector &lhs, const ComplexVector &rhs)
{
    Complex value{};
    const std::size_t count = std::min(lhs.size(), rhs.size());
    for (std::size_t i = 0; i < count; ++i) {
        value += std::conj(lhs[i]) * rhs[i];
    }
    return value;
}

double vector_norm(const ComplexVector &v)
{
    double power = 0.0;
    for (const auto &value : v) {
        power += std::norm(value);
    }
    return std::sqrt(power);
}

bool normalize_vector(ComplexVector &v)
{
    const double norm = vector_norm(v);
    if (norm <= kVectorNormFloor) {
        return false;
    }
    for (auto &value : v) {
        value /= norm;
    }
    return true;
}

void orthogonalize_against(ComplexVector &v, const std::vector<ComplexVector> &basis)
{
    for (const auto &u : basis) {
        const Complex projection = dot_conj(u, v);
        for (std::size_t i = 0; i < v.size(); ++i) {
            v[i] -= projection * u[i];
        }
    }
}

ComplexVector mat_vec(const ComplexMatrix &m, const ComplexVector &v)
{
    ComplexVector out(m.size());
    for (std::size_t row = 0; row < m.size(); ++row) {
        Complex sum{};
        for (std::size_t col = 0; col < v.size(); ++col) {
            sum += m[row][col] * v[col];
        }
        out[row] = sum;
    }
    return out;
}

ComplexVector make_initial_music_vector(std::size_t size, std::size_t index)
{
    ComplexVector v(size);
    for (std::size_t i = 0; i < size; ++i) {
        const double phase = 0.37 * static_cast<double>((i + 1) * (index + 1));
        v[i] = Complex(std::cos(phase), std::sin(phase));
    }
    return v;
}

std::vector<ComplexVector> estimate_signal_subspace(const ComplexMatrix &covariance,
                                                    std::size_t signal_count)
{
    std::vector<ComplexVector> basis;
    const std::size_t channel_count = covariance.size();
    signal_count = std::min(signal_count, channel_count > 0 ? channel_count - 1 : 0);
    basis.reserve(signal_count);

    for (std::size_t signal = 0; signal < signal_count; ++signal) {
        ComplexVector v = make_initial_music_vector(channel_count, signal);
        orthogonalize_against(v, basis);
        if (!normalize_vector(v)) {
            break;
        }

        for (int iter = 0; iter < kMusicPowerIterations; ++iter) {
            ComplexVector next = mat_vec(covariance, v);
            orthogonalize_against(next, basis);
            if (!normalize_vector(next)) {
                break;
            }
            v = std::move(next);
        }

        orthogonalize_against(v, basis);
        if (!normalize_vector(v)) {
            break;
        }
        basis.push_back(std::move(v));
    }

    return basis;
}

struct DoaPreparedInput {
    std::vector<std::size_t> selected_channels;
    ComplexMatrix samples;
    std::size_t sample_count = 0;
};

bool prepare_doa_input(const IqAnalysis &iq,
                       const DoaConfig &config,
                       DoaPreparedInput &prepared,
                       DoaResult &result)
{
    if (!iq.valid) {
        result.error = "synchronized IQ is not available";
        return false;
    }

    const std::size_t available_channel_count = std::min<std::size_t>(iq.i.size(), iq.q.size());
    prepared.selected_channels.reserve(available_channel_count);
    for (std::size_t ch = 0; ch < available_channel_count; ++ch) {
        const bool enabled =
            ch < config.enabled_channels.size() ? config.enabled_channels[ch] : true;
        if (enabled) {
            prepared.selected_channels.push_back(ch);
        }
    }

    const std::size_t channel_count = prepared.selected_channels.size();
    if (channel_count < 2) {
        result.error = "at least two IQ channels are required";
        return false;
    }

    std::size_t frames = std::numeric_limits<std::size_t>::max();
    for (const std::size_t ch : prepared.selected_channels) {
        frames = std::min({frames, iq.i[ch].size(), iq.q[ch].size()});
    }
    if (frames == std::numeric_limits<std::size_t>::max()) {
        frames = 0;
    }
    if (config.start_sample >= frames) {
        result.error = "DOA start sample is outside the IQ capture";
        return false;
    }

    const std::size_t available = frames - config.start_sample;
    prepared.sample_count = config.sample_count == 0
                                ? available
                                : std::min(config.sample_count, available);
    if (prepared.sample_count < 2) {
        result.error = "not enough IQ samples for DOA";
        return false;
    }

    prepared.samples.assign(channel_count, ComplexVector(prepared.sample_count));
    for (std::size_t out_ch = 0; out_ch < channel_count; ++out_ch) {
        const std::size_t src_ch = prepared.selected_channels[out_ch];
        for (std::size_t n = 0; n < prepared.sample_count; ++n) {
            const std::size_t idx = config.start_sample + n;
            prepared.samples[out_ch][n] = Complex(iq.i[src_ch][idx], iq.q[src_ch][idx]);
        }
        if (config.remove_dc) {
            remove_channel_dc(prepared.samples[out_ch]);
        }
        if (config.normalize_channels) {
            normalize_channel_rms(prepared.samples[out_ch]);
        }
    }

    return true;
}

Complex steering_ula(double spacing_wavelengths, std::size_t channel, double theta)
{
    const double phase = 2.0 * kPi * spacing_wavelengths *
                         std::sin(theta) * static_cast<double>(channel);
    return Complex(std::cos(phase), std::sin(phase));
}

Complex steering_uca(double wavelength,
                     double radius_m,
                     std::size_t src_channel,
                     double theta)
{
    const double element_angle =
        2.0 * kPi * static_cast<double>(src_channel) /
        static_cast<double>(kIqChannelCount);
    const double phase = (2.0 * kPi / wavelength) * radius_m *
                         std::cos(theta - element_angle);
    return Complex(std::cos(phase), std::sin(phase));
}

void find_peaks(DoaResult &result, std::size_t peak_count)
{
    struct PeakCandidate {
        std::size_t index = 0;
        double value_db = 0.0;
    };

    std::vector<PeakCandidate> candidates;
    const auto &spectrum = result.spectrum_db;
    if (spectrum.empty()) {
        return;
    }

    if (spectrum.size() == 1) {
        result.peaks.push_back({result.angles_deg[0], spectrum[0]});
        return;
    }

    for (std::size_t i = 1; i + 1 < spectrum.size(); ++i) {
        if (spectrum[i] >= spectrum[i - 1] && spectrum[i] >= spectrum[i + 1]) {
            candidates.push_back({i, spectrum[i]});
        }
    }
    if (spectrum.front() >= spectrum[1]) {
        candidates.push_back({0, spectrum.front()});
    }
    if (spectrum.back() >= spectrum[spectrum.size() - 2]) {
        candidates.push_back({spectrum.size() - 1, spectrum.back()});
    }

    std::sort(candidates.begin(), candidates.end(), [](const PeakCandidate &lhs,
                                                       const PeakCandidate &rhs) {
        return lhs.value_db > rhs.value_db;
    });

    result.peaks.clear();
    const double min_separation_deg = std::max(1.0, std::abs(result.angles_deg[1] - result.angles_deg[0]));
    for (const auto &candidate : candidates) {
        const double angle = result.angles_deg[candidate.index];
        bool separated = true;
        for (const auto &peak : result.peaks) {
            if (std::abs(peak.angle_deg - angle) < min_separation_deg) {
                separated = false;
                break;
            }
        }
        if (!separated) {
            continue;
        }
        result.peaks.push_back({angle, candidate.value_db});
        if (result.peaks.size() >= peak_count) {
            break;
        }
    }
}

DoaResult estimate_conventional_doa(const IqAnalysis &iq, const DoaConfig &config)
{
    DoaResult result;
    result.algorithm = config.algorithm;
    result.center_freq_hz = config.center_freq_hz;
    result.element_spacing_m = config.element_spacing_m;
    result.array_radius_m = config.array_radius_m;

    if (config.center_freq_hz <= 0.0) {
        result.error = "center frequency must be positive";
        return result;
    }
    if (config.algorithm == DoaAlgorithm::kConventional && config.element_spacing_m <= 0.0) {
        result.error = "element spacing must be positive";
        return result;
    }
    if (config.algorithm == DoaAlgorithm::kConventionalCircular && config.array_radius_m <= 0.0) {
        result.error = "array radius must be positive";
        return result;
    }
    if (config.angle_step_deg <= 0.0 || config.angle_max_deg <= config.angle_min_deg) {
        result.error = "invalid angle sweep";
        return result;
    }

    DoaPreparedInput prepared;
    if (!prepare_doa_input(iq, config, prepared, result)) {
        return result;
    }
    const std::size_t channel_count = prepared.selected_channels.size();
    const std::size_t sample_count = prepared.sample_count;

    const double wavelength = kSpeedOfLight / config.center_freq_hz;
    const double adjacent_spacing_m =
        config.algorithm == DoaAlgorithm::kConventionalCircular
            ? 2.0 * config.array_radius_m *
                  std::sin(kPi / static_cast<double>(kIqChannelCount))
            : config.element_spacing_m;
    const double spacing_wavelengths = adjacent_spacing_m / wavelength;
    const double circular_radius_m = config.array_radius_m;
    result.element_spacing_m = adjacent_spacing_m;
    result.spacing_wavelengths = spacing_wavelengths;
    result.channel_count = channel_count;
    result.sample_count = sample_count;
    if (spacing_wavelengths > 0.5) {
        result.warning = "element spacing is greater than half wavelength; spatial aliasing may occur";
    }

    std::vector<double> power;
    for (double angle = config.angle_min_deg;
         angle <= config.angle_max_deg + config.angle_step_deg * 0.5;
         angle += config.angle_step_deg) {
        const double theta = deg_to_rad(angle);
        double beam_power = 0.0;
        for (std::size_t n = 0; n < sample_count; ++n) {
            Complex y{};
            for (std::size_t out_ch = 0; out_ch < channel_count; ++out_ch) {
                const Complex steering =
                    config.algorithm == DoaAlgorithm::kConventionalCircular
                        ? steering_uca(wavelength,
                                       circular_radius_m,
                                       prepared.selected_channels[out_ch],
                                       theta)
                        : steering_ula(spacing_wavelengths, out_ch, theta);
                y += std::conj(steering) * prepared.samples[out_ch][n];
            }
            y /= static_cast<double>(channel_count);
            beam_power += std::norm(y);
        }
        beam_power /= static_cast<double>(sample_count);
        result.angles_deg.push_back(angle);
        power.push_back(std::max(beam_power, kPowerFloor));
    }

    const double max_power = *std::max_element(power.begin(), power.end());
    result.spectrum_db.reserve(power.size());
    for (const double value : power) {
        result.spectrum_db.push_back(10.0 * std::log10(value / max_power));
    }

    find_peaks(result, std::max<std::size_t>(1, config.peak_count));
    result.valid = true;
    return result;
}

DoaResult estimate_music_circular_doa(const IqAnalysis &iq, const DoaConfig &config)
{
    DoaResult result;
    result.algorithm = config.algorithm;
    result.center_freq_hz = config.center_freq_hz;
    result.element_spacing_m = config.element_spacing_m;
    result.array_radius_m = config.array_radius_m;

    if (config.center_freq_hz <= 0.0) {
        result.error = "center frequency must be positive";
        return result;
    }
    if (config.array_radius_m <= 0.0) {
        result.error = "array radius must be positive";
        return result;
    }
    if (config.angle_step_deg <= 0.0 || config.angle_max_deg <= config.angle_min_deg) {
        result.error = "invalid angle sweep";
        return result;
    }

    DoaPreparedInput prepared;
    if (!prepare_doa_input(iq, config, prepared, result)) {
        return result;
    }

    const std::size_t channel_count = prepared.selected_channels.size();
    const std::size_t signal_count =
        std::min(std::max<std::size_t>(1, config.signal_count), channel_count - 1);
    result.channel_count = channel_count;
    result.sample_count = prepared.sample_count;
    result.signal_count = signal_count;

    const double wavelength = kSpeedOfLight / config.center_freq_hz;
    const double adjacent_spacing_m =
        2.0 * config.array_radius_m *
        std::sin(kPi / static_cast<double>(kIqChannelCount));
    result.element_spacing_m = adjacent_spacing_m;
    result.spacing_wavelengths = adjacent_spacing_m / wavelength;
    if (result.spacing_wavelengths > 0.5) {
        result.warning =
            "adjacent element spacing is greater than half wavelength; spatial aliasing may occur";
    }

    ComplexMatrix covariance(channel_count, ComplexVector(channel_count));
    for (std::size_t row = 0; row < channel_count; ++row) {
        for (std::size_t col = 0; col < channel_count; ++col) {
            Complex sum{};
            for (std::size_t n = 0; n < prepared.sample_count; ++n) {
                sum += prepared.samples[row][n] * std::conj(prepared.samples[col][n]);
            }
            covariance[row][col] = sum / static_cast<double>(prepared.sample_count);
        }
    }

    const auto signal_subspace = estimate_signal_subspace(covariance, signal_count);
    if (signal_subspace.empty()) {
        result.error = "MUSIC signal subspace estimation failed";
        return result;
    }

    std::vector<double> power;
    for (double angle = config.angle_min_deg;
         angle <= config.angle_max_deg + config.angle_step_deg * 0.5;
         angle += config.angle_step_deg) {
        const double theta = deg_to_rad(angle);
        ComplexVector steering(channel_count);
        for (std::size_t out_ch = 0; out_ch < channel_count; ++out_ch) {
            steering[out_ch] = steering_uca(wavelength,
                                           config.array_radius_m,
                                           prepared.selected_channels[out_ch],
                                           theta);
        }

        double denominator = static_cast<double>(channel_count);
        for (const auto &u : signal_subspace) {
            denominator -= std::norm(dot_conj(u, steering));
        }
        denominator = std::max(denominator, kPowerFloor);

        result.angles_deg.push_back(angle);
        power.push_back(1.0 / denominator);
    }

    const double max_power = *std::max_element(power.begin(), power.end());
    result.spectrum_db.reserve(power.size());
    for (const double value : power) {
        result.spectrum_db.push_back(10.0 * std::log10(value / max_power));
    }

    find_peaks(result, std::max<std::size_t>(1, config.peak_count));
    result.valid = true;
    return result;
}

}  // namespace

DoaResult estimate_doa(const IqAnalysis &iq, const DoaConfig &config)
{
    switch (config.algorithm) {
    case DoaAlgorithm::kConventional:
    case DoaAlgorithm::kConventionalCircular:
        return estimate_conventional_doa(iq, config);
    case DoaAlgorithm::kMusicCircular:
        return estimate_music_circular_doa(iq, config);
    }

    DoaResult result;
    result.error = "unsupported DOA algorithm";
    return result;
}

}  // namespace dfone
