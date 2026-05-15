#include "dfone/internal/doa_processing.hpp"

#include <cmath>
#include <cstdio>
#include <string>

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kSpeedOfLight = 299792458.0;

double deg_to_rad(double deg)
{
    return deg * kPi / 180.0;
}

double wrap_angle_error(double actual_deg, double expected_deg)
{
    double error = actual_deg - expected_deg;
    while (error > 180.0) {
        error -= 360.0;
    }
    while (error < -180.0) {
        error += 360.0;
    }
    return std::abs(error);
}

dfone::IqAnalysis make_single_source_uca_iq(double angle_deg,
                                            double center_freq_hz,
                                            double radius_m,
                                            std::size_t frames)
{
    dfone::IqAnalysis iq;
    iq.valid = true;
    iq.frames = frames;
    iq.plot_samples = frames;
    iq.segment_len = frames;
    iq.segments = 1;
    iq.i.assign(dfone::kIqChannelCount, std::vector<float>(frames));
    iq.q.assign(dfone::kIqChannelCount, std::vector<float>(frames));

    const double theta = deg_to_rad(angle_deg);
    const double wavelength = kSpeedOfLight / center_freq_hz;
    const double wave_number = 2.0 * kPi / wavelength;
    constexpr double tone_step = 0.19;

    for (std::size_t ch = 0; ch < dfone::kIqChannelCount; ++ch) {
        const double element_angle =
            2.0 * kPi * static_cast<double>(ch) /
            static_cast<double>(dfone::kIqChannelCount);
        const double spatial_phase = wave_number * radius_m *
                                     std::cos(theta - element_angle);
        for (std::size_t n = 0; n < frames; ++n) {
            const double phase = spatial_phase + tone_step * static_cast<double>(n);
            iq.i[ch][n] = static_cast<float>(std::cos(phase));
            iq.q[ch][n] = static_cast<float>(std::sin(phase));
        }
    }

    return iq;
}

dfone::IqAnalysis make_single_source_custom_iq(
    double angle_deg,
    double center_freq_hz,
    const std::array<double, dfone::kIqChannelCount> &x_m,
    const std::array<double, dfone::kIqChannelCount> &y_m,
    std::size_t frames)
{
    dfone::IqAnalysis iq;
    iq.valid = true;
    iq.frames = frames;
    iq.plot_samples = frames;
    iq.segment_len = frames;
    iq.segments = 1;
    iq.i.assign(dfone::kIqChannelCount, std::vector<float>(frames));
    iq.q.assign(dfone::kIqChannelCount, std::vector<float>(frames));

    const double theta = deg_to_rad(angle_deg);
    const double wavelength = kSpeedOfLight / center_freq_hz;
    const double wave_number = 2.0 * kPi / wavelength;
    constexpr double tone_step = 0.17;

    for (std::size_t ch = 0; ch < dfone::kIqChannelCount; ++ch) {
        const double spatial_phase =
            wave_number * (x_m[ch] * std::cos(theta) + y_m[ch] * std::sin(theta));
        for (std::size_t n = 0; n < frames; ++n) {
            const double phase = spatial_phase + tone_step * static_cast<double>(n);
            iq.i[ch][n] = static_cast<float>(std::cos(phase));
            iq.q[ch][n] = static_cast<float>(std::sin(phase));
        }
    }

    return iq;
}

bool expect_peak_near(dfone::DoaAlgorithm algorithm,
                      const char *algorithm_name,
                      double expected_angle_deg)
{
    constexpr double kCenterFreqHz = 2.4e9;
    constexpr double kRadiusM = 0.065;

    const auto iq = make_single_source_uca_iq(expected_angle_deg,
                                             kCenterFreqHz,
                                             kRadiusM,
                                             4096);

    dfone::DoaConfig config;
    config.algorithm = algorithm;
    config.center_freq_hz = kCenterFreqHz;
    config.array_radius_m = kRadiusM;
    config.angle_min_deg = -180.0;
    config.angle_max_deg = 180.0;
    config.angle_step_deg = 0.25;
    config.sample_count = 4096;
    config.peak_count = 1;
    config.signal_count = 1;
    config.remove_dc = true;
    config.normalize_channels = true;

    const auto result = dfone::estimate_doa(iq, config);
    if (!result.valid || result.peaks.empty()) {
        std::fprintf(stderr,
                     "%s result invalid for %.2f deg: %s\n",
                     algorithm_name,
                     expected_angle_deg,
                     result.error.c_str());
        return false;
    }

    const double peak_angle = result.peaks.front().angle_deg;
    const double error = wrap_angle_error(peak_angle, expected_angle_deg);
    if (error > 1.0) {
        std::fprintf(stderr,
                     "%s peak mismatch: expected %.2f deg, got %.2f deg, error %.2f deg\n",
                     algorithm_name,
                     expected_angle_deg,
                     peak_angle,
                     error);
        return false;
    }
    if (result.confidence.empty() || result.covariance_rank == 0 ||
        result.estimated_snr_db <= 0.0 || result.peak_margin_db <= 0.0) {
        std::fprintf(stderr,
                     "%s diagnostics invalid: confidence='%s' snr=%.2f rank=%zu margin=%.2f\n",
                     algorithm_name,
                     result.confidence.c_str(),
                     result.estimated_snr_db,
                     result.covariance_rank,
                     result.peak_margin_db);
        return false;
    }

    return true;
}

bool expect_custom_peak_near(dfone::DoaAlgorithm algorithm,
                             const char *algorithm_name,
                             double expected_angle_deg)
{
    constexpr double kCenterFreqHz = 2.4e9;
    const std::array<double, dfone::kIqChannelCount> x_m = {
        0.000, 0.043, 0.091, 0.126, 0.071, -0.018, -0.076, -0.111};
    const std::array<double, dfone::kIqChannelCount> y_m = {
        0.000, 0.039, 0.011, -0.047, -0.104, -0.091, -0.032, 0.046};

    const auto iq = make_single_source_custom_iq(expected_angle_deg,
                                                kCenterFreqHz,
                                                x_m,
                                                y_m,
                                                4096);

    dfone::DoaConfig config;
    config.algorithm = algorithm;
    config.center_freq_hz = kCenterFreqHz;
    config.angle_min_deg = -180.0;
    config.angle_max_deg = 180.0;
    config.angle_step_deg = 0.25;
    config.sample_count = 4096;
    config.peak_count = 1;
    config.signal_count = 1;
    config.remove_dc = true;
    config.normalize_channels = true;
    config.custom_x_m = x_m;
    config.custom_y_m = y_m;

    const auto result = dfone::estimate_doa(iq, config);
    if (!result.valid || result.peaks.empty()) {
        std::fprintf(stderr,
                     "%s custom result invalid for %.2f deg: %s\n",
                     algorithm_name,
                     expected_angle_deg,
                     result.error.c_str());
        return false;
    }

    const double peak_angle = result.peaks.front().angle_deg;
    const double error = wrap_angle_error(peak_angle, expected_angle_deg);
    if (error > 1.0) {
        std::fprintf(stderr,
                     "%s custom peak mismatch: expected %.2f deg, got %.2f deg, error %.2f deg\n",
                     algorithm_name,
                     expected_angle_deg,
                     peak_angle,
                     error);
        return false;
    }
    if (result.confidence.empty() || result.covariance_rank == 0 ||
        result.estimated_snr_db <= 0.0 || result.peak_margin_db <= 0.0) {
        std::fprintf(stderr,
                     "%s custom diagnostics invalid: confidence='%s' snr=%.2f rank=%zu margin=%.2f\n",
                     algorithm_name,
                     result.confidence.c_str(),
                     result.estimated_snr_db,
                     result.covariance_rank,
                     result.peak_margin_db);
        return false;
    }

    return true;
}

}  // namespace

int main()
{
    bool ok = true;
    ok = expect_peak_near(dfone::DoaAlgorithm::kMusicCircular, "MUSIC UCA", 35.0) && ok;
    ok = expect_peak_near(dfone::DoaAlgorithm::kMusicCircular, "MUSIC UCA", -70.0) && ok;
    ok = expect_peak_near(dfone::DoaAlgorithm::kCaponCircular, "Capon UCA", 35.0) && ok;
    ok = expect_peak_near(dfone::DoaAlgorithm::kCaponCircular, "Capon UCA", -70.0) && ok;
    ok = expect_custom_peak_near(dfone::DoaAlgorithm::kConventionalCustom,
                                 "Conventional",
                                 52.0) &&
         ok;
    ok = expect_custom_peak_near(dfone::DoaAlgorithm::kMusicCustom, "MUSIC", 52.0) && ok;
    ok = expect_custom_peak_near(dfone::DoaAlgorithm::kCaponCustom, "Capon", 52.0) && ok;
    return ok ? 0 : 1;
}
