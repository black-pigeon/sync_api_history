#include "dfone/internal/doa_processing.hpp"

#include <algorithm>
#include <cmath>
#include <complex>
#include <limits>

namespace dfone {
namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kSpeedOfLight = 299792458.0;
constexpr double kPowerFloor = 1.0e-24;

double deg_to_rad(double deg)
{
    return deg * kPi / 180.0;
}

void remove_channel_dc(std::vector<std::complex<double>> &samples)
{
    if (samples.empty()) {
        return;
    }

    std::complex<double> mean{};
    for (const auto &sample : samples) {
        mean += sample;
    }
    mean /= static_cast<double>(samples.size());
    for (auto &sample : samples) {
        sample -= mean;
    }
}

void normalize_channel_rms(std::vector<std::complex<double>> &samples)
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

    if (!iq.valid) {
        result.error = "synchronized IQ is not available";
        return result;
    }
    if (config.center_freq_hz <= 0.0) {
        result.error = "center frequency must be positive";
        return result;
    }
    if (config.element_spacing_m <= 0.0) {
        result.error = "element spacing must be positive";
        return result;
    }
    if (config.angle_step_deg <= 0.0 || config.angle_max_deg <= config.angle_min_deg) {
        result.error = "invalid angle sweep";
        return result;
    }

    const std::size_t available_channel_count = std::min<std::size_t>(iq.i.size(), iq.q.size());
    std::vector<std::size_t> selected_channels;
    selected_channels.reserve(available_channel_count);
    for (std::size_t ch = 0; ch < available_channel_count; ++ch) {
        const bool enabled =
            ch < config.enabled_channels.size() ? config.enabled_channels[ch] : true;
        if (enabled) {
            selected_channels.push_back(ch);
        }
    }

    const std::size_t channel_count = selected_channels.size();
    if (channel_count < 2) {
        result.error = "at least two IQ channels are required";
        return result;
    }

    std::size_t frames = std::numeric_limits<std::size_t>::max();
    for (const std::size_t ch : selected_channels) {
        frames = std::min({frames, iq.i[ch].size(), iq.q[ch].size()});
    }
    if (frames == std::numeric_limits<std::size_t>::max()) {
        frames = 0;
    }
    if (config.start_sample >= frames) {
        result.error = "DOA start sample is outside the IQ capture";
        return result;
    }

    const std::size_t available = frames - config.start_sample;
    const std::size_t sample_count = config.sample_count == 0
                                         ? available
                                         : std::min(config.sample_count, available);
    if (sample_count < 2) {
        result.error = "not enough IQ samples for DOA";
        return result;
    }

    std::vector<std::vector<std::complex<double>>> samples(
        channel_count, std::vector<std::complex<double>>(sample_count));
    for (std::size_t out_ch = 0; out_ch < channel_count; ++out_ch) {
        const std::size_t src_ch = selected_channels[out_ch];
        for (std::size_t n = 0; n < sample_count; ++n) {
            const std::size_t idx = config.start_sample + n;
            samples[out_ch][n] = std::complex<double>(iq.i[src_ch][idx], iq.q[src_ch][idx]);
        }
        if (config.remove_dc) {
            remove_channel_dc(samples[out_ch]);
        }
        if (config.normalize_channels) {
            normalize_channel_rms(samples[out_ch]);
        }
    }

    const double wavelength = kSpeedOfLight / config.center_freq_hz;
    const double spacing_wavelengths = config.element_spacing_m / wavelength;
    const double circular_radius_m =
        config.element_spacing_m / (2.0 * std::sin(kPi / static_cast<double>(kIqChannelCount)));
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
        const double phase_step = 2.0 * kPi * spacing_wavelengths * std::sin(theta);
        const double wave_number = 2.0 * kPi / wavelength;

        double beam_power = 0.0;
        for (std::size_t n = 0; n < sample_count; ++n) {
            std::complex<double> y{};
            for (std::size_t out_ch = 0; out_ch < channel_count; ++out_ch) {
                double phase = 0.0;
                if (config.algorithm == DoaAlgorithm::kConventionalCircular) {
                    const std::size_t src_ch = selected_channels[out_ch];
                    const double element_angle =
                        2.0 * kPi * static_cast<double>(src_ch) /
                        static_cast<double>(kIqChannelCount);
                    phase = wave_number * circular_radius_m *
                            std::cos(theta - element_angle);
                } else {
                    phase = phase_step * static_cast<double>(out_ch);
                }
                const std::complex<double> steering(std::cos(phase), std::sin(phase));
                y += std::conj(steering) * samples[out_ch][n];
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

}  // namespace

DoaResult estimate_doa(const IqAnalysis &iq, const DoaConfig &config)
{
    switch (config.algorithm) {
    case DoaAlgorithm::kConventional:
    case DoaAlgorithm::kConventionalCircular:
        return estimate_conventional_doa(iq, config);
    }

    DoaResult result;
    result.error = "unsupported DOA algorithm";
    return result;
}

}  // namespace dfone
