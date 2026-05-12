#include "dfone/internal/iq_processing.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>

#include "dfone/internal/log.hpp"

namespace dfone {
namespace {

constexpr double kPhaseScale = 16384.0 / (2.0 * 3.14159265358979323846);
constexpr double kRadToDeg = 180.0 / 3.14159265358979323846;
constexpr std::size_t kRelativePhaseMaxBlocks = 8;
constexpr std::size_t kRelativePhaseMinBlockSamples = 65536;

std::int16_t read_i16_le(const std::uint8_t *p)
{
    const std::uint16_t u = static_cast<std::uint16_t>(p[0]) |
                            static_cast<std::uint16_t>(p[1] << 8U);
    return static_cast<std::int16_t>(u);
}

std::int16_t wrap_phase_counts(std::int32_t v)
{
    while (v > 8191) {
        v -= 16384;
    }
    while (v < -8192) {
        v += 16384;
    }
    return static_cast<std::int16_t>(v);
}

double wrap_degrees(double deg)
{
    while (deg > 180.0) {
        deg -= 360.0;
    }
    while (deg < -180.0) {
        deg += 360.0;
    }
    return deg;
}

bool compute_block_phase_dc_removed(const std::vector<std::uint8_t> &iq_payload,
                                    std::size_t start_frame,
                                    std::size_t end_frame,
                                    std::size_t ch,
                                    std::size_t frame_bytes,
                                    double &out_angle)
{
    constexpr std::size_t kBytesPerSample = sizeof(std::int16_t);
    constexpr std::size_t kIqPerChannel = 2;
    if (ch >= kIqChannelCount || end_frame <= start_frame) {
        return false;
    }

    const std::size_t count = end_frame - start_frame;
    double ref_re_mean = 0.0;
    double ref_im_mean = 0.0;
    double sig_re_mean = 0.0;
    double sig_im_mean = 0.0;
    for (std::size_t n = start_frame; n < end_frame; ++n) {
        const std::size_t frame = n * frame_bytes;
        const std::size_t sig_base = frame + ch * kIqPerChannel * kBytesPerSample;
        ref_re_mean += read_i16_le(&iq_payload[frame + 0]);
        ref_im_mean += read_i16_le(&iq_payload[frame + kBytesPerSample]);
        sig_re_mean += read_i16_le(&iq_payload[sig_base + 0]);
        sig_im_mean += read_i16_le(&iq_payload[sig_base + kBytesPerSample]);
    }

    ref_re_mean /= static_cast<double>(count);
    ref_im_mean /= static_cast<double>(count);
    sig_re_mean /= static_cast<double>(count);
    sig_im_mean /= static_cast<double>(count);

    double sum_re = 0.0;
    double sum_im = 0.0;
    for (std::size_t n = start_frame; n < end_frame; ++n) {
        const std::size_t frame = n * frame_bytes;
        const std::size_t sig_base = frame + ch * kIqPerChannel * kBytesPerSample;
        const double ref_re = static_cast<double>(read_i16_le(&iq_payload[frame + 0])) - ref_re_mean;
        const double ref_im =
            static_cast<double>(read_i16_le(&iq_payload[frame + kBytesPerSample])) - ref_im_mean;
        const double sig_re =
            static_cast<double>(read_i16_le(&iq_payload[sig_base + 0])) - sig_re_mean;
        const double sig_im =
            static_cast<double>(read_i16_le(&iq_payload[sig_base + kBytesPerSample])) - sig_im_mean;

        sum_re += sig_re * ref_re + sig_im * ref_im;
        sum_im += sig_im * ref_re - sig_re * ref_im;
    }

    if (sum_re == 0.0 && sum_im == 0.0) {
        return false;
    }

    out_angle = std::atan2(sum_im, sum_re);
    return true;
}

}  // namespace

bool write_binary_file(const std::string &path, const std::vector<std::uint8_t> &data)
{
    std::ofstream out(path, std::ios::binary);
    if (!out) {
        log(LogLevel::Error, "open output file failed: " + path);
        return false;
    }

    out.write(reinterpret_cast<const char *>(data.data()), static_cast<std::streamsize>(data.size()));
    if (!out) {
        log(LogLevel::Error, "write output file failed: " + path);
        return false;
    }

    return true;
}

bool compute_relative_phase_counts(const std::vector<std::uint8_t> &iq_payload,
                                   std::array<std::int16_t, kPhaseCompCount> &out_phase)
{
    std::array<double, kPhaseCompCount> unused_degrees{};
    return compute_relative_phase(iq_payload, out_phase, unused_degrees);
}

bool compute_relative_phase(const std::vector<std::uint8_t> &iq_payload,
                            std::array<std::int16_t, kPhaseCompCount> &out_counts,
                            std::array<double, kPhaseCompCount> &out_degrees)
{
    constexpr std::size_t kBytesPerSample = sizeof(std::int16_t);
    constexpr std::size_t kIqPerChannel = 2;
    constexpr std::size_t kFrameBytes = kIqChannelCount * kIqPerChannel * kBytesPerSample;

    const std::size_t samples = iq_payload.size() / kFrameBytes;
    if (samples == 0) {
        log(LogLevel::Error, "IQ payload is too small for phase calculation");
        return false;
    }

    const std::size_t blocks_by_size =
        std::max<std::size_t>(1, samples / kRelativePhaseMinBlockSamples);
    const std::size_t blocks = std::min(kRelativePhaseMaxBlocks, blocks_by_size);

    for (std::size_t k = 0; k < kPhaseCompCount; ++k) {
        double phase_re = 0.0;
        double phase_im = 0.0;
        std::size_t valid_blocks = 0;
        const std::size_t ch = k + 1;

        for (std::size_t b = 0; b < blocks; ++b) {
            const std::size_t start = b * samples / blocks;
            const std::size_t end = (b + 1) * samples / blocks;
            double block_angle = 0.0;
            if (!compute_block_phase_dc_removed(iq_payload, start, end, ch, kFrameBytes, block_angle)) {
                continue;
            }
            phase_re += std::cos(block_angle);
            phase_im += std::sin(block_angle);
            ++valid_blocks;
        }

        if (valid_blocks == 0 || (phase_re == 0.0 && phase_im == 0.0)) {
            log(LogLevel::Error, "IQ phase calculation failed: no valid phase blocks");
            return false;
        }

        const double angle = std::atan2(phase_im, phase_re);
        out_counts[k] = wrap_phase_counts(static_cast<std::int32_t>(std::llround(angle * kPhaseScale)));
        out_degrees[k] = wrap_degrees(angle * kRadToDeg);
    }

    return true;
}

std::array<std::int16_t, kPhaseCompCount> subtract_phase_counts(
    const std::array<std::int16_t, kPhaseCompCount> &lhs,
    const std::array<std::int16_t, kPhaseCompCount> &rhs)
{
    std::array<std::int16_t, kPhaseCompCount> out{};
    for (std::size_t i = 0; i < out.size(); ++i) {
        out[i] = wrap_phase_counts(static_cast<std::int32_t>(lhs[i]) -
                                   static_cast<std::int32_t>(rhs[i]));
    }
    return out;
}

std::array<double, kPhaseCompCount> subtract_phase_degrees(
    const std::array<double, kPhaseCompCount> &lhs,
    const std::array<double, kPhaseCompCount> &rhs)
{
    std::array<double, kPhaseCompCount> out{};
    for (std::size_t i = 0; i < out.size(); ++i) {
        out[i] = wrap_degrees(lhs[i] - rhs[i]);
    }
    return out;
}

std::vector<float> extract_iq_plot_series(const std::vector<std::uint8_t> &iq_payload,
                                          std::size_t channel,
                                          bool imag,
                                          std::size_t max_frames)
{
    constexpr std::size_t kBytesPerSample = sizeof(std::int16_t);
    constexpr std::size_t kIqPerChannel = 2;
    constexpr std::size_t kFrameBytes = kIqChannelCount * kIqPerChannel * kBytesPerSample;

    if (channel >= kIqChannelCount || max_frames == 0) {
        return {};
    }

    const std::size_t frames = std::min(iq_payload.size() / kFrameBytes, max_frames);
    std::vector<float> out;
    out.reserve(frames);
    for (std::size_t n = 0; n < frames; ++n) {
        const std::size_t offset = n * kFrameBytes + channel * kIqPerChannel * kBytesPerSample +
                                   (imag ? kBytesPerSample : 0);
        out.push_back(static_cast<float>(read_i16_le(&iq_payload[offset])));
    }
    return out;
}

IqAnalysis build_iq_analysis(const std::vector<std::uint8_t> &iq_payload,
                             std::size_t channel_count,
                             std::size_t segment_len,
                             std::size_t plot_samples)
{
    IqAnalysis out;
    out.segment_len = segment_len;
    if (channel_count == 0 || segment_len == 0) {
        out.error = "invalid channel count or segment length";
        return out;
    }

    constexpr std::size_t kBytesPerSample = sizeof(std::int16_t);
    constexpr std::size_t kIqPerChannel = 2;
    const std::size_t frame_bytes = channel_count * kIqPerChannel * kBytesPerSample;
    const std::size_t frames = iq_payload.size() / frame_bytes;
    if (frames == 0) {
        out.error = "IQ payload is too small";
        return out;
    }

    out.frames = frames;
    out.plot_samples = plot_samples == 0 ? frames : std::min(frames, plot_samples);
    out.i.assign(channel_count, std::vector<float>(frames));
    out.q.assign(channel_count, std::vector<float>(frames));

    for (std::size_t frame = 0; frame < frames; ++frame) {
        const std::size_t base = frame * frame_bytes;
        for (std::size_t ch = 0; ch < channel_count; ++ch) {
            const std::size_t off = base + ch * kIqPerChannel * kBytesPerSample;
            out.i[ch][frame] = static_cast<float>(read_i16_le(&iq_payload[off]));
            out.q[ch][frame] = static_cast<float>(read_i16_le(&iq_payload[off + kBytesPerSample]));
        }
    }

    out.segments = frames / segment_len;
    out.phase_deg.assign(channel_count, std::vector<float>(out.segments));
    if (out.segments > 0) {
        const auto &ref_i = out.i[0];
        const auto &ref_q = out.q[0];
        for (std::size_t seg = 0; seg < out.segments; ++seg) {
            const std::size_t start = seg * segment_len;
            for (std::size_t ch = 0; ch < channel_count; ++ch) {
                double ref_re_mean = 0.0;
                double ref_im_mean = 0.0;
                double sig_re_mean = 0.0;
                double sig_im_mean = 0.0;
                for (std::size_t n = 0; n < segment_len; ++n) {
                    const std::size_t idx = start + n;
                    ref_re_mean += ref_i[idx];
                    ref_im_mean += ref_q[idx];
                    sig_re_mean += out.i[ch][idx];
                    sig_im_mean += out.q[ch][idx];
                }
                ref_re_mean /= static_cast<double>(segment_len);
                ref_im_mean /= static_cast<double>(segment_len);
                sig_re_mean /= static_cast<double>(segment_len);
                sig_im_mean /= static_cast<double>(segment_len);

                double sum_re = 0.0;
                double sum_im = 0.0;
                for (std::size_t n = 0; n < segment_len; ++n) {
                    const std::size_t idx = start + n;
                    const double sig_re = static_cast<double>(out.i[ch][idx]) - sig_re_mean;
                    const double sig_im = static_cast<double>(out.q[ch][idx]) - sig_im_mean;
                    const double ref_re = static_cast<double>(ref_i[idx]) - ref_re_mean;
                    const double ref_im = static_cast<double>(ref_q[idx]) - ref_im_mean;
                    sum_re += sig_re * ref_re + sig_im * ref_im;
                    sum_im += sig_im * ref_re - sig_re * ref_im;
                }
                out.phase_deg[ch][seg] = static_cast<float>(wrap_degrees(std::atan2(sum_im, sum_re) * kRadToDeg));
            }
        }
    }

    if (channel_count >= kPhaseCompCount + 1) {
        (void)compute_relative_phase(iq_payload, out.phase_counts, out.phase_degrees);
    }
    out.valid = true;
    return out;
}

}  // namespace dfone
