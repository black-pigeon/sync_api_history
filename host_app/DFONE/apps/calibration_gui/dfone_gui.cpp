#define GLFW_INCLUDE_NONE
#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include "imgui.h"

#include "dfone/internal/doa_processing.hpp"
#include "dfone/internal/dfone_host.hpp"
#include "dfone/internal/iq_processing.hpp"

#include "dfone_gui_common.hpp"

#include <array>
#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <filesystem>
#include <fstream>
#include <limits>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

using namespace dfone_gui;

namespace {

constexpr std::uint32_t kCompensationTxAttenMinDb = 0;
constexpr std::uint32_t kCompensationTxAttenMaxDb = 60;
constexpr std::uint32_t kCompensationIqLowPeak = 900;
constexpr std::uint32_t kCompensationIqTargetPeak = 1024;
constexpr std::uint32_t kCompensationIqToleratedPeak = 1150;
constexpr int kCompensationTxAttenMaxStepDb = 12;
constexpr int kCompensationTxAttenMaxIterations = 6;

enum class MainView {
    kFactoryCalibration,
    kCompensationVerification,
    kIqAnalysis,
    kDoa,
};

std::int16_t read_i16_le_local(const std::uint8_t *p)
{
    const std::uint16_t u = static_cast<std::uint16_t>(p[0]) |
                            static_cast<std::uint16_t>(p[1] << 8U);
    return static_cast<std::int16_t>(u);
}

std::uint32_t max_abs_iq_sample_local(const std::vector<std::uint8_t> &payload)
{
    std::uint32_t peak = 0;
    const std::size_t samples = payload.size() / sizeof(std::int16_t);
    for (std::size_t i = 0; i < samples; ++i) {
        const auto v = static_cast<int>(
            read_i16_le_local(payload.data() + i * sizeof(std::int16_t)));
        peak = std::max(peak, static_cast<std::uint32_t>(std::abs(v)));
    }
    return peak;
}

std::uint32_t clamp_compensation_tx_atten_db(std::uint32_t atten_db)
{
    return std::max(kCompensationTxAttenMinDb,
                    std::min(kCompensationTxAttenMaxDb, atten_db));
}

std::uint32_t adjust_compensation_tx_atten_for_peak(std::uint32_t atten_db,
                                                    std::uint32_t peak)
{
    if (peak == 0) {
        return kCompensationTxAttenMinDb;
    }

    const double ratio = static_cast<double>(peak) /
                         static_cast<double>(kCompensationIqTargetPeak);
    int delta_db = static_cast<int>(std::lround(20.0 * std::log10(ratio)));
    delta_db = std::max(-kCompensationTxAttenMaxStepDb,
                        std::min(kCompensationTxAttenMaxStepDb, delta_db));
    if (delta_db == 0) {
        delta_db = peak > kCompensationIqTargetPeak ? 1 : -1;
    }

    const int next = static_cast<int>(atten_db) + delta_db;
    return clamp_compensation_tx_atten_db(
        static_cast<std::uint32_t>(std::max(0, next)));
}

bool sleep_with_doa_cancel(GuiRuntime &runtime, int interval_ms)
{
    const int total_ms = std::max(0, interval_ms);
    int elapsed_ms = 0;
    while (elapsed_ms < total_ms) {
        {
            std::lock_guard<std::mutex> lock(runtime.mutex);
            if (runtime.doa_continuous_cancel) {
                return false;
            }
        }
        const int step_ms = std::min(50, total_ms - elapsed_ms);
        std::this_thread::sleep_for(std::chrono::milliseconds(step_ms));
        elapsed_ms += step_ms;
    }
    return true;
}

bool sleep_with_capture_cancel(GuiRuntime &runtime, int interval_ms)
{
    const int total_ms = std::max(0, interval_ms);
    int elapsed_ms = 0;
    while (elapsed_ms < total_ms) {
        {
            std::lock_guard<std::mutex> lock(runtime.mutex);
            if (runtime.capture_continuous_cancel) {
                return false;
            }
        }
        const int step_ms = std::min(50, total_ms - elapsed_ms);
        std::this_thread::sleep_for(std::chrono::milliseconds(step_ms));
        elapsed_ms += step_ms;
    }
    return true;
}

bool take_pending_control_update(GuiRuntime &runtime, GuiRuntime::PendingControlUpdate &update)
{
    std::lock_guard<std::mutex> lock(runtime.mutex);
    const auto &pending = runtime.pending_control_update;
    const bool has_update = pending.has_sample_rate_hz || pending.has_rx_gain_db ||
                            pending.has_tx_cal_source || pending.has_ref_clock_source ||
                            pending.has_rx_lo_hz;
    if (has_update) {
        update = pending;
        runtime.pending_control_update = {};
        return true;
    }
    return false;
}

bool apply_pending_control_update(dfone::DfOneHost &host,
                                  GuiRuntime &runtime,
                                  const GuiRuntime::PendingControlUpdate &update,
                                  std::string &error)
{
    if (update.has_ref_clock_source && !host.set_ref_clock_source(update.ref_clock_source)) {
        error = "set reference clock failed";
        return false;
    }
    if (update.has_sample_rate_hz) {
        const auto start = std::chrono::steady_clock::now();
        if (!host.set_sample_rate(update.sample_rate_hz)) {
            error = "set sample rate failed";
            return false;
        }
        const auto elapsed = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - start).count();
        std::lock_guard<std::mutex> lock(runtime.mutex);
        runtime.last_sample_rate_update_ms = elapsed;
        runtime.last_sample_rate_update_hz = update.sample_rate_hz;
        runtime.last_control_timing =
            "sample rate " + std::to_string(update.sample_rate_hz) +
            " Hz took " + std::to_string(elapsed) + " ms";
    }
    if (update.has_rx_gain_db && !host.set_rx_gain(update.rx_gain_db)) {
        error = "set RX gain failed";
        return false;
    }
    if (update.has_tx_cal_source && !host.set_tx_cal_source(update.tx_cal_source)) {
        error = "set TX cal source failed";
        return false;
    }
    if (update.has_rx_lo_hz) {
        const auto start = std::chrono::steady_clock::now();
        if (!host.set_rx_lo_frequency(update.rx_lo_hz)) {
            error = "set RX LO failed";
            return false;
        }
        const auto elapsed = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - start).count();
        std::lock_guard<std::mutex> lock(runtime.mutex);
        runtime.last_rx_lo_update_ms = elapsed;
        runtime.last_rx_lo_update_hz = update.rx_lo_hz;
        runtime.last_control_timing =
            "RX LO " + std::to_string(update.rx_lo_hz) +
            " Hz took " + std::to_string(elapsed) + " ms";
    }
    return true;
}

template <typename Fn>
void start_worker(GuiRuntime &runtime, const char *status, Fn fn)
{
    std::lock_guard<std::mutex> lock(runtime.mutex);
    if (runtime.busy) {
        return;
    }

    if (runtime.worker.joinable()) {
        runtime.worker.join();
    }

    runtime.busy = true;
    runtime.status = status;
    runtime.error.clear();

    runtime.worker = std::thread([&runtime, fn]() mutable {
        std::string local_error;
        bool ok = false;
        try {
            ok = fn(local_error);
        } catch (const std::exception &e) {
            local_error = e.what();
        } catch (...) {
            local_error = "unknown error";
        }

        std::lock_guard<std::mutex> done_lock(runtime.mutex);
        runtime.busy = false;
        runtime.status = ok ? "Ready" : "Failed";
        runtime.error = ok ? std::string{} : local_error;
    });
}

template <typename Fn>
void start_host_worker(GuiRuntime &runtime, const char *status, Fn fn)
{
    start_worker(runtime, status, [&runtime, fn](std::string &error) mutable {
        dfone::DfOneHost *host = nullptr;
        {
            std::lock_guard<std::mutex> lock(runtime.mutex);
            host = runtime.host.get();
        }
        if (!host) {
            error = "not connected";
            return false;
        }
        return fn(*host, error);
    });
}

void start_doa_worker(GuiRuntime &runtime,
                      const std::shared_ptr<const dfone::IqAnalysis> &iq,
                      const dfone::DoaConfig &config)
{
    start_worker(runtime, "Estimating DOA", [&runtime, iq, config](std::string &error) {
        if (!iq || !iq->valid) {
            error = "capture synchronized IQ before running DOA";
            return false;
        }

        auto result = std::make_shared<dfone::DoaResult>(dfone::estimate_doa(*iq, config));
        if (!result->valid) {
            error = result->error.empty() ? "DOA estimation failed" : result->error;
            return false;
        }

        std::lock_guard<std::mutex> lock(runtime.mutex);
        runtime.doa_result = std::move(result);
        runtime.doa_analysis = iq;
        return true;
    });
}

void start_continuous_doa_worker(GuiRuntime &runtime, const GuiModel &snapshot)
{
    start_worker(runtime, "Continuous DOA", [snapshot, &runtime](std::string &error) {
        dfone::DfOneHost *host = nullptr;
        {
            std::lock_guard<std::mutex> lock(runtime.mutex);
            host = runtime.host.get();
            runtime.doa_continuous_running = true;
            runtime.doa_continuous_cancel = false;
            runtime.doa_continuous_iterations = 0;
        }
        if (!host) {
            std::lock_guard<std::mutex> lock(runtime.mutex);
            runtime.doa_continuous_running = false;
            error = "not connected";
            return false;
        }

        dfone::CaptureRequest request = make_capture_request(snapshot);
        request.output_path.clear();

        bool ok = true;
        while (true) {
            {
                std::lock_guard<std::mutex> lock(runtime.mutex);
                if (runtime.doa_continuous_cancel) {
                    break;
                }
            }

            GuiRuntime::PendingControlUpdate pending_update{};
            if (take_pending_control_update(runtime, pending_update) &&
                !apply_pending_control_update(*host, runtime, pending_update, error)) {
                ok = false;
                break;
            }

            if (!host->capture_once(request)) {
                error = "capture failed";
                ok = false;
                break;
            }

            const auto &capture = host->last_capture_snapshot();
            auto normal = std::make_shared<dfone::IqAnalysis>(
                dfone::build_iq_analysis(capture.synchronized_iq,
                                         dfone::kIqChannelCount,
                                         static_cast<std::size_t>(snapshot.segment_len),
                                         static_cast<std::size_t>(snapshot.plot_samples)));
            auto result = std::make_shared<dfone::DoaResult>(
                dfone::estimate_doa(*normal, make_doa_config(snapshot)));
            if (!result->valid) {
                error = result->error.empty() ? "DOA estimation failed" : result->error;
                ok = false;
                break;
            }

            {
                std::lock_guard<std::mutex> lock(runtime.mutex);
                runtime.doa_analysis = std::move(normal);
                runtime.doa_result = std::move(result);
                runtime.calibration_entry_count = host->calibration_entry_count();
                ++runtime.doa_continuous_iterations;
            }

            if (!sleep_with_doa_cancel(runtime, snapshot.doa_continuous_interval_ms)) {
                break;
            }
        }

        {
            std::lock_guard<std::mutex> lock(runtime.mutex);
            runtime.doa_continuous_running = false;
            runtime.doa_continuous_cancel = false;
        }
        return ok;
    });
}

void start_continuous_capture_worker(GuiRuntime &runtime, const GuiModel &snapshot)
{
    start_worker(runtime, "Continuous IQ Capture", [snapshot, &runtime](std::string &error) {
        dfone::DfOneHost *host = nullptr;
        {
            std::lock_guard<std::mutex> lock(runtime.mutex);
            host = runtime.host.get();
            runtime.capture_continuous_running = true;
            runtime.capture_continuous_cancel = false;
            runtime.capture_continuous_iterations = 0;
        }
        if (!host) {
            std::lock_guard<std::mutex> lock(runtime.mutex);
            runtime.capture_continuous_running = false;
            error = "not connected";
            return false;
        }

        dfone::CaptureRequest request = make_capture_request(snapshot);
        request.output_path.clear();

        bool ok = true;
        while (true) {
            {
                std::lock_guard<std::mutex> lock(runtime.mutex);
                if (runtime.capture_continuous_cancel) {
                    break;
                }
            }

            GuiRuntime::PendingControlUpdate pending_update{};
            if (take_pending_control_update(runtime, pending_update) &&
                !apply_pending_control_update(*host, runtime, pending_update, error)) {
                ok = false;
                break;
            }

            if (!host->capture_once(request)) {
                error = "capture failed";
                ok = false;
                break;
            }

            const auto &capture = host->last_capture_snapshot();
            auto normal = std::make_shared<dfone::IqAnalysis>(
                dfone::build_iq_analysis(capture.synchronized_iq,
                                         dfone::kIqChannelCount,
                                         static_cast<std::size_t>(snapshot.segment_len),
                                         static_cast<std::size_t>(snapshot.plot_samples)));
            {
                std::lock_guard<std::mutex> lock(runtime.mutex);
                runtime.normal_analysis = std::move(normal);
                runtime.calibration_entry_count = host->calibration_entry_count();
                ++runtime.capture_continuous_iterations;
            }

            if (!sleep_with_capture_cancel(runtime, snapshot.capture_continuous_interval_ms)) {
                break;
            }
        }

        {
            std::lock_guard<std::mutex> lock(runtime.mutex);
            runtime.capture_continuous_running = false;
            runtime.capture_continuous_cancel = false;
        }
        return ok;
    });
}

void join_worker_if_idle(GuiRuntime &runtime)
{
    std::lock_guard<std::mutex> lock(runtime.mutex);
    if (!runtime.busy && runtime.worker.joinable()) {
        runtime.worker.join();
    }
}

void shutdown_runtime(GuiRuntime &runtime)
{
    {
        std::lock_guard<std::mutex> lock(runtime.mutex);
        runtime.factory_cal_cancel = true;
        runtime.compensation_verify_cancel = true;
        runtime.capture_continuous_cancel = true;
        runtime.doa_continuous_cancel = true;
    }

    if (runtime.worker.joinable()) {
        runtime.worker.join();
    }

    {
        std::lock_guard<std::mutex> lock(runtime.mutex);
        if (runtime.host) {
            runtime.host->shutdown();
        }
        runtime.host.reset();
        runtime.connected = false;
    }
}

void draw_doa_panel(GuiModel &model, GuiRuntime &runtime)
{
    bool busy = false;
    bool connected = false;
    bool doa_continuous_running = false;
    std::uint64_t doa_continuous_iterations = 0;
    std::shared_ptr<const dfone::IqAnalysis> doa_analysis;
    std::shared_ptr<const dfone::DoaResult> doa_result;
    {
        std::lock_guard<std::mutex> lock(runtime.mutex);
        busy = runtime.busy;
        connected = runtime.connected;
        doa_continuous_running = runtime.doa_continuous_running;
        doa_continuous_iterations = runtime.doa_continuous_iterations;
        doa_analysis = runtime.doa_analysis;
        doa_result = runtime.doa_result;
    }

    model.doa_center_mhz = model.rx_lo_mhz;

    ImGui::BeginChild("doa_scroll", ImVec2(0, 0), false);
    ImGui::Text("DOA Input");
    model.doa_algorithm = std::max(0, std::min(6, model.doa_algorithm));
    const int previous_doa_algorithm = model.doa_algorithm;
    if (ImGui::Combo("Algorithm",
                     &model.doa_algorithm,
                     "Conventional ULA\0Conventional UCA\0MUSIC UCA\0Capon UCA\0"
                     "Conventional Custom\0MUSIC Custom\0Capon Custom\0")) {
        model.doa_algorithm = std::max(0, std::min(6, model.doa_algorithm));
        const bool previous_uses_uca =
            previous_doa_algorithm == 1 || previous_doa_algorithm == 2 ||
            previous_doa_algorithm == 3;
        const bool next_uses_uca =
            model.doa_algorithm == 1 || model.doa_algorithm == 2 ||
            model.doa_algorithm == 3;
        const bool previous_uses_custom = previous_doa_algorithm >= 4;
        const bool next_uses_custom = model.doa_algorithm >= 4;
        if (!previous_uses_uca && next_uses_uca) {
            model.doa_angle_min_deg = -180.0;
            model.doa_angle_max_deg = 180.0;
        } else if (!previous_uses_custom && next_uses_custom) {
            model.doa_angle_min_deg = -180.0;
            model.doa_angle_max_deg = 180.0;
        } else if ((previous_uses_uca || previous_uses_custom) && !next_uses_uca &&
                   !next_uses_custom) {
            model.doa_angle_min_deg = -90.0;
            model.doa_angle_max_deg = 90.0;
        }
    }
    const bool doa_uses_uca =
        model.doa_algorithm == 1 || model.doa_algorithm == 2 || model.doa_algorithm == 3;
    const bool doa_uses_custom = model.doa_algorithm >= 4;
    const bool doa_uses_music = model.doa_algorithm == 2 || model.doa_algorithm == 5;
    ImGui::TextDisabled("Center MHz follows main RX LO: %.6f", model.doa_center_mhz);
    if (doa_uses_uca || doa_uses_custom) {
        ImGui::InputDouble("Array Radius m", &model.doa_array_radius_m, 0.0, 0.0, "%.6f");
    } else {
        ImGui::InputDouble("Element Spacing m",
                           &model.doa_element_spacing_m,
                           0.0,
                           0.0,
                           "%.6f");
    }
    if (doa_uses_custom) {
        if (ImGui::SmallButton("Reset Custom From Radius")) {
            for (std::size_t ch = 0; ch < dfone::kIqChannelCount; ++ch) {
                const double element_angle =
                    2.0 * 3.14159265358979323846 * static_cast<double>(ch) /
                    static_cast<double>(dfone::kIqChannelCount);
                model.doa_custom_x_m[ch] = model.doa_array_radius_m * std::cos(element_angle);
                model.doa_custom_y_m[ch] = model.doa_array_radius_m * std::sin(element_angle);
            }
        }
        ImGui::Text("Custom Coordinates m");
        for (std::size_t ch = 0; ch < dfone::kIqChannelCount; ++ch) {
            ImGui::PushID(static_cast<int>(ch));
            ImGui::Text("CH%zu", ch);
            ImGui::SameLine();
            ImGui::SetNextItemWidth(120.0f);
            ImGui::InputDouble("X", &model.doa_custom_x_m[ch], 0.0, 0.0, "%.6f");
            ImGui::SameLine();
            ImGui::SetNextItemWidth(120.0f);
            ImGui::InputDouble("Y", &model.doa_custom_y_m[ch], 0.0, 0.0, "%.6f");
            ImGui::PopID();
        }
    }
    ImGui::InputDouble("Angle Min deg", &model.doa_angle_min_deg, 0.0, 0.0, "%.3f");
    ImGui::InputDouble("Angle Max deg", &model.doa_angle_max_deg, 0.0, 0.0, "%.3f");
    ImGui::InputDouble("Angle Step deg", &model.doa_angle_step_deg, 0.0, 0.0, "%.3f");
    ImGui::InputInt("Start Sample", &model.doa_start_sample);
    ImGui::InputInt("DOA Samples", &model.doa_sample_count);
    ImGui::InputInt("Peak Count", &model.doa_peak_count);
    if (doa_uses_music) {
        ImGui::InputInt("Signal Count", &model.doa_signal_count);
    }
    ImGui::InputInt("Continuous Interval ms", &model.doa_continuous_interval_ms);
    ImGui::Checkbox("Remove DC", &model.doa_remove_dc);
    ImGui::SameLine();
    ImGui::Checkbox("Normalize Channels", &model.doa_normalize_channels);
    ImGui::Text("DOA Channels");
    for (std::size_t ch = 0; ch < dfone::kIqChannelCount; ++ch) {
        ImGui::PushID(static_cast<int>(ch));
        ImGui::Checkbox(("CH" + std::to_string(ch)).c_str(), &model.doa_enabled_channels[ch]);
        ImGui::PopID();
        if ((ch % 4) != 3 && ch + 1 < dfone::kIqChannelCount) {
            ImGui::SameLine();
        }
    }

    if (model.doa_center_mhz < 0.000001) {
        model.doa_center_mhz = 0.000001;
    }
    if (model.doa_element_spacing_m < 0.000001) {
        model.doa_element_spacing_m = 0.000001;
    }
    if (model.doa_array_radius_m < 0.000001) {
        model.doa_array_radius_m = 0.000001;
    }
    if (model.doa_angle_step_deg < 0.001) {
        model.doa_angle_step_deg = 0.001;
    }
    if (model.doa_angle_max_deg <= model.doa_angle_min_deg) {
        model.doa_angle_max_deg = model.doa_angle_min_deg + model.doa_angle_step_deg;
    }
    model.doa_start_sample = std::max(0, model.doa_start_sample);
    model.doa_sample_count = std::max(0, model.doa_sample_count);
    model.doa_peak_count = std::max(1, std::min(16, model.doa_peak_count));
    model.doa_signal_count = std::max(1, std::min(7, model.doa_signal_count));
    model.doa_continuous_interval_ms = std::max(0, model.doa_continuous_interval_ms);
    int doa_enabled_count = 0;
    for (bool enabled : model.doa_enabled_channels) {
        if (enabled) {
            ++doa_enabled_count;
        }
    }
    if (doa_enabled_count < 2) {
        ImGui::TextColored(ImVec4(1.0f, 0.38f, 0.28f, 1.0f),
                           "Select at least two channels for DOA estimation.");
    }

    double adjacent_spacing_m =
        doa_uses_uca
            ? 2.0 * model.doa_array_radius_m *
                  std::sin(3.14159265358979323846 / static_cast<double>(dfone::kIqChannelCount))
            : model.doa_element_spacing_m;
    if (doa_uses_custom) {
        adjacent_spacing_m = 0.0;
        for (std::size_t i = 0; i < dfone::kIqChannelCount; ++i) {
            if (!model.doa_enabled_channels[i]) {
                continue;
            }
            for (std::size_t j = i + 1; j < dfone::kIqChannelCount; ++j) {
                if (!model.doa_enabled_channels[j]) {
                    continue;
                }
                const double dx = model.doa_custom_x_m[i] - model.doa_custom_x_m[j];
                const double dy = model.doa_custom_y_m[i] - model.doa_custom_y_m[j];
                adjacent_spacing_m = std::max(adjacent_spacing_m, std::sqrt(dx * dx + dy * dy));
            }
        }
    }
    const double spacing_lambda =
        adjacent_spacing_m * model.doa_center_mhz * 1.0e6 / 299792458.0;
    ImGui::TextDisabled("latest corrected IQ: %s",
                        doa_analysis && doa_analysis->valid ? "available" : "not captured");
    ImGui::SameLine();
    ImGui::TextDisabled("%s=%.3f",
                        (doa_uses_uca || doa_uses_custom) ? "adjacent d/lambda" : "d/lambda",
                        spacing_lambda);
    if (spacing_lambda > 0.5) {
        ImGui::TextColored(ImVec4(1.0f, 0.70f, 0.25f, 1.0f),
                           "Element spacing exceeds half wavelength; spatial aliasing may occur.");
    }

    const bool can_run_doa = !busy && doa_enabled_count >= 2;
    const bool can_capture_run_doa = !busy && connected && doa_enabled_count >= 2;
    const dfone::DoaConfig doa_config = make_doa_config(model);
    ImGui::BeginDisabled(!can_run_doa);
    if (ImGui::Button("Run DOA", ImVec2(150, 0))) {
        start_doa_worker(runtime, doa_analysis, doa_config);
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::BeginDisabled(!can_capture_run_doa);
    if (ImGui::Button("Capture + Run DOA", ImVec2(190, 0))) {
        const GuiModel snapshot = model;
        start_worker(runtime, "Capturing IQ for DOA", [snapshot, &runtime](std::string &error) {
            dfone::DfOneHost *host = nullptr;
            {
                std::lock_guard<std::mutex> lock(runtime.mutex);
                host = runtime.host.get();
            }
            if (!host) {
                error = "not connected";
                return false;
            }
            if (!host->capture_once(make_capture_request(snapshot))) {
                error = "capture failed";
                return false;
            }

            const auto &capture = host->last_capture_snapshot();
            auto normal = std::make_shared<dfone::IqAnalysis>(
                dfone::build_iq_analysis(capture.synchronized_iq,
                                         dfone::kIqChannelCount,
                                         static_cast<std::size_t>(snapshot.segment_len),
                                         static_cast<std::size_t>(snapshot.plot_samples)));
            auto result = std::make_shared<dfone::DoaResult>(
                dfone::estimate_doa(*normal, make_doa_config(snapshot)));
            if (!result->valid) {
                error = result->error.empty() ? "DOA estimation failed" : result->error;
                return false;
            }

            std::lock_guard<std::mutex> lock(runtime.mutex);
            runtime.doa_analysis = std::move(normal);
            runtime.doa_result = std::move(result);
            runtime.calibration_entry_count = host->calibration_entry_count();
            return true;
        });
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (doa_continuous_running) {
        if (ImGui::Button("Stop Continuous", ImVec2(170, 0))) {
            std::lock_guard<std::mutex> lock(runtime.mutex);
            runtime.doa_continuous_cancel = true;
        }
    } else {
        ImGui::BeginDisabled(!can_capture_run_doa);
        if (ImGui::Button("Start Continuous", ImVec2(170, 0))) {
            start_continuous_doa_worker(runtime, model);
        }
        ImGui::EndDisabled();
    }
    if (doa_continuous_running) {
        ImGui::TextDisabled("Continuous DOA running, updates=%llu",
                            static_cast<unsigned long long>(doa_continuous_iterations));
    }

    ImGui::Separator();
    ImGui::Text("DOA IQ Waveform");
    if (doa_analysis && doa_analysis->valid) {
        draw_waveform_plot("DOA I waveform", *doa_analysis, false);
    } else {
        ImGui::TextDisabled("Run Capture + DOA or continuous DOA to show the DOA time-domain IQ.");
    }

    ImGui::Separator();
    ImGui::Text("DOA Result");
    if (!doa_result || !doa_result->valid) {
        ImGui::TextDisabled("No DOA result available");
        ImGui::EndChild();
        return;
    }

    ImGui::TextDisabled("channels=%zu samples=%zu center=%.6f MHz d/lambda=%.3f",
                        doa_result->channel_count,
                        doa_result->sample_count,
                        doa_result->center_freq_hz / 1.0e6,
                        doa_result->spacing_wavelengths);
    ImGui::TextDisabled("confidence=%s  SNR=%.1f dB  rank=%zu/%zu  sources=%zu",
                        doa_result->confidence.empty() ? "N/A" : doa_result->confidence.c_str(),
                        doa_result->estimated_snr_db,
                        doa_result->covariance_rank,
                        doa_result->channel_count,
                        doa_result->estimated_source_count);
    ImGui::TextDisabled("peak margin=%.1f dB  peak width=%.2f deg",
                        doa_result->peak_margin_db,
                        doa_result->peak_width_deg);
    if (!doa_result->warning.empty()) {
        ImGui::TextColored(ImVec4(1.0f, 0.70f, 0.25f, 1.0f), "%s", doa_result->warning.c_str());
    }

    if (!doa_result->peaks.empty()) {
        ImGui::Text("Peak DOA: %.2f deg  %.1f dB",
                    doa_result->peaks.front().angle_deg,
                    doa_result->peaks.front().value_db);
        if (ImGui::BeginTable("doa_peaks", 2, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
            ImGui::TableSetupColumn("Angle deg");
            ImGui::TableSetupColumn("Value dB");
            ImGui::TableHeadersRow();
            for (const auto &peak : doa_result->peaks) {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::Text("%.2f", peak.angle_deg);
                ImGui::TableSetColumnIndex(1);
                ImGui::Text("%.1f", peak.value_db);
            }
            ImGui::EndTable();
        }
    }

    draw_doa_spectrum_plot("DOA Spectrum", *doa_result);
    ImGui::EndChild();
}

}  // namespace

int main()
{
    if (!glfwInit()) {
        std::fprintf(stderr, "glfwInit failed\n");
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    GLFWwindow *window = glfwCreateWindow(1280, 820, "DFONE SDR Console", nullptr, nullptr);
    if (!window) {
        std::fprintf(stderr, "glfwCreateWindow failed\n");
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    if (glewInit() != GLEW_OK) {
        std::fprintf(stderr, "glewInit failed\n");
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    apply_style();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    GuiModel model;
    GuiRuntime runtime;
    FilePickerState applied_table_picker;
    MainView main_view = MainView::kFactoryCalibration;
#ifdef DFONE_FACTORY_MAINTENANCE
    GuiMaintenanceWindowState maintenance_window;
    auto_read_board_id_on_startup(model, runtime);
#endif

    while (!glfwWindowShouldClose(window)) {
        join_worker_if_idle(runtime);
        glfwPollEvents();

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        const ImGuiViewport *viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->WorkPos);
        ImGui::SetNextWindowSize(viewport->WorkSize);
        ImGui::Begin("DFONE", nullptr,
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                         ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                         ImGuiWindowFlags_NoBringToFrontOnFocus);

        ImGui::Text("DFONE SDR Console");
        ImGui::Separator();
        draw_status_bar(runtime);
        ImGui::Separator();

        ImGui::Columns(2, "main_columns", false);
        ImGui::SetColumnWidth(0, 540.0f);

        ImGui::BeginChild("connection_panel", ImVec2(0, 0), true);
        ImGui::Text("Connection");
        ImGui::InputText("Device IP", model.device_ip, sizeof(model.device_ip));
        ImGui::InputInt("Command Port", &model.command_port);
        ImGui::InputInt("Data Port", &model.data_port);

        bool busy = false;
        bool connected = false;
        bool capture_continuous_running = false;
        bool doa_continuous_running = false;
        {
            std::lock_guard<std::mutex> lock(runtime.mutex);
            busy = runtime.busy;
            connected = runtime.connected;
            capture_continuous_running = runtime.capture_continuous_running;
            doa_continuous_running = runtime.doa_continuous_running;
        }

        const bool streaming_active = capture_continuous_running || doa_continuous_running;
        const bool can_start_connected_task = connected && !busy && !streaming_active;
        const bool can_start_any_task = !busy && !streaming_active;

        ImGui::BeginDisabled(busy);
        if (ImGui::Button(connected ? "Reconnect" : "Connect", ImVec2(130, 0))) {
            const GuiModel snapshot = model;
            start_worker(runtime, "Connecting", [snapshot, &runtime](std::string &error) {
                auto host = std::make_unique<dfone::DfOneHost>(make_endpoint(snapshot));
                if (!host->initialize()) {
                    error = "connect failed";
                    return false;
                }
                if (!host->apply_stream_config(make_stream_config(snapshot))) {
                    host->shutdown();
                    error = "apply config failed";
                    return false;
                }
                std::lock_guard<std::mutex> lock(runtime.mutex);
                if (runtime.host) {
                    runtime.host->shutdown();
                }
                runtime.host = std::move(host);
                runtime.connected = true;
                runtime.calibration_entry_count = runtime.host->calibration_entry_count();
                return true;
            });
        }
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::BeginDisabled(busy);
        if (ImGui::Button("Disconnect", ImVec2(130, 0))) {
            std::lock_guard<std::mutex> lock(runtime.mutex);
            if (runtime.host) {
                runtime.host->shutdown();
            }
            runtime.host.reset();
            runtime.connected = false;
            runtime.calibration_entry_count = 0;
            runtime.status = "Disconnected";
            runtime.error.clear();
        }
        ImGui::EndDisabled();
#ifdef DFONE_FACTORY_MAINTENANCE
        ImGui::SameLine();
        if (ImGui::Button("Board Maintenance", ImVec2(170, 0))) {
            maintenance_window.open = true;
        }
#endif

        ImGui::Spacing();
        ImGui::Text("RF Configuration");
        if (ImGui::Combo("Reference Clock", &model.ref_clock_source,
                         "Default\0External\0Source 2\0Source 3\0")) {
            model.ref_clock_source = std::max(0, std::min(3, model.ref_clock_source));
            if (streaming_active && connected) {
                std::lock_guard<std::mutex> lock(runtime.mutex);
                runtime.pending_control_update.has_ref_clock_source = true;
                runtime.pending_control_update.ref_clock_source =
                    static_cast<std::uint32_t>(model.ref_clock_source);
            } else if (!busy && connected) {
                const std::uint32_t value = static_cast<std::uint32_t>(model.ref_clock_source);
                start_host_worker(runtime, "Setting reference clock", [value](dfone::DfOneHost &host,
                                                                              std::string &error) {
                    if (!host.set_ref_clock_source(value)) {
                        error = "set reference clock failed";
                        return false;
                    }
                    return true;
                });
            }
        }
        if (input_double_commit("Sample Rate MSPS", &model.sample_rate_msps)) {
            if (model.sample_rate_msps < 0.000001) {
                model.sample_rate_msps = 0.000001;
            }
            if (streaming_active && connected) {
                std::lock_guard<std::mutex> lock(runtime.mutex);
                runtime.pending_control_update.has_sample_rate_hz = true;
                runtime.pending_control_update.sample_rate_hz =
                    static_cast<std::uint32_t>(std::llround(model.sample_rate_msps * 1.0e6));
            } else if (!busy && connected) {
                const std::uint32_t value =
                    static_cast<std::uint32_t>(std::llround(model.sample_rate_msps * 1.0e6));
                start_host_worker(runtime, "Setting sample rate", [value, &runtime](dfone::DfOneHost &host,
                                                                                    std::string &error) {
                    const auto start = std::chrono::steady_clock::now();
                    if (!host.set_sample_rate(value)) {
                        error = "set sample rate failed";
                        return false;
                    }
                    const auto elapsed = std::chrono::duration<double, std::milli>(
                        std::chrono::steady_clock::now() - start).count();
                    std::lock_guard<std::mutex> lock(runtime.mutex);
                    runtime.last_sample_rate_update_ms = elapsed;
                    runtime.last_sample_rate_update_hz = value;
                    runtime.last_control_timing =
                        "sample rate " + std::to_string(value) +
                        " Hz took " + std::to_string(elapsed) + " ms";
                    return true;
                });
            }
        }
        if (input_double_commit("RX LO MHz", &model.rx_lo_mhz)) {
            if (model.rx_lo_mhz < 0.0) {
                model.rx_lo_mhz = 0.0;
            }
            if (streaming_active && connected) {
                std::lock_guard<std::mutex> lock(runtime.mutex);
                runtime.pending_control_update.has_rx_lo_hz = true;
                runtime.pending_control_update.rx_lo_hz =
                    static_cast<std::uint64_t>(std::llround(model.rx_lo_mhz * 1.0e6));
            } else if (!busy && connected) {
                const std::uint64_t value = static_cast<std::uint64_t>(std::llround(model.rx_lo_mhz * 1.0e6));
                start_host_worker(runtime, "Setting RX LO", [value, &runtime](dfone::DfOneHost &host,
                                                                              std::string &error) {
                    const auto start = std::chrono::steady_clock::now();
                    if (!host.set_rx_lo_frequency(value)) {
                        error = "set RX LO failed";
                        return false;
                    }
                    const auto elapsed = std::chrono::duration<double, std::milli>(
                        std::chrono::steady_clock::now() - start).count();
                    std::lock_guard<std::mutex> lock(runtime.mutex);
                    runtime.last_rx_lo_update_ms = elapsed;
                    runtime.last_rx_lo_update_hz = value;
                    runtime.last_control_timing =
                        "RX LO " + std::to_string(value) +
                        " Hz took " + std::to_string(elapsed) + " ms";
                    return true;
                });
            }
        }
        if (input_int_commit("RX Gain dB", &model.rx_gain_db)) {
            model.rx_gain_db = std::max(0, std::min(76, model.rx_gain_db));
            if (streaming_active && connected) {
                std::lock_guard<std::mutex> lock(runtime.mutex);
                runtime.pending_control_update.has_rx_gain_db = true;
                runtime.pending_control_update.rx_gain_db = static_cast<std::uint32_t>(model.rx_gain_db);
            } else if (!busy && connected) {
                const std::uint32_t value = static_cast<std::uint32_t>(model.rx_gain_db);
                start_host_worker(runtime, "Setting RX gain", [value](dfone::DfOneHost &host,
                                                                      std::string &error) {
                    if (!host.set_rx_gain(value)) {
                        error = "set RX gain failed";
                        return false;
                    }
                    return true;
                });
            }
        }
        if (ImGui::Combo("TX Cal Source", &model.tx_cal_source, "ZC Sequence\0Tone\0")) {
            model.tx_cal_source = model.tx_cal_source != 0 ? 1 : 0;
            if (streaming_active && connected) {
                std::lock_guard<std::mutex> lock(runtime.mutex);
                runtime.pending_control_update.has_tx_cal_source = true;
                runtime.pending_control_update.tx_cal_source = static_cast<std::uint32_t>(model.tx_cal_source);
            } else if (!busy && connected) {
                const std::uint32_t value = static_cast<std::uint32_t>(model.tx_cal_source);
                start_host_worker(runtime, "Setting TX cal source", [value](dfone::DfOneHost &host,
                                                                            std::string &error) {
                    if (!host.set_tx_cal_source(value)) {
                        error = "set TX cal source failed";
                        return false;
                    }
                    return true;
                });
            }
        }
        {
            double sample_rate_ms = -1.0;
            double rx_lo_ms = -1.0;
            std::uint32_t sample_rate_hz = 0;
            std::uint64_t rx_lo_hz = 0;
            std::string last_timing;
            {
                std::lock_guard<std::mutex> lock(runtime.mutex);
                sample_rate_ms = runtime.last_sample_rate_update_ms;
                rx_lo_ms = runtime.last_rx_lo_update_ms;
                sample_rate_hz = runtime.last_sample_rate_update_hz;
                rx_lo_hz = runtime.last_rx_lo_update_hz;
                last_timing = runtime.last_control_timing;
            }
            if (sample_rate_ms >= 0.0 || rx_lo_ms >= 0.0) {
                ImGui::Spacing();
                ImGui::TextDisabled("Normal mode control timing");
                if (sample_rate_ms >= 0.0) {
                    ImGui::TextDisabled("Sample rate %u Hz: %.3f ms",
                                        sample_rate_hz,
                                        sample_rate_ms);
                }
                if (rx_lo_ms >= 0.0) {
                    ImGui::TextDisabled("RX LO %llu Hz: %.3f ms",
                                        static_cast<unsigned long long>(rx_lo_hz),
                                        rx_lo_ms);
                }
                if (!last_timing.empty()) {
                    ImGui::TextDisabled("Last: %s", last_timing.c_str());
                }
            }
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("Function");
        if (ImGui::Selectable("Factory Calibration",
                              main_view == MainView::kFactoryCalibration)) {
            main_view = MainView::kFactoryCalibration;
        }
        if (ImGui::Selectable("Compensation Verification",
                              main_view == MainView::kCompensationVerification)) {
            main_view = MainView::kCompensationVerification;
        }
        if (ImGui::Selectable("IQ Analysis", main_view == MainView::kIqAnalysis)) {
            main_view = MainView::kIqAnalysis;
        }
        if (ImGui::Selectable("IQ / DOA", main_view == MainView::kDoa)) {
            main_view = MainView::kDoa;
        }

        ImGui::Spacing();
        ImGui::Separator();
        if (main_view == MainView::kFactoryCalibration) {
        ImGui::Text("Factory Calibration");
        ImGui::TextDisabled("Updates %s factory table only; IQ files are not written.",
                            tx_cal_source_label(model.tx_cal_source));
        input_double_commit("Factory Start MHz", &model.factory_cal_start_mhz);
        input_double_commit("Factory End MHz", &model.factory_cal_end_mhz);
        input_double_commit("Factory Step MHz", &model.factory_cal_step_mhz);
        if (model.factory_cal_start_mhz < 0.001) {
            model.factory_cal_start_mhz = 0.001;
        }
        if (model.factory_cal_end_mhz < model.factory_cal_start_mhz) {
            model.factory_cal_end_mhz = model.factory_cal_start_mhz;
        }
        if (model.factory_cal_step_mhz < 0.001) {
            model.factory_cal_step_mhz = 0.001;
        }
        update_factory_calibration_table_path(model);
        ImGui::InputText("Factory Result Table",
                         model.factory_calibration_table_path,
                         sizeof(model.factory_calibration_table_path),
                         ImGuiInputTextFlags_ReadOnly);
        ImGui::InputText("Factory Gain Table",
                         model.factory_rx_gain_table_path,
                         sizeof(model.factory_rx_gain_table_path),
                         ImGuiInputTextFlags_ReadOnly);
        ImGui::InputInt("Factory Samples", &model.factory_cal_samples);
        if (model.factory_cal_samples < kFactoryCalDefaultSamples) {
            model.factory_cal_samples = kFactoryCalDefaultSamples;
        }
        ImGui::InputInt("Factory Repeats", &model.factory_cal_repeats);
        if (model.factory_cal_repeats < 1) {
            model.factory_cal_repeats = 1;
        }
        ImGui::BeginDisabled(!can_start_connected_task);
        if (ImGui::Button("Start Factory Calibration", ImVec2(240, 0))) {
            const GuiModel snapshot = model;
            start_worker(runtime, "Factory calibration", [snapshot, &runtime](std::string &error) {
                dfone::DfOneHost *host = nullptr;
                {
                    std::lock_guard<std::mutex> lock(runtime.mutex);
                    host = runtime.host.get();
                }
                if (!host) {
                    error = "not connected";
                    return false;
                }
                if (snapshot.factory_calibration_table_path[0] == '\0') {
                    error = "factory calibration table path is empty";
                    return false;
                }
                if (snapshot.factory_rx_gain_table_path[0] == '\0') {
                    error = "factory gain table path is empty";
                    return false;
                }

                const std::uint64_t start_hz = mhz_to_hz(snapshot.factory_cal_start_mhz);
                const std::uint64_t end_hz = mhz_to_hz(snapshot.factory_cal_end_mhz);
                const std::uint64_t step_hz = mhz_to_hz(snapshot.factory_cal_step_mhz);
                if (start_hz == 0 || end_hz < start_hz || step_hz == 0) {
                    error = "invalid factory calibration frequency range";
                    return false;
                }
                const std::uint64_t total64 = ((end_hz - start_hz) / step_hz) + 1U;
                if (total64 > static_cast<std::uint64_t>(std::numeric_limits<int>::max())) {
                    error = "factory calibration range has too many steps";
                    return false;
                }
                const int total = static_cast<int>(total64);
                {
                    std::lock_guard<std::mutex> lock(runtime.mutex);
                    runtime.factory_cal_running = true;
                    runtime.factory_cal_cancel = false;
                    runtime.factory_cal_step = 0;
                    runtime.factory_cal_total = total;
                    runtime.factory_cal_freq_hz = start_hz;
                }

                dfone::StreamConfig config = make_stream_config(snapshot);
                dfone::CaptureRequest request = make_capture_request(snapshot);
                request.sample_count = static_cast<std::size_t>(snapshot.factory_cal_samples);
                request.phase_repeat_count =
                    static_cast<std::size_t>(std::max(1, snapshot.factory_cal_repeats));
                request.output_path.clear();

                if (!host->apply_stream_config(config)) {
                    std::lock_guard<std::mutex> lock(runtime.mutex);
                    runtime.factory_cal_running = false;
                    runtime.factory_cal_cancel = false;
                    error = "apply config failed during factory calibration";
                    return false;
                }

                bool ok = true;
                int completed = 0;
                std::vector<FactoryRxGainEntry> rx_gain_entries;
                rx_gain_entries.reserve(static_cast<std::size_t>(total));
                for (int idx = 0; idx < total; ++idx) {
                    bool cancel = false;
                    {
                        std::lock_guard<std::mutex> lock(runtime.mutex);
                        cancel = runtime.factory_cal_cancel;
                    }
                    if (cancel) {
                        error = "factory calibration canceled";
                        ok = false;
                        break;
                    }

                    const std::uint64_t freq = start_hz +
                                               static_cast<std::uint64_t>(idx) * step_hz;
                    {
                        std::lock_guard<std::mutex> lock(runtime.mutex);
                        runtime.factory_cal_freq_hz = freq;
                    }

                    if (!host->tune_lo_frequency(freq)) {
                        error = "tune LO failed during factory calibration";
                        ok = false;
                        break;
                    }

                    {
                        std::lock_guard<std::mutex> lock(runtime.mutex);
                        cancel = runtime.factory_cal_cancel;
                    }
                    if (cancel) {
                        error = "factory calibration canceled";
                        ok = false;
                        break;
                    }
                    if (!host->run_calibration_once(request)) {
                        error = "calibration failed during factory calibration";
                        ok = false;
                        break;
                    }

                    const auto calibration = host->last_calibration();
                    const auto &capture = host->last_capture_snapshot();
                    auto internal_analysis = std::make_shared<dfone::IqAnalysis>(
                        dfone::build_iq_analysis(capture.internal_iq,
                                                 dfone::kIqChannelCount,
                                                 static_cast<std::size_t>(snapshot.segment_len),
                                                 static_cast<std::size_t>(snapshot.plot_samples)));
                    auto external_analysis = std::make_shared<dfone::IqAnalysis>(
                        dfone::build_iq_analysis(capture.external_iq,
                                                 dfone::kIqChannelCount,
                                                 static_cast<std::size_t>(snapshot.segment_len),
                                                 static_cast<std::size_t>(snapshot.plot_samples)));
                    {
                        std::lock_guard<std::mutex> lock(runtime.mutex);
                        runtime.last_calibration = calibration;
                        runtime.internal_analysis = std::move(internal_analysis);
                        runtime.external_analysis = std::move(external_analysis);
                        runtime.calibration_entry_count = host->calibration_entry_count();
                    }

                    rx_gain_entries.push_back(FactoryRxGainEntry{
                        config.sample_rate_hz,
                        freq,
                        host->current_rx_gain_db(),
                        host->current_tx_attenuation_db(),
                        host->last_calibration_iq_peak(),
                    });

                    completed = idx + 1;
                    {
                        std::lock_guard<std::mutex> lock(runtime.mutex);
                        runtime.factory_cal_step = completed;
                        runtime.calibration_entry_count = host->calibration_entry_count();
                    }

                    if ((completed % kFactoryCalSaveEvery) == 0 || completed == total) {
                        if (!host->save_calibration_table(snapshot.factory_calibration_table_path)) {
                            error = "save calibration table failed during factory calibration";
                            ok = false;
                            break;
                        }
                        if (!write_factory_rx_gain_table(snapshot.factory_rx_gain_table_path,
                                                         rx_gain_entries,
                                                         snapshot)) {
                            error = "save factory gain table failed during factory calibration";
                            ok = false;
                            break;
                        }
                    }
                }

                if (completed > 0 &&
                    !host->save_calibration_table(snapshot.factory_calibration_table_path)) {
                    error = "save calibration table failed during factory calibration";
                    ok = false;
                }
                if (completed > 0 &&
                    !write_factory_rx_gain_table(snapshot.factory_rx_gain_table_path,
                                                 rx_gain_entries,
                                                 snapshot)) {
                    error = "save factory gain table failed during factory calibration";
                    ok = false;
                }

                const auto calibration = host->last_calibration();
                const auto &capture = host->last_capture_snapshot();
                auto internal_analysis = std::make_shared<dfone::IqAnalysis>(
                    dfone::build_iq_analysis(capture.internal_iq,
                                             dfone::kIqChannelCount,
                                             static_cast<std::size_t>(snapshot.segment_len),
                                             static_cast<std::size_t>(snapshot.plot_samples)));
                auto external_analysis = std::make_shared<dfone::IqAnalysis>(
                    dfone::build_iq_analysis(capture.external_iq,
                                             dfone::kIqChannelCount,
                                             static_cast<std::size_t>(snapshot.segment_len),
                                             static_cast<std::size_t>(snapshot.plot_samples)));
                {
                    std::lock_guard<std::mutex> lock(runtime.mutex);
                    runtime.factory_cal_running = false;
                    runtime.factory_cal_cancel = false;
                    runtime.factory_cal_step = completed;
                    runtime.factory_cal_total = total;
                    runtime.last_calibration = calibration;
                    runtime.internal_analysis = std::move(internal_analysis);
                    runtime.external_analysis = std::move(external_analysis);
                    runtime.calibration_entry_count = host->calibration_entry_count();
                }
                return ok;
            });
        }
        ImGui::EndDisabled();

        bool factory_running = false;
        int factory_step = 0;
        int factory_total = 0;
        std::uint64_t factory_freq = 0;
        {
            std::lock_guard<std::mutex> lock(runtime.mutex);
            factory_running = runtime.factory_cal_running;
            factory_step = runtime.factory_cal_step;
            factory_total = runtime.factory_cal_total;
            factory_freq = runtime.factory_cal_freq_hz;
        }
        if (factory_running) {
            if (ImGui::Button("Stop Factory Calibration", ImVec2(220, 0))) {
                std::lock_guard<std::mutex> lock(runtime.mutex);
                runtime.factory_cal_cancel = true;
            }
        }
        if (factory_total > 0) {
            const float fraction = factory_total > 0
                                       ? static_cast<float>(factory_step) / static_cast<float>(factory_total)
                                       : 0.0f;
            char overlay[128];
            std::snprintf(overlay,
                          sizeof(overlay),
                          "%d/%d  %.1f%%",
                          factory_step,
                          factory_total,
                          static_cast<double>(fraction) * 100.0);
            ImGui::ProgressBar(fraction, ImVec2(-1, 0), overlay);
            ImGui::TextDisabled("Current factory calibration frequency: %llu Hz",
                                static_cast<unsigned long long>(factory_freq));
        }

        } else if (main_view == MainView::kCompensationVerification) {
        ImGui::Text("Compensation Verification");
        ImGui::TextDisabled(
            "Uses the selected local table rows matching the current sample rate; "
            "each capture refreshes Normal IQ.");
        if (ImGui::InputText("Pluto IP", model.pluto_ip, sizeof(model.pluto_ip))) {
            std::lock_guard<std::mutex> lock(runtime.mutex);
            if (runtime.pluto_connected && runtime.pluto_ip_connected != model.pluto_ip) {
                runtime.pluto_connected = false;
                runtime.pluto_ip_connected.clear();
            }
        }
        bool pluto_connected = false;
        std::string pluto_ip_connected;
        {
            std::lock_guard<std::mutex> lock(runtime.mutex);
            pluto_connected = runtime.pluto_connected;
            pluto_ip_connected = runtime.pluto_ip_connected;
        }
        const char *pluto_button_label =
            pluto_connected ? "Disconnect PlutoSDR" : "Connect PlutoSDR";
        ImGui::BeginDisabled(!can_start_any_task);
        if (ImGui::Button(pluto_button_label, ImVec2(190, 0))) {
            if (pluto_connected) {
                std::lock_guard<std::mutex> lock(runtime.mutex);
                runtime.pluto_connected = false;
                runtime.pluto_ip_connected.clear();
                runtime.status = "PlutoSDR disconnected";
                runtime.error.clear();
            } else {
                const GuiModel snapshot = model;
                start_worker(runtime, "Connecting PlutoSDR", [snapshot, &runtime](std::string &error) {
                    if (snapshot.pluto_ip[0] == '\0') {
                        error = "Pluto IP is empty";
                        return false;
                    }
                    if (std::system(build_pluto_probe_command(snapshot).c_str()) != 0) {
                        std::lock_guard<std::mutex> lock(runtime.mutex);
                        runtime.pluto_connected = false;
                        runtime.pluto_ip_connected.clear();
                        error = "connect PlutoSDR failed";
                        return false;
                    }
                    std::lock_guard<std::mutex> lock(runtime.mutex);
                    runtime.pluto_connected = true;
                    runtime.pluto_ip_connected = snapshot.pluto_ip;
                    return true;
                });
            }
        }
        ImGui::EndDisabled();
        ImGui::TextDisabled("PlutoSDR: %s%s%s",
                            pluto_connected ? "connected" : "disconnected",
                            pluto_connected ? " " : "",
                            pluto_connected ? pluto_ip_connected.c_str() : "");
        ImGui::InputText("Verification Output Table",
                         model.compensation_verify_output_table_path,
                         sizeof(model.compensation_verify_output_table_path));
        ImGui::InputScalar("Source Offset Hz",
                           ImGuiDataType_S64,
                           &model.compensation_verify_source_offset_hz);
        ImGui::InputDouble("Verification Start MHz",
                           &model.compensation_verify_start_mhz,
                           0.0,
                           0.0,
                           "%.6f");
        ImGui::InputDouble("Verification End MHz",
                           &model.compensation_verify_end_mhz,
                           0.0,
                           0.0,
                           "%.6f");
        ImGui::InputInt("Verification Repeats", &model.compensation_verify_repeats);
        if (model.compensation_verify_repeats < 1) {
            model.compensation_verify_repeats = 1;
        }
        ImGui::InputInt("Verification Settle ms", &model.compensation_verify_settle_ms);
        if (model.compensation_verify_settle_ms < 0) {
            model.compensation_verify_settle_ms = 0;
        }
        ImGui::InputText("Pluto Source Command",
                         model.compensation_verify_source_command,
                         sizeof(model.compensation_verify_source_command));
        ImGui::TextDisabled(
            "Optional placeholders: {pluto_ip} {rx_hz} {tx_hz} {rx_mhz} {tx_mhz} "
            "{atten_db} {tx_gain_db}");
        ImGui::BeginDisabled(!can_start_connected_task);
        if (ImGui::Button("Run Compensation Verification", ImVec2(270, 0))) {
            const GuiModel snapshot = model;
            start_worker(runtime, "Compensation verification", [snapshot, &runtime](std::string &error) {
                dfone::DfOneHost *host = nullptr;
                {
                    std::lock_guard<std::mutex> lock(runtime.mutex);
                    host = runtime.host.get();
                }
                if (!host) {
                    error = "not connected";
                    return false;
                }
                if (snapshot.compensation_verify_source_command[0] != '\0') {
                    std::lock_guard<std::mutex> lock(runtime.mutex);
                    if (!runtime.pluto_connected || runtime.pluto_ip_connected != snapshot.pluto_ip) {
                        error = "connect PlutoSDR before compensation verification";
                        return false;
                    }
                }
                if (snapshot.applied_calibration_table_path[0] == '\0' ||
                    snapshot.compensation_verify_output_table_path[0] == '\0') {
                    error = "calibration table path is empty";
                    return false;
                }

                if (!host->load_calibration_table(snapshot.applied_calibration_table_path)) {
                    std::lock_guard<std::mutex> lock(runtime.mutex);
                    runtime.compensation_verify_running = false;
                    runtime.compensation_verify_cancel = false;
                    error = "load applied calibration table failed";
                    return false;
                }

                const std::uint32_t sample_rate_hz =
                    static_cast<std::uint32_t>(std::llround(snapshot.sample_rate_msps * 1.0e6));
                const std::uint64_t verify_start_hz =
                    mhz_to_hz(snapshot.compensation_verify_start_mhz);
                const std::uint64_t verify_end_hz =
                    mhz_to_hz(snapshot.compensation_verify_end_mhz);
                if (verify_start_hz == 0 || verify_end_hz < verify_start_hz) {
                    error = "invalid compensation verification frequency range";
                    return false;
                }

                std::vector<dfone::CalibrationEntry> output_entries;
                for (const auto &entry : host->calibration_entries()) {
                    output_entries.push_back(entry);
                }
                if (output_entries.empty()) {
                    error = "applied calibration table is empty";
                    return false;
                }
                std::sort(output_entries.begin(),
                          output_entries.end(),
                          [](const dfone::CalibrationEntry &a,
                             const dfone::CalibrationEntry &b) {
                              if (a.key.sample_rate_hz != b.key.sample_rate_hz) {
                                  return a.key.sample_rate_hz < b.key.sample_rate_hz;
                              }
                              return a.key.rx_lo_hz < b.key.rx_lo_hz;
                          });

                std::vector<std::size_t> verify_indices;
                for (std::size_t i = 0; i < output_entries.size(); ++i) {
                    const auto &entry = output_entries[i];
                    if (entry.key.sample_rate_hz == sample_rate_hz &&
                        entry.key.rx_lo_hz >= verify_start_hz &&
                        entry.key.rx_lo_hz <= verify_end_hz) {
                        verify_indices.push_back(i);
                    }
                }
                if (verify_indices.empty()) {
                    error = "no applied calibration rows match current sample rate and verification range";
                    return false;
                }

                const int total = static_cast<int>(verify_indices.size());
                const std::uint64_t first_rx_hz =
                    output_entries[verify_indices.front()].key.rx_lo_hz;
                const std::uint32_t first_tx_atten_db =
                    factory_calibration_atten_db_for_frequency(snapshot,
                                                               sample_rate_hz,
                                                               first_rx_hz);
                const long long first_tx_signed =
                    static_cast<long long>(first_rx_hz) +
                    snapshot.compensation_verify_source_offset_hz;
                if (first_tx_signed <= 0) {
                    error = "invalid first Pluto source frequency";
                    return false;
                }
                {
                    std::lock_guard<std::mutex> lock(runtime.mutex);
                    runtime.compensation_verify_running = true;
                    runtime.compensation_verify_cancel = false;
                    runtime.compensation_verify_step = 0;
                    runtime.compensation_verify_total = total;
                    runtime.compensation_verify_rx_hz = first_rx_hz;
                    runtime.compensation_verify_tx_hz =
                        static_cast<std::uint64_t>(first_tx_signed);
                    runtime.compensation_verify_tx_atten_db = first_tx_atten_db;
                    runtime.compensation_verify_iq_peak_abs = 0;
                }

                dfone::StreamConfig config = make_stream_config(snapshot);
                config.rx_lo_hz = first_rx_hz;
                if (!host->apply_stream_config(config)) {
                    std::lock_guard<std::mutex> lock(runtime.mutex);
                    runtime.compensation_verify_running = false;
                    runtime.compensation_verify_cancel = false;
                    error = "apply config failed during compensation verification";
                    return false;
                }

                dfone::CaptureRequest request = make_capture_request(snapshot);
                request.output_path.clear();

                bool ok = true;
                int completed = 0;
                for (int idx = 0; idx < total; ++idx) {
                    bool cancel = false;
                    {
                        std::lock_guard<std::mutex> lock(runtime.mutex);
                        cancel = runtime.compensation_verify_cancel;
                    }
                    if (cancel) {
                        error = "compensation verification canceled";
                        ok = false;
                        break;
                    }

                    const auto entry_index = verify_indices[static_cast<std::size_t>(idx)];
                    const dfone::CalibrationEntry &base = output_entries[entry_index];
                    const std::uint64_t rx_hz = base.key.rx_lo_hz;
                    const long long tx_signed =
                        static_cast<long long>(rx_hz) +
                        snapshot.compensation_verify_source_offset_hz;
                    if (tx_signed <= 0) {
                        error = "invalid Pluto source frequency";
                        ok = false;
                        break;
                    }
                    const auto tx_hz = static_cast<std::uint64_t>(tx_signed);
                    auto tx_atten_db =
                        factory_calibration_atten_db_for_frequency(snapshot,
                                                                   sample_rate_hz,
                                                                   rx_hz);
                    {
                        std::lock_guard<std::mutex> lock(runtime.mutex);
                        runtime.compensation_verify_rx_hz = rx_hz;
                        runtime.compensation_verify_tx_hz = tx_hz;
                        runtime.compensation_verify_tx_atten_db = tx_atten_db;
                        runtime.compensation_verify_iq_peak_abs = 0;
                    }

                    auto apply_pluto_source = [&](std::uint32_t atten_db) {
                        if (snapshot.compensation_verify_source_command[0] == '\0') {
                            return true;
                        }
                        const std::string cmd = build_compensation_source_command(
                            snapshot, rx_hz, tx_hz, atten_db);
                        if (std::system(cmd.c_str()) != 0) {
                            std::lock_guard<std::mutex> lock(runtime.mutex);
                            runtime.pluto_connected = false;
                            runtime.pluto_ip_connected.clear();
                            error = "Pluto source command failed";
                            return false;
                        }
                        return true;
                    };

                    if (!apply_pluto_source(tx_atten_db)) {
                        ok = false;
                        break;
                    }

                    if (!host->set_rx_lo_frequency(rx_hz)) {
                        error = "set RX LO failed during compensation verification";
                        ok = false;
                        break;
                    }
                    std::this_thread::sleep_for(
                        std::chrono::milliseconds(snapshot.compensation_verify_settle_ms));

                    if (snapshot.compensation_verify_source_command[0] != '\0') {
                        for (int adjust_iter = 0;
                             adjust_iter < kCompensationTxAttenMaxIterations;
                             ++adjust_iter) {
                            if (!host->capture_once(request)) {
                                error = "capture corrected IQ failed during compensation TX adjustment";
                                ok = false;
                                break;
                            }

                            const auto &capture = host->last_capture_snapshot();
                            const std::uint32_t peak =
                                max_abs_iq_sample_local(capture.synchronized_iq);
                            auto normal_analysis = std::make_shared<dfone::IqAnalysis>(
                                dfone::build_iq_analysis(
                                    capture.synchronized_iq,
                                    dfone::kIqChannelCount,
                                    static_cast<std::size_t>(snapshot.segment_len),
                                    static_cast<std::size_t>(snapshot.plot_samples)));
                            {
                                std::lock_guard<std::mutex> lock(runtime.mutex);
                                runtime.compensation_verify_iq_peak_abs = peak;
                                runtime.normal_analysis = std::move(normal_analysis);
                                runtime.focus_normal_iq_tab = true;
                            }

                            if (peak >= kCompensationIqLowPeak &&
                                peak <= kCompensationIqTargetPeak) {
                                break;
                            }

                            const std::uint32_t next_atten_db =
                                adjust_compensation_tx_atten_for_peak(tx_atten_db, peak);
                            if (next_atten_db == tx_atten_db) {
                                if (peak < kCompensationIqLowPeak) {
                                    break;
                                }
                                if (peak <= kCompensationIqToleratedPeak) {
                                    break;
                                }
                                error = "compensation IQ peak is outside target range and TX attenuation is limited";
                                ok = false;
                                break;
                            }

                            tx_atten_db = next_atten_db;
                            {
                                std::lock_guard<std::mutex> lock(runtime.mutex);
                                runtime.compensation_verify_tx_atten_db = tx_atten_db;
                            }
                            if (!apply_pluto_source(tx_atten_db)) {
                                ok = false;
                                break;
                            }
                            std::this_thread::sleep_for(std::chrono::milliseconds(
                                snapshot.compensation_verify_settle_ms));
                        }
                    }
                    if (!ok) {
                        break;
                    }

                    dfone::CalibrationKey key{};
                    key.sample_rate_hz = sample_rate_hz;
                    key.rx_lo_hz = rx_hz;

                    std::vector<std::array<std::int16_t, dfone::kPhaseCompCount>> residuals;
                    residuals.reserve(static_cast<std::size_t>(
                        snapshot.compensation_verify_repeats));
                    for (int repeat = 0; repeat < snapshot.compensation_verify_repeats; ++repeat) {
                        if (!host->capture_once(request)) {
                            error = "capture corrected IQ failed during compensation verification";
                            ok = false;
                            break;
                        }
                        std::array<std::int16_t, dfone::kPhaseCompCount> residual{};
                        if (!dfone::compute_relative_phase_counts(
                                host->last_capture_snapshot().synchronized_iq, residual)) {
                            error = "compute residual phase failed";
                            ok = false;
                            break;
                        }
                        residuals.push_back(residual);
                        auto normal_analysis = std::make_shared<dfone::IqAnalysis>(
                            dfone::build_iq_analysis(
                                host->last_capture_snapshot().synchronized_iq,
                                dfone::kIqChannelCount,
                                static_cast<std::size_t>(snapshot.segment_len),
                                static_cast<std::size_t>(snapshot.plot_samples)));
                        {
                            std::lock_guard<std::mutex> lock(runtime.mutex);
                            runtime.normal_analysis = std::move(normal_analysis);
                            runtime.focus_normal_iq_tab = true;
                        }
                    }
                    if (!ok) {
                        break;
                    }

                    const auto residual_mean = circular_mean_phase_counts(residuals);
                    dfone::CalibrationEntry refined{};
                    refined.key = key;
                    refined.switch_phase_delta =
                        add_phase_counts_local(base.switch_phase_delta, residual_mean);
                    output_entries[entry_index] = refined;

                    completed = idx + 1;
                    {
                        std::lock_guard<std::mutex> lock(runtime.mutex);
                        runtime.compensation_verify_step = completed;
                    }
                }

                if (completed > 0 &&
                    !write_compensation_verified_table(
                        snapshot.compensation_verify_output_table_path,
                        output_entries,
                        snapshot)) {
                    error = "write compensation verification table failed";
                    ok = false;
                }

                {
                    std::lock_guard<std::mutex> lock(runtime.mutex);
                    runtime.compensation_verify_running = false;
                    runtime.compensation_verify_cancel = false;
                    runtime.compensation_verify_step = completed;
                    runtime.compensation_verify_total = total;
                }
                return ok;
            });
        }
        ImGui::EndDisabled();

        bool compensation_running = false;
        int compensation_step = 0;
        int compensation_total = 0;
        std::uint64_t compensation_rx_hz = 0;
        std::uint64_t compensation_tx_hz = 0;
        std::uint32_t compensation_tx_atten_db = 0;
        std::uint32_t compensation_iq_peak_abs = 0;
        {
            std::lock_guard<std::mutex> lock(runtime.mutex);
            compensation_running = runtime.compensation_verify_running;
            compensation_step = runtime.compensation_verify_step;
            compensation_total = runtime.compensation_verify_total;
            compensation_rx_hz = runtime.compensation_verify_rx_hz;
            compensation_tx_hz = runtime.compensation_verify_tx_hz;
            compensation_tx_atten_db = runtime.compensation_verify_tx_atten_db;
            compensation_iq_peak_abs = runtime.compensation_verify_iq_peak_abs;
        }
        if (compensation_running) {
            if (ImGui::Button("Stop Compensation Verification", ImVec2(260, 0))) {
                std::lock_guard<std::mutex> lock(runtime.mutex);
                runtime.compensation_verify_cancel = true;
            }
        }
        if (compensation_total > 0) {
            const float fraction = compensation_total > 0
                                       ? static_cast<float>(compensation_step) /
                                             static_cast<float>(compensation_total)
                                       : 0.0f;
            char overlay[128];
            std::snprintf(overlay,
                          sizeof(overlay),
                          "%d/%d  %.1f%%",
                          compensation_step,
                          compensation_total,
                          static_cast<double>(fraction) * 100.0);
            ImGui::ProgressBar(fraction, ImVec2(-1, 0), overlay);
            ImGui::TextDisabled("Verification RX: %llu Hz  Pluto target: %llu Hz",
                                static_cast<unsigned long long>(compensation_rx_hz),
                                static_cast<unsigned long long>(compensation_tx_hz));
            ImGui::TextDisabled("Pluto TX attenuation: %u dB",
                                compensation_tx_atten_db);
            ImGui::TextDisabled("Compensation IQ peak: %u",
                                compensation_iq_peak_abs);
        }
        }

        ImGui::EndChild();

        ImGui::NextColumn();
        ImGui::BeginChild("operation_panel", ImVec2(0, 0), true);
        if (main_view == MainView::kDoa) {
            ImGui::Text("IQ / DOA");
            draw_doa_panel(model, runtime);
            ImGui::EndChild();
            ImGui::Columns(1);
            ImGui::End();
#ifdef DFONE_FACTORY_MAINTENANCE
            draw_factory_maintenance_window(
                model,
                runtime,
                maintenance_window,
                [&runtime](const char *status, GuiWorkerTask task) {
                    start_worker(runtime, status, std::move(task));
                });
#endif
            ImGui::Render();
            int display_w = 0;
            int display_h = 0;
            glfwGetFramebufferSize(window, &display_w, &display_h);
            glViewport(0, 0, display_w, display_h);
            glClearColor(0.055f, 0.065f, 0.070f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
            glfwSwapBuffers(window);
            continue;
        }

        ImGui::Text("Capture");
        {
            const char *label = "Local Table File";
            const float button_width = 95.0f;
            const float label_width = ImGui::CalcTextSize(label).x;
            const float spacing = ImGui::GetStyle().ItemSpacing.x;
            const float input_width =
                std::max(160.0f,
                         ImGui::GetContentRegionAvail().x - button_width -
                             label_width - spacing * 3.0f);
            ImGui::PushItemWidth(input_width);
            ImGui::InputText("##applied_calibration_table_path",
                             model.applied_calibration_table_path,
                             sizeof(model.applied_calibration_table_path));
            ImGui::PopItemWidth();
            ImGui::SameLine();
            if (ImGui::Button("Browse##applied_calibration_table", ImVec2(button_width, 0))) {
                open_file_picker_for_current_text(applied_table_picker,
                                                  model.applied_calibration_table_path);
                ImGui::OpenPopup("Select Local Calibration Table");
            }
            ImGui::SameLine();
            ImGui::TextUnformatted(label);
        }
        draw_file_picker_popup("Select Local Calibration Table",
                               applied_table_picker,
                               model.applied_calibration_table_path,
                               sizeof(model.applied_calibration_table_path));
#ifdef DFONE_FACTORY_MAINTENANCE
        std::string pending_calibration_table_path;
        {
            std::lock_guard<std::mutex> lock(runtime.mutex);
            if (runtime.has_pending_calibration_table_path) {
                pending_calibration_table_path =
                    std::move(runtime.pending_calibration_table_path);
                runtime.pending_calibration_table_path.clear();
                runtime.has_pending_calibration_table_path = false;
            }
        }
        if (!pending_calibration_table_path.empty()) {
            copy_path_to_buffer(pending_calibration_table_path,
                                model.applied_calibration_table_path,
                                sizeof(model.applied_calibration_table_path));
        }
#endif
        ImGui::TextDisabled(
            "Local table is used for board upload/download and compensation verification; "
            "normal IQ uses the board active table.");
        if (ImGui::Button("Use Factory Result", ImVec2(190, 0))) {
            copy_path_to_buffer(model.factory_calibration_table_path,
                                model.applied_calibration_table_path,
                                sizeof(model.applied_calibration_table_path));
        }
        ImGui::SameLine();
        if (ImGui::Button("Use Refined Output", ImVec2(190, 0))) {
            copy_path_to_buffer(model.compensation_verify_output_table_path,
                                model.applied_calibration_table_path,
                                sizeof(model.applied_calibration_table_path));
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("Board eMMC Calibration Table");
        ImGui::InputInt("Board TCP Port", &model.board_calibration_port);
        model.board_calibration_port = std::max(1, std::min(65535, model.board_calibration_port));
        ImGui::InputText("Board Active Table",
                         model.board_calibration_table_path,
                         sizeof(model.board_calibration_table_path),
                         ImGuiInputTextFlags_ReadOnly);
        ImGui::TextDisabled(
            "Uses the DFONE calibration TCP service at %s:%d; upload selected local file to Active to update SDR compensation.",
            model.device_ip,
            model.board_calibration_port);
        ImGui::BeginDisabled(!can_start_any_task);
        if (ImGui::Button("Download Active to Local", ImVec2(220, 0))) {
            const GuiModel snapshot = model;
            start_worker(runtime, "Downloading board calibration table", [snapshot, &runtime](std::string &error) {
                std::string actual_local_path;
                std::string board_id;
                if (!board_get_calibration_table_for_board_tcp(
                    snapshot,
                    snapshot.board_calibration_table_path,
                    snapshot.applied_calibration_table_path,
                    actual_local_path,
                    board_id,
                    error)) {
                    error = error.empty()
                                ? "download board calibration table failed"
                                : "download board calibration table failed: " + error;
                    return false;
                }

                std::lock_guard<std::mutex> lock(runtime.mutex);
                runtime.auth_board_id = board_id;
                runtime.pending_calibration_table_path = actual_local_path;
                runtime.has_pending_calibration_table_path = true;
                runtime.auth_last_output =
                    "Downloaded calibration table\nboard_id=" + board_id +
                    "\nlocal_table=" + actual_local_path;
                return true;
            });
        }
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::BeginDisabled(!can_start_any_task);
        if (ImGui::Button("Upload Selected as Active", ImVec2(230, 0))) {
            const GuiModel snapshot = model;
            start_worker(runtime, "Uploading active board calibration table", [snapshot](std::string &error) {
                if (!board_put_calibration_table_tcp(
                    snapshot,
                    snapshot.applied_calibration_table_path,
                    snapshot.board_calibration_table_path,
                    error)) {
                    error = error.empty()
                                ? "upload active board calibration table failed"
                                : "upload active board calibration table failed: " + error;
                    return false;
                }
                return true;
            });
        }
        ImGui::EndDisabled();

        if (model.capture_samples < kFactoryCalDefaultSamples) {
            model.capture_samples = kFactoryCalDefaultSamples;
        }
        if (model.plot_samples < 1) {
            model.plot_samples = 1;
        }
        if (model.segment_len < 1) {
            model.segment_len = 1;
        }

        ImGui::Separator();
        ImGui::BeginDisabled(!can_start_connected_task);
        if (ImGui::Button("Calibration Mode Capture", ImVec2(220, 0))) {
            const GuiModel snapshot = model;
            start_worker(runtime, "Running calibration", [snapshot, &runtime](std::string &error) {
                dfone::DfOneHost *host = nullptr;
                {
                    std::lock_guard<std::mutex> lock(runtime.mutex);
                    host = runtime.host.get();
                }
                if (!host) {
                    error = "not connected";
                    return false;
                }
                if (!host->apply_stream_config(make_stream_config(snapshot))) {
                    error = "apply config failed";
                    return false;
                }
                if (!host->run_calibration_once(make_capture_request(snapshot))) {
                    error = "calibration failed";
                    return false;
                }
                const auto calibration = host->last_calibration();
                const auto &capture = host->last_capture_snapshot();
                auto internal_analysis = std::make_shared<dfone::IqAnalysis>(
                    dfone::build_iq_analysis(capture.internal_iq,
                                             dfone::kIqChannelCount,
                                             static_cast<std::size_t>(snapshot.segment_len),
                                             static_cast<std::size_t>(snapshot.plot_samples)));
                auto external_analysis = std::make_shared<dfone::IqAnalysis>(
                    dfone::build_iq_analysis(capture.external_iq,
                                             dfone::kIqChannelCount,
                                             static_cast<std::size_t>(snapshot.segment_len),
                                             static_cast<std::size_t>(snapshot.plot_samples)));
                {
                    std::lock_guard<std::mutex> lock(runtime.mutex);
                    runtime.last_calibration = calibration;
                    runtime.internal_analysis = std::move(internal_analysis);
                    runtime.external_analysis = std::move(external_analysis);
                    runtime.calibration_entry_count = host->calibration_entry_count();
                }
                return true;
            });
        }
        ImGui::EndDisabled();
        ImGui::SameLine();
        std::uint64_t capture_continuous_iterations = 0;
        {
            std::lock_guard<std::mutex> lock(runtime.mutex);
            capture_continuous_iterations = runtime.capture_continuous_iterations;
        }
        ImGui::BeginDisabled(!can_start_connected_task);
        if (ImGui::Button("Normal Sync Capture", ImVec2(190, 0))) {
            const GuiModel snapshot = model;
            start_worker(runtime, "Capturing synchronized IQ", [snapshot, &runtime](std::string &error) {
                dfone::DfOneHost *host = nullptr;
                {
                    std::lock_guard<std::mutex> lock(runtime.mutex);
                    host = runtime.host.get();
                }
                if (!host) {
                    error = "not connected";
                    return false;
                }
                if (!host->capture_once(make_capture_request(snapshot))) {
                    error = "capture failed";
                    return false;
                }
                const auto &capture = host->last_capture_snapshot();
                auto normal_analysis = std::make_shared<dfone::IqAnalysis>(
                    dfone::build_iq_analysis(capture.synchronized_iq,
                                             dfone::kIqChannelCount,
                                             static_cast<std::size_t>(snapshot.segment_len),
                                             static_cast<std::size_t>(snapshot.plot_samples)));
                {
                    std::lock_guard<std::mutex> lock(runtime.mutex);
                    runtime.normal_analysis = std::move(normal_analysis);
                    runtime.calibration_entry_count = host->calibration_entry_count();
                }
                return true;
            });
        }
        ImGui::EndDisabled();
        ImGui::SameLine();
        if (capture_continuous_running) {
            if (ImGui::Button("Stop Continuous IQ", ImVec2(190, 0))) {
                std::lock_guard<std::mutex> lock(runtime.mutex);
                runtime.capture_continuous_cancel = true;
            }
        } else {
            ImGui::BeginDisabled(!can_start_connected_task);
            if (ImGui::Button("Start Continuous IQ", ImVec2(190, 0))) {
                start_continuous_capture_worker(runtime, model);
            }
            ImGui::EndDisabled();
        }
        if (capture_continuous_running) {
            ImGui::TextDisabled("Continuous IQ running, updates=%llu",
                                static_cast<unsigned long long>(capture_continuous_iterations));
        }
        ImGui::SameLine();
        ImGui::BeginDisabled(!can_start_connected_task);
        if (ImGui::Button("Internal Cal IQ", ImVec2(170, 0))) {
            const GuiModel snapshot = model;
            start_worker(runtime, "Capturing internal calibrated IQ", [snapshot, &runtime](std::string &error) {
                dfone::DfOneHost *host = nullptr;
                {
                    std::lock_guard<std::mutex> lock(runtime.mutex);
                    host = runtime.host.get();
                }
                if (!host) {
                    error = "not connected";
                    return false;
                }
                if (!host->capture_internal_calibrated_once(make_capture_request(snapshot))) {
                    error = "internal calibrated capture failed";
                    return false;
                }
                const auto &capture = host->last_capture_snapshot();
                auto internal_calibrated_analysis = std::make_shared<dfone::IqAnalysis>(
                    dfone::build_iq_analysis(capture.internal_calibrated_iq,
                                             dfone::kIqChannelCount,
                                             static_cast<std::size_t>(snapshot.segment_len),
                                             static_cast<std::size_t>(snapshot.plot_samples)));
                {
                    std::lock_guard<std::mutex> lock(runtime.mutex);
                    runtime.internal_calibrated_analysis = std::move(internal_calibrated_analysis);
                }
                return true;
            });
        }
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::BeginDisabled(!can_start_connected_task);
        if (ImGui::Button("Uncorrected IQ Capture", ImVec2(210, 0))) {
            const GuiModel snapshot = model;
            start_worker(runtime, "Capturing uncorrected IQ", [snapshot, &runtime](std::string &error) {
                dfone::DfOneHost *host = nullptr;
                {
                    std::lock_guard<std::mutex> lock(runtime.mutex);
                    host = runtime.host.get();
                }
                if (!host) {
                    error = "not connected";
                    return false;
                }
                if (!host->capture_uncorrected_once(make_capture_request(snapshot))) {
                    error = "uncorrected capture failed";
                    return false;
                }
                const auto &capture = host->last_capture_snapshot();
                auto uncorrected_analysis = std::make_shared<dfone::IqAnalysis>(
                    dfone::build_iq_analysis(capture.uncorrected_iq,
                                             dfone::kIqChannelCount,
                                             static_cast<std::size_t>(snapshot.segment_len),
                                             static_cast<std::size_t>(snapshot.plot_samples)));
                {
                    std::lock_guard<std::mutex> lock(runtime.mutex);
                    runtime.uncorrected_analysis = std::move(uncorrected_analysis);
                }
                return true;
            });
        }
        ImGui::EndDisabled();
        ImGui::Spacing();
        ImGui::Text("Last Capture");
        dfone::CalibrationEntry cal_snapshot;
        std::shared_ptr<const dfone::IqAnalysis> internal_analysis;
        std::shared_ptr<const dfone::IqAnalysis> external_analysis;
        std::shared_ptr<const dfone::IqAnalysis> normal_analysis;
        std::shared_ptr<const dfone::IqAnalysis> internal_calibrated_analysis;
        std::shared_ptr<const dfone::IqAnalysis> uncorrected_analysis;
        bool focus_normal_iq_tab = false;
        {
            std::lock_guard<std::mutex> lock(runtime.mutex);
            cal_snapshot = runtime.last_calibration;
            internal_analysis = runtime.internal_analysis;
            external_analysis = runtime.external_analysis;
            normal_analysis = runtime.normal_analysis;
            internal_calibrated_analysis = runtime.internal_calibrated_analysis;
            uncorrected_analysis = runtime.uncorrected_analysis;
            focus_normal_iq_tab = runtime.focus_normal_iq_tab;
            runtime.focus_normal_iq_tab = false;
        }
        ImGui::Text("sample_rate=%u  rx_lo=%llu",
                    cal_snapshot.key.sample_rate_hz,
                    static_cast<unsigned long long>(cal_snapshot.key.rx_lo_hz));
        ImGui::Separator();

        if (main_view == MainView::kIqAnalysis && ImGui::BeginTabBar("iq_tabs")) {
            if (ImGui::BeginTabItem("Calibration IQ")) {
                ImGui::BeginChild("calibration_iq_scroll", ImVec2(0, 0), false);
                draw_iq_analysis("Internal Switch IQ", internal_analysis ? *internal_analysis : dfone::IqAnalysis{});
                ImGui::Separator();
                draw_iq_analysis("External Switch IQ", external_analysis ? *external_analysis : dfone::IqAnalysis{});
                ImGui::Separator();
                if (internal_analysis && external_analysis) {
                    const auto delta_analysis =
                        build_switch_phase_delta_analysis(*internal_analysis, *external_analysis);
                    ImGui::Text("Switch Phase Delta (External - Internal)");
                    draw_channel_legend();
                    draw_phase_tracking_plot("Switch Phase Delta", delta_analysis);
                } else {
                    ImGui::TextDisabled("Switch Phase Delta: capture internal and external IQ first");
                }
                ImGui::EndChild();
                ImGui::EndTabItem();
            }
            const ImGuiTabItemFlags normal_tab_flags =
                focus_normal_iq_tab ? ImGuiTabItemFlags_SetSelected : 0;
            if (ImGui::BeginTabItem("Normal IQ", nullptr, normal_tab_flags)) {
                ImGui::BeginChild("normal_iq_scroll", ImVec2(0, 0), false);
                draw_iq_analysis("Synchronized IQ", normal_analysis ? *normal_analysis : dfone::IqAnalysis{});
                ImGui::EndChild();
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Internal Cal IQ")) {
                ImGui::BeginChild("internal_calibrated_iq_scroll", ImVec2(0, 0), false);
                draw_iq_analysis("Internal Cal Only IQ",
                                 internal_calibrated_analysis ? *internal_calibrated_analysis : dfone::IqAnalysis{});
                ImGui::EndChild();
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Uncorrected IQ")) {
                ImGui::BeginChild("uncorrected_iq_scroll", ImVec2(0, 0), false);
                draw_iq_analysis("Uncorrected IQ",
                                 uncorrected_analysis ? *uncorrected_analysis : dfone::IqAnalysis{});
                ImGui::EndChild();
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
        } else if (main_view != MainView::kIqAnalysis) {
            ImGui::TextDisabled("Select IQ Analysis to view captured IQ waveforms.");
        }
        ImGui::EndChild();

        ImGui::Columns(1);
        ImGui::End();
#ifdef DFONE_FACTORY_MAINTENANCE
        draw_factory_maintenance_window(
            model,
            runtime,
            maintenance_window,
            [&runtime](const char *status, GuiWorkerTask task) {
                start_worker(runtime, status, std::move(task));
            });
#endif

        ImGui::Render();
        int display_w = 0;
        int display_h = 0;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(0.055f, 0.065f, 0.070f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    shutdown_runtime(runtime);
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
