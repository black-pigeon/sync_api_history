#define GLFW_INCLUDE_NONE
#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include "imgui.h"

#include "dfone/dfone_host.hpp"
#include "dfone/iq_processing.hpp"

#include <array>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <exception>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

namespace {

constexpr int kTextBufLen = 256;
constexpr std::uint64_t kFactoryCalStartHz = 70'000'000ULL;
constexpr std::uint64_t kFactoryCalEndHz = 6'000'000'000ULL;
constexpr std::uint64_t kFactoryCalStepHz = 1'000'000ULL;
constexpr int kFactoryCalSaveEvery = 50;
constexpr int kFactoryCalDefaultFrames = 8192;

struct GuiModel {
    char device_ip[kTextBufLen] = "192.168.7.2";
    int command_port = dfone::kDefaultCommandPort;
    int data_port = dfone::kDefaultDataPort;
    double sample_rate_msps = 30.72;
    int rx_gain_db = 0;
    int tx_atten_db = 0;
    int tx_cal_source = 0;
    int ref_clock_source = 0;
    double rx_lo_mhz = 2400.0;
    double tx_lo_mhz = 2400.0;
    int capture_samples = 65536;
    int factory_cal_samples = kFactoryCalDefaultFrames;
    int plot_samples = 1024;
    int segment_len = 1024;
    char output_path[kTextBufLen] = "dfone_iq.cs16";
    char calibration_table_path[kTextBufLen] = "dfone_calibration_table.txt";
};

struct GuiRuntime {
    std::unique_ptr<dfone::DfOneHost> host;
    dfone::CalibrationEntry last_calibration{};
    std::shared_ptr<const dfone::IqAnalysis> internal_analysis;
    std::shared_ptr<const dfone::IqAnalysis> external_analysis;
    std::shared_ptr<const dfone::IqAnalysis> normal_analysis;
    std::shared_ptr<const dfone::IqAnalysis> uncorrected_analysis;
    std::size_t calibration_entry_count = 0;
    bool connected = false;
    bool busy = false;
    bool factory_cal_running = false;
    bool factory_cal_cancel = false;
    int factory_cal_step = 0;
    int factory_cal_total = 0;
    std::uint64_t factory_cal_freq_hz = 0;
    std::string status = "Idle";
    std::string error;
    std::thread worker;
    std::mutex mutex;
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

dfone::DeviceEndpoint make_endpoint(const GuiModel &model)
{
    dfone::DeviceEndpoint endpoint;
    endpoint.device_ip = model.device_ip;
    endpoint.command_port = static_cast<std::uint16_t>(model.command_port);
    endpoint.data_port = static_cast<std::uint16_t>(model.data_port);
    return endpoint;
}

dfone::StreamConfig make_stream_config(const GuiModel &model)
{
    dfone::StreamConfig config;
    config.sample_rate_hz =
        static_cast<std::uint32_t>(std::llround(model.sample_rate_msps * 1.0e6));
    config.rx_gain_db = static_cast<std::uint32_t>(model.rx_gain_db);
    config.tx_atten_db = static_cast<std::uint32_t>(model.tx_atten_db);
    config.tx_cal_source = static_cast<std::uint32_t>(model.tx_cal_source != 0 ? 1 : 0);
    config.ref_clock_source = static_cast<std::uint32_t>(model.ref_clock_source & 0x3);
    config.rx_lo_hz = static_cast<std::uint64_t>(std::llround(model.rx_lo_mhz * 1.0e6));
    config.tx_lo_hz = static_cast<std::uint64_t>(std::llround(model.tx_lo_mhz * 1.0e6));
    return config;
}

dfone::CaptureRequest make_capture_request(const GuiModel &model)
{
    dfone::CaptureRequest request;
    request.sample_count = static_cast<std::size_t>(model.capture_samples);
    request.output_path = model.output_path;
    return request;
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

bool input_int_commit(const char *label, int *value)
{
    ImGui::InputInt(label, value, 0, 0);
    return ImGui::IsItemDeactivatedAfterEdit();
}

bool input_double_commit(const char *label, double *value)
{
    ImGui::InputDouble(label, value, 0.0, 0.0, "%.6f");
    return ImGui::IsItemDeactivatedAfterEdit();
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

void apply_style()
{
    ImGui::StyleColorsDark();
    ImGuiStyle &style = ImGui::GetStyle();
    style.WindowRounding = 0.0f;
    style.FrameRounding = 3.0f;
    style.GrabRounding = 3.0f;
    style.PopupRounding = 3.0f;
    style.ScrollbarRounding = 3.0f;
    style.WindowBorderSize = 0.0f;
    style.FrameBorderSize = 1.0f;
    style.ItemSpacing = ImVec2(10.0f, 8.0f);
    style.WindowPadding = ImVec2(16.0f, 14.0f);

    ImVec4 *colors = style.Colors;
    colors[ImGuiCol_WindowBg] = ImVec4(0.055f, 0.065f, 0.070f, 1.0f);
    colors[ImGuiCol_ChildBg] = ImVec4(0.080f, 0.095f, 0.100f, 1.0f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.115f, 0.130f, 0.135f, 1.0f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.150f, 0.175f, 0.180f, 1.0f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.180f, 0.210f, 0.215f, 1.0f);
    colors[ImGuiCol_Button] = ImVec4(0.145f, 0.270f, 0.260f, 1.0f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.190f, 0.360f, 0.340f, 1.0f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.110f, 0.220f, 0.210f, 1.0f);
    colors[ImGuiCol_Header] = ImVec4(0.160f, 0.250f, 0.235f, 1.0f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.200f, 0.320f, 0.300f, 1.0f);
    colors[ImGuiCol_Tab] = ImVec4(0.100f, 0.125f, 0.130f, 1.0f);
    colors[ImGuiCol_TabSelected] = ImVec4(0.160f, 0.250f, 0.235f, 1.0f);
}

void draw_status_bar(const GuiRuntime &runtime)
{
    std::string status;
    std::string error;
    bool connected = false;
    bool busy = false;
    {
        std::lock_guard<std::mutex> lock(const_cast<std::mutex &>(runtime.mutex));
        status = runtime.status;
        error = runtime.error;
        connected = runtime.connected;
        busy = runtime.busy;
    }

    ImGui::Text("Connection: %s", connected ? "connected" : "disconnected");
    ImGui::SameLine();
    ImGui::Text("State: %s%s", status.c_str(), busy ? "..." : "");
    if (!error.empty()) {
        ImGui::TextColored(ImVec4(1.0f, 0.38f, 0.28f, 1.0f), "%s", error.c_str());
    }
}

float clamp01(float v)
{
    return std::max(0.0f, std::min(1.0f, v));
}

struct PlotView {
    bool initialized = false;
    std::size_t sample_count = 0;
    double data_min_y = 0.0;
    double data_max_y = 0.0;
    double x_min = 0.0;
    double x_max = 1.0;
    double y_min = -1.0;
    double y_max = 1.0;
};

ImVec2 map_plot_point_view(const ImVec2 &origin,
                           const ImVec2 &size,
                           double x,
                           double y,
                           const PlotView &view)
{
    const double x_range = std::max(view.x_max - view.x_min, 1.0);
    const double y_range = std::max(view.y_max - view.y_min, 1.0);
    const float x_norm = static_cast<float>((x - view.x_min) / x_range);
    const float y_norm = static_cast<float>((y - view.y_min) / y_range);
    return ImVec2(origin.x + x_norm * size.x, origin.y + (1.0f - y_norm) * size.y);
}

void clamp_x_view(PlotView &view, std::size_t count)
{
    if (count < 2) {
        view.x_min = 0.0;
        view.x_max = 1.0;
        return;
    }

    const double data_min = 0.0;
    const double data_max = static_cast<double>(count - 1);
    double range = view.x_max - view.x_min;
    if (range < 1.0) {
        const double center = (view.x_min + view.x_max) * 0.5;
        view.x_min = center - 0.5;
        view.x_max = center + 0.5;
        range = 1.0;
    }
    if (range >= data_max - data_min) {
        view.x_min = data_min;
        view.x_max = data_max;
        return;
    }
    if (view.x_min < data_min) {
        view.x_max += data_min - view.x_min;
        view.x_min = data_min;
    }
    if (view.x_max > data_max) {
        view.x_min -= view.x_max - data_max;
        view.x_max = data_max;
    }
}

void clamp_y_view(PlotView &view, double data_min, double data_max)
{
    double range = view.y_max - view.y_min;
    const double full_range = data_max - data_min;
    if (range < 1.0) {
        const double center = (view.y_min + view.y_max) * 0.5;
        view.y_min = center - 0.5;
        view.y_max = center + 0.5;
        range = 1.0;
    }
    if (range >= full_range) {
        view.y_min = data_min;
        view.y_max = data_max;
        return;
    }
    if (view.y_min < data_min) {
        view.y_max += data_min - view.y_min;
        view.y_min = data_min;
    }
    if (view.y_max > data_max) {
        view.y_min -= view.y_max - data_max;
        view.y_max = data_max;
    }
}

void reset_plot_view_fixed_y(PlotView &view,
                             std::size_t count,
                             double min_y,
                             double max_y)
{
    view.initialized = true;
    view.sample_count = count;
    view.data_min_y = min_y;
    view.data_max_y = max_y;
    view.x_min = 0.0;
    view.x_max = count > 1 ? static_cast<double>(count - 1) : 1.0;
    view.y_min = min_y;
    view.y_max = max_y;
}

void reset_plot_view_auto_y(PlotView &view,
                            std::size_t count,
                            double min_y,
                            double max_y,
                            double hard_min,
                            double hard_max)
{
    if (min_y > max_y) {
        std::swap(min_y, max_y);
    }
    min_y = std::max(min_y, hard_min);
    max_y = std::min(max_y, hard_max);
    double center = (min_y + max_y) * 0.5;
    double half_range = std::max((max_y - min_y) * 0.5, 1.0);
    half_range *= 1.20;

    view.initialized = true;
    view.sample_count = count;
    view.data_min_y = min_y;
    view.data_max_y = max_y;
    view.x_min = 0.0;
    view.x_max = count > 1 ? static_cast<double>(count - 1) : 1.0;
    view.y_min = center - half_range;
    view.y_max = center + half_range;
    clamp_y_view(view, hard_min, hard_max);
}

bool plot_data_bounds_changed(const PlotView &view, double min_y, double max_y)
{
    return std::abs(view.data_min_y - min_y) > 0.01 ||
           std::abs(view.data_max_y - max_y) > 0.01;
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

void draw_plot_grid(ImDrawList *draw_list, const ImVec2 &origin, const ImVec2 &size)
{
    const ImU32 border = IM_COL32(82, 100, 100, 255);
    const ImU32 grid = IM_COL32(48, 60, 60, 255);
    draw_list->AddRect(origin, ImVec2(origin.x + size.x, origin.y + size.y), border);
    for (int i = 1; i < 4; ++i) {
        const float x = origin.x + size.x * static_cast<float>(i) / 4.0f;
        const float y = origin.y + size.y * static_cast<float>(i) / 4.0f;
        draw_list->AddLine(ImVec2(x, origin.y), ImVec2(x, origin.y + size.y), grid);
        draw_list->AddLine(ImVec2(origin.x, y), ImVec2(origin.x + size.x, y), grid);
    }
}

void draw_y_axis_labels(ImDrawList *draw_list,
                        const ImVec2 &origin,
                        const ImVec2 &size,
                        const PlotView &view,
                        const char *unit,
                        int decimals)
{
    const ImU32 text_color = IM_COL32(180, 205, 205, 255);
    for (int i = 0; i <= 4; ++i) {
        const double y = view.y_max - (view.y_max - view.y_min) * static_cast<double>(i) / 4.0;
        const float tick_y = origin.y + size.y * static_cast<float>(i) / 4.0f;
        char text[64];
        if (decimals > 0) {
            std::snprintf(text, sizeof(text), "%.*f%s", decimals, y, unit);
        } else {
            std::snprintf(text, sizeof(text), "%.0f%s", y, unit);
        }
        const ImVec2 text_size = ImGui::CalcTextSize(text);
        const float py = std::max(origin.y + 3.0f,
                                  std::min(tick_y - text_size.y * 0.5f,
                                           origin.y + size.y - text_size.y - 3.0f));
        draw_list->AddText(ImVec2(origin.x + 8.0f, py), text_color, text);
    }
}

void draw_hover_value(ImDrawList *draw_list,
                      const ImVec2 &origin,
                      const ImVec2 &size,
                      const PlotView &view,
                      const char *unit,
                      int decimals)
{
    if (!ImGui::IsItemHovered()) {
        return;
    }
    const ImVec2 mouse = ImGui::GetIO().MousePos;
    if (mouse.x < origin.x || mouse.x > origin.x + size.x ||
        mouse.y < origin.y || mouse.y > origin.y + size.y) {
        return;
    }

    const double fx = clamp01((mouse.x - origin.x) / size.x);
    const double fy = clamp01((mouse.y - origin.y) / size.y);
    const double x = view.x_min + fx * std::max(view.x_max - view.x_min, 1.0);
    const double y = view.y_max - fy * std::max(view.y_max - view.y_min, 1.0);
    char text[96];
    if (decimals > 0) {
        std::snprintf(text, sizeof(text), "x=%.0f  y=%.*f%s", x, decimals, y, unit);
    } else {
        std::snprintf(text, sizeof(text), "x=%.0f  y=%.0f%s", x, y, unit);
    }
    const ImVec2 text_pos(mouse.x + 12.0f, mouse.y + 10.0f);
    const ImVec2 text_size = ImGui::CalcTextSize(text);
    draw_list->AddRectFilled(text_pos,
                             ImVec2(text_pos.x + text_size.x + 8.0f, text_pos.y + text_size.y + 6.0f),
                             IM_COL32(7, 10, 11, 230),
                             3.0f);
    draw_list->AddText(ImVec2(text_pos.x + 4.0f, text_pos.y + 3.0f),
                       IM_COL32(230, 240, 240, 255),
                       text);
}

void draw_channel_legend()
{
    ImGui::TextDisabled("Channels:");
    ImGui::SameLine();
    for (std::size_t ch = 0; ch < dfone::kIqChannelCount; ++ch) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(kChannelColors[ch]));
        ImGui::Text("CH%zu", ch);
        ImGui::PopStyleColor();
        if (ch + 1 < dfone::kIqChannelCount) {
            ImGui::SameLine();
        }
    }
}

bool draw_plot_header(const char *title, const PlotView &view, const char *unit, int decimals)
{
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(title);
    ImGui::SameLine();
    const bool reset_clicked = ImGui::SmallButton("Reset View");

    char range_text[160];
    if (decimals > 0) {
        std::snprintf(range_text,
                      sizeof(range_text),
                      "x:[%.0f, %.0f]   y:[%.*f%s, %.*f%s]",
                      view.x_min,
                      view.x_max,
                      decimals,
                      view.y_min,
                      unit,
                      decimals,
                      view.y_max,
                      unit);
    } else {
        std::snprintf(range_text,
                      sizeof(range_text),
                      "x:[%.0f, %.0f]   y:[%.0f%s, %.0f%s]",
                      view.x_min,
                      view.x_max,
                      view.y_min,
                      unit,
                      view.y_max,
                      unit);
    }

    ImGui::TextDisabled("wheel: zoom | left-drag: pan | double-click: reset");
    ImGui::SameLine();
    ImGui::TextDisabled("%s", range_text);
    ImGui::Spacing();
    return reset_clicked;
}

void draw_waveform_plot(const char *label, const dfone::IqAnalysis &iq, bool imag)
{
    ImGui::PushID(label);
    ImGui::PushID(imag ? "q" : "i");
    const std::string title = std::string(label) + (imag ? " Q" : " I");
    if (!iq.valid) {
        ImGui::TextUnformatted(title.c_str());
        ImGui::TextDisabled("No IQ data captured yet");
        ImGui::PopID();
        ImGui::PopID();
        return;
    }

    constexpr std::size_t kMaxDrawPoints = 2400;
    float min_y = 0.0f;
    float max_y = 0.0f;
    bool have_samples = false;
    std::size_t plot_count = 0;
    for (std::size_t ch = 0; ch < dfone::kIqChannelCount; ++ch) {
        const auto &src = imag ? iq.q[ch] : iq.i[ch];
        const std::size_t count = std::min(iq.plot_samples, src.size());
        plot_count = std::max(plot_count, count);
        for (std::size_t i = 0; i < count; ++i) {
            const float v = src[i];
            if (!have_samples) {
                min_y = v;
                max_y = v;
                have_samples = true;
            } else {
                min_y = std::min(min_y, v);
                max_y = std::max(max_y, v);
            }
        }
    }

    if (!have_samples) {
        ImGui::TextUnformatted(title.c_str());
        ImGui::TextDisabled("No plottable IQ samples");
        ImGui::PopID();
        ImGui::PopID();
        return;
    }

    static std::unordered_map<std::string, PlotView> views;
    const std::string view_key = std::string(label) + (imag ? ":Q" : ":I");
    PlotView &view = views[view_key];
    constexpr double kIqDefaultMin = -8192.0;
    constexpr double kIqDefaultMax = 8192.0;
    constexpr double kIqViewMin = kIqDefaultMin;
    constexpr double kIqViewMax = kIqDefaultMax;
    if (!view.initialized || view.sample_count != plot_count ||
        view.data_min_y != kIqDefaultMin || view.data_max_y != kIqDefaultMax) {
        reset_plot_view_fixed_y(view, plot_count, kIqDefaultMin, kIqDefaultMax);
    }

    if (draw_plot_header(title.c_str(), view, "", 0)) {
        reset_plot_view_fixed_y(view, plot_count, kIqDefaultMin, kIqDefaultMax);
    }

    const ImVec2 canvas_size(ImGui::GetContentRegionAvail().x, 180.0f);
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    ImDrawList *draw_list = ImGui::GetWindowDrawList();
    ImGui::InvisibleButton("canvas", canvas_size);
    const bool hovered = ImGui::IsItemHovered();
    const bool active = ImGui::IsItemActive();
    ImGuiIO &io = ImGui::GetIO();

    if (hovered && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
        reset_plot_view_fixed_y(view, plot_count, kIqDefaultMin, kIqDefaultMax);
    }
    if (hovered && io.MouseWheel != 0.0f) {
        const ImVec2 mouse = io.MousePos;
        const double fx = clamp01((mouse.x - origin.x) / canvas_size.x);
        const double fy = clamp01((mouse.y - origin.y) / canvas_size.y);
        const double zoom = io.MouseWheel > 0.0f ? 0.82 : 1.22;

        const double x_range = std::max(view.x_max - view.x_min, 1.0);
        const double y_range = std::max(view.y_max - view.y_min, 1.0);
        const double x_at_mouse = view.x_min + fx * x_range;
        const double y_at_mouse = view.y_max - fy * y_range;
        const double new_x_range = std::max(1.0, x_range * zoom);
        const double new_y_range = std::max(1.0, y_range * zoom);

        view.x_min = x_at_mouse - fx * new_x_range;
        view.x_max = view.x_min + new_x_range;
        view.y_max = y_at_mouse + fy * new_y_range;
        view.y_min = view.y_max - new_y_range;
        clamp_x_view(view, plot_count);
        clamp_y_view(view, kIqViewMin, kIqViewMax);
    }
    if (active && ImGui::IsMouseDragging(ImGuiMouseButton_Left, 0.0f)) {
        const ImVec2 delta = io.MouseDelta;
        const double x_range = std::max(view.x_max - view.x_min, 1.0);
        const double y_range = std::max(view.y_max - view.y_min, 1.0);
        const double dx = static_cast<double>(delta.x) / std::max(canvas_size.x, 1.0f) * x_range;
        const double dy = static_cast<double>(delta.y) / std::max(canvas_size.y, 1.0f) * y_range;
        view.x_min -= dx;
        view.x_max -= dx;
        view.y_min += dy;
        view.y_max += dy;
        clamp_x_view(view, plot_count);
        clamp_y_view(view, kIqViewMin, kIqViewMax);
    }

    draw_list->AddRectFilled(origin,
                             ImVec2(origin.x + canvas_size.x, origin.y + canvas_size.y),
                             IM_COL32(16, 22, 23, 255));
    draw_plot_grid(draw_list, origin, canvas_size);
    draw_y_axis_labels(draw_list, origin, canvas_size, view, "", 0);

    draw_list->PushClipRect(origin,
                            ImVec2(origin.x + canvas_size.x, origin.y + canvas_size.y),
                            true);
    for (std::size_t ch = 0; ch < dfone::kIqChannelCount; ++ch) {
        const auto &series = imag ? iq.q[ch] : iq.i[ch];
        const std::size_t count = std::min(iq.plot_samples, series.size());
        if (count < 2) {
            continue;
        }
        const std::size_t first = static_cast<std::size_t>(std::max(0.0, std::floor(view.x_min)));
        const std::size_t last = std::min(count - 1, static_cast<std::size_t>(std::ceil(view.x_max)));
        if (last <= first) {
            continue;
        }
        const std::size_t visible_count = last - first + 1;
        const std::size_t step = std::max<std::size_t>(1, visible_count / kMaxDrawPoints);
        std::size_t prev = first;
        for (std::size_t i = first + step; i <= last; i += step) {
            draw_list->AddLine(map_plot_point_view(origin, canvas_size, static_cast<double>(prev), series[prev], view),
                               map_plot_point_view(origin, canvas_size, static_cast<double>(i), series[i], view),
                               kChannelColors[ch],
                               1.2f);
            prev = i;
        }
        if (prev != last) {
            draw_list->AddLine(map_plot_point_view(origin, canvas_size, static_cast<double>(prev), series[prev], view),
                               map_plot_point_view(origin, canvas_size, static_cast<double>(last), series[last], view),
                               kChannelColors[ch],
                               1.2f);
        }
    }
    const ImVec2 zero = map_plot_point_view(origin, canvas_size, view.x_min, 0.0, view);
    if (zero.y >= origin.y && zero.y <= origin.y + canvas_size.y) {
        draw_list->AddLine(ImVec2(origin.x, zero.y),
                           ImVec2(origin.x + canvas_size.x, zero.y),
                           IM_COL32(120, 138, 138, 180));
    }
    draw_list->PopClipRect();
    draw_hover_value(draw_list, origin, canvas_size, view, "", 0);
    ImGui::Dummy(ImVec2(0.0f, 10.0f));
    ImGui::PopID();
    ImGui::PopID();
}

void draw_phase_tracking_plot(const char *label, const dfone::IqAnalysis &iq)
{
    ImGui::PushID(label);
    ImGui::PushID("phase");
    const std::string title = std::string(label) + " Phase vs CH0";
    if (!iq.valid || iq.segments == 0 || iq.phase_deg.empty()) {
        ImGui::TextUnformatted(title.c_str());
        ImGui::TextDisabled("No phase segments available");
        ImGui::PopID();
        ImGui::PopID();
        return;
    }

    constexpr std::size_t kMaxDrawPoints = 2400;
    float min_y = 0.0f;
    float max_y = 0.0f;
    bool have_samples = false;
    std::size_t plot_count = 0;
    const std::size_t channel_count = std::min<std::size_t>(dfone::kIqChannelCount, iq.phase_deg.size());
    for (std::size_t ch = 0; ch < channel_count; ++ch) {
        const auto &series = iq.phase_deg[ch];
        plot_count = std::max(plot_count, series.size());
        for (const float v : series) {
            if (!have_samples) {
                min_y = v;
                max_y = v;
                have_samples = true;
            } else {
                min_y = std::min(min_y, v);
                max_y = std::max(max_y, v);
            }
        }
    }

    if (!have_samples) {
        ImGui::TextUnformatted(title.c_str());
        ImGui::TextDisabled("No plottable phase samples");
        ImGui::PopID();
        ImGui::PopID();
        return;
    }

    static std::unordered_map<std::string, PlotView> views;
    const std::string view_key = std::string(label) + ":phase";
    PlotView &view = views[view_key];
    constexpr double kPhaseMin = -180.0;
    constexpr double kPhaseMax = 180.0;
    if (!view.initialized || view.sample_count != plot_count ||
        plot_data_bounds_changed(view, min_y, max_y)) {
        reset_plot_view_auto_y(view, plot_count, min_y, max_y, kPhaseMin, kPhaseMax);
    }

    if (draw_plot_header(title.c_str(), view, " deg", 1)) {
        reset_plot_view_auto_y(view, plot_count, min_y, max_y, kPhaseMin, kPhaseMax);
    }

    const ImVec2 canvas_size(ImGui::GetContentRegionAvail().x, 170.0f);
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    ImDrawList *draw_list = ImGui::GetWindowDrawList();
    ImGui::InvisibleButton("phase_canvas", canvas_size);
    const bool hovered = ImGui::IsItemHovered();
    const bool active = ImGui::IsItemActive();
    ImGuiIO &io = ImGui::GetIO();

    if (hovered && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
        reset_plot_view_auto_y(view, plot_count, min_y, max_y, kPhaseMin, kPhaseMax);
    }
    if (hovered && io.MouseWheel != 0.0f) {
        const ImVec2 mouse = io.MousePos;
        const double fx = clamp01((mouse.x - origin.x) / canvas_size.x);
        const double fy = clamp01((mouse.y - origin.y) / canvas_size.y);
        const double zoom = io.MouseWheel > 0.0f ? 0.82 : 1.22;
        const double x_range = std::max(view.x_max - view.x_min, 1.0);
        const double y_range = std::max(view.y_max - view.y_min, 1.0);
        const double x_at_mouse = view.x_min + fx * x_range;
        const double y_at_mouse = view.y_max - fy * y_range;
        const double new_x_range = std::max(1.0, x_range * zoom);
        const double new_y_range = std::max(1.0, y_range * zoom);

        view.x_min = x_at_mouse - fx * new_x_range;
        view.x_max = view.x_min + new_x_range;
        view.y_max = y_at_mouse + fy * new_y_range;
        view.y_min = view.y_max - new_y_range;
        clamp_x_view(view, plot_count);
        clamp_y_view(view, kPhaseMin, kPhaseMax);
    }
    if (active && ImGui::IsMouseDragging(ImGuiMouseButton_Left, 0.0f)) {
        const ImVec2 delta = io.MouseDelta;
        const double x_range = std::max(view.x_max - view.x_min, 1.0);
        const double y_range = std::max(view.y_max - view.y_min, 1.0);
        const double dx = static_cast<double>(delta.x) / std::max(canvas_size.x, 1.0f) * x_range;
        const double dy = static_cast<double>(delta.y) / std::max(canvas_size.y, 1.0f) * y_range;
        view.x_min -= dx;
        view.x_max -= dx;
        view.y_min += dy;
        view.y_max += dy;
        clamp_x_view(view, plot_count);
        clamp_y_view(view, kPhaseMin, kPhaseMax);
    }

    draw_list->AddRectFilled(origin,
                             ImVec2(origin.x + canvas_size.x, origin.y + canvas_size.y),
                             IM_COL32(16, 22, 23, 255));
    draw_plot_grid(draw_list, origin, canvas_size);
    draw_y_axis_labels(draw_list, origin, canvas_size, view, " deg", 0);

    draw_list->PushClipRect(origin,
                            ImVec2(origin.x + canvas_size.x, origin.y + canvas_size.y),
                            true);
    const ImVec2 zero = map_plot_point_view(origin, canvas_size, view.x_min, 0.0, view);
    if (zero.y >= origin.y && zero.y <= origin.y + canvas_size.y) {
        draw_list->AddLine(ImVec2(origin.x, zero.y),
                           ImVec2(origin.x + canvas_size.x, zero.y),
                           IM_COL32(120, 138, 138, 180));
    }

    for (std::size_t ch = 0; ch < channel_count; ++ch) {
        const auto &series = iq.phase_deg[ch];
        if (series.size() < 2) {
            continue;
        }
        const std::size_t first = static_cast<std::size_t>(std::max(0.0, std::floor(view.x_min)));
        const std::size_t last = std::min(series.size() - 1, static_cast<std::size_t>(std::ceil(view.x_max)));
        if (last <= first) {
            continue;
        }
        const std::size_t visible_count = last - first + 1;
        const std::size_t step = std::max<std::size_t>(1, visible_count / kMaxDrawPoints);
        std::size_t prev = first;
        for (std::size_t i = first + step; i <= last; i += step) {
            draw_list->AddLine(map_plot_point_view(origin, canvas_size, static_cast<double>(prev), series[prev], view),
                               map_plot_point_view(origin, canvas_size, static_cast<double>(i), series[i], view),
                               kChannelColors[ch],
                               1.2f);
            prev = i;
        }
        if (prev != last) {
            draw_list->AddLine(map_plot_point_view(origin, canvas_size, static_cast<double>(prev), series[prev], view),
                               map_plot_point_view(origin, canvas_size, static_cast<double>(last), series[last], view),
                               kChannelColors[ch],
                               1.2f);
        }
    }
    draw_list->PopClipRect();

    draw_hover_value(draw_list, origin, canvas_size, view, " deg", 1);
    ImGui::Dummy(ImVec2(0.0f, 10.0f));
    ImGui::PopID();
    ImGui::PopID();
}

void draw_iq_analysis(const char *label, const dfone::IqAnalysis &iq)
{
    ImGui::Text("%s", label);
    if (iq.valid) {
        ImGui::SameLine();
        ImGui::TextDisabled("frames=%zu plot=%zu segments=%zu", iq.frames, iq.plot_samples, iq.segments);
    }
    draw_channel_legend();
    ImGui::Spacing();
    draw_waveform_plot(label, iq, false);
    draw_waveform_plot(label, iq, true);
    draw_phase_tracking_plot(label, iq);
}

dfone::IqAnalysis build_switch_phase_delta_analysis(const dfone::IqAnalysis &internal_iq,
                                                    const dfone::IqAnalysis &external_iq)
{
    dfone::IqAnalysis out;
    if (!internal_iq.valid || !external_iq.valid ||
        internal_iq.phase_deg.empty() || external_iq.phase_deg.empty()) {
        out.error = "internal/external phase data is not available";
        return out;
    }

    const std::size_t channel_count = std::min(internal_iq.phase_deg.size(), external_iq.phase_deg.size());
    const std::size_t segment_count = std::min(internal_iq.segments, external_iq.segments);
    if (channel_count == 0 || segment_count == 0) {
        out.error = "internal/external phase segments are empty";
        return out;
    }

    out.valid = true;
    out.frames = segment_count;
    out.plot_samples = segment_count;
    out.segments = segment_count;
    out.segment_len = std::min(internal_iq.segment_len, external_iq.segment_len);
    out.phase_deg.assign(channel_count, std::vector<float>(segment_count));
    for (std::size_t ch = 0; ch < channel_count; ++ch) {
        const auto &internal_phase = internal_iq.phase_deg[ch];
        const auto &external_phase = external_iq.phase_deg[ch];
        const std::size_t count = std::min({segment_count, internal_phase.size(), external_phase.size()});
        for (std::size_t seg = 0; seg < count; ++seg) {
            out.phase_deg[ch][seg] =
                static_cast<float>(wrap_degrees(static_cast<double>(external_phase[seg]) -
                                                static_cast<double>(internal_phase[seg])));
        }
    }
    return out;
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
                         ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);

        ImGui::Text("DFONE SDR Console");
        ImGui::Separator();
        draw_status_bar(runtime);
        ImGui::Separator();

        ImGui::Columns(2, "main_columns", false);
        ImGui::SetColumnWidth(0, 410.0f);

        ImGui::BeginChild("connection_panel", ImVec2(0, 0), true);
        ImGui::Text("Connection");
        ImGui::InputText("Device IP", model.device_ip, sizeof(model.device_ip));
        ImGui::InputInt("Command Port", &model.command_port);
        ImGui::InputInt("Data Port", &model.data_port);

        bool busy = false;
        bool connected = false;
        {
            std::lock_guard<std::mutex> lock(runtime.mutex);
            busy = runtime.busy;
            connected = runtime.connected;
        }

        if (ImGui::Button(connected ? "Reconnect" : "Connect", ImVec2(130, 0)) && !busy) {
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
        ImGui::SameLine();
        if (ImGui::Button("Disconnect", ImVec2(130, 0)) && !busy) {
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

        ImGui::Spacing();
        ImGui::Text("RF Configuration");
        if (ImGui::Button("Configure ADF4002", ImVec2(190, 0)) && !busy && connected) {
            start_host_worker(runtime, "Configuring ADF4002", [](dfone::DfOneHost &host,
                                                                 std::string &error) {
                if (!host.configure_adf4002()) {
                    error = "configure ADF4002 failed";
                    return false;
                }
                return true;
            });
        }
        if (ImGui::Combo("Reference Clock", &model.ref_clock_source,
                         "Default\0External\0Source 2\0Source 3\0")) {
            model.ref_clock_source = std::max(0, std::min(3, model.ref_clock_source));
            if (!busy && connected) {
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
            if (!busy && connected) {
                const std::uint32_t value =
                    static_cast<std::uint32_t>(std::llround(model.sample_rate_msps * 1.0e6));
                start_host_worker(runtime, "Setting sample rate", [value](dfone::DfOneHost &host,
                                                                          std::string &error) {
                    if (!host.set_sample_rate(value)) {
                        error = "set sample rate failed";
                        return false;
                    }
                    return true;
                });
            }
        }
        if (input_double_commit("RX LO MHz", &model.rx_lo_mhz)) {
            if (model.rx_lo_mhz < 0.0) {
                model.rx_lo_mhz = 0.0;
            }
            if (!busy && connected) {
                const std::uint64_t value = static_cast<std::uint64_t>(std::llround(model.rx_lo_mhz * 1.0e6));
                start_host_worker(runtime, "Setting RX LO", [value](dfone::DfOneHost &host,
                                                                    std::string &error) {
                    if (!host.set_rx_lo_frequency(value)) {
                        error = "set RX LO failed";
                        return false;
                    }
                    return true;
                });
            }
        }
        if (input_double_commit("TX LO MHz", &model.tx_lo_mhz)) {
            if (model.tx_lo_mhz < 0.0) {
                model.tx_lo_mhz = 0.0;
            }
            if (!busy && connected) {
                const std::uint64_t value = static_cast<std::uint64_t>(std::llround(model.tx_lo_mhz * 1.0e6));
                start_host_worker(runtime, "Setting TX LO", [value](dfone::DfOneHost &host,
                                                                    std::string &error) {
                    if (!host.set_tx_lo_frequency(value)) {
                        error = "set TX LO failed";
                        return false;
                    }
                    return true;
                });
            }
        }
        if (input_int_commit("RX Gain dB", &model.rx_gain_db)) {
            model.rx_gain_db = std::max(0, std::min(76, model.rx_gain_db));
            if (!busy && connected) {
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
        if (input_int_commit("TX Atten dB", &model.tx_atten_db)) {
            model.tx_atten_db = std::max(0, std::min(60, model.tx_atten_db));
            if (!busy && connected) {
                const std::uint32_t value = static_cast<std::uint32_t>(model.tx_atten_db);
                start_host_worker(runtime, "Setting TX attenuation", [value](dfone::DfOneHost &host,
                                                                             std::string &error) {
                    if (!host.set_tx_attenuation(value)) {
                        error = "set TX attenuation failed";
                        return false;
                    }
                    return true;
                });
            }
        }
        if (ImGui::Combo("TX Cal Source", &model.tx_cal_source, "ZC Sequence\0Tone\0")) {
            model.tx_cal_source = model.tx_cal_source != 0 ? 1 : 0;
            if (!busy && connected) {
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
        ImGui::EndChild();

        ImGui::NextColumn();
        ImGui::BeginChild("operation_panel", ImVec2(0, 0), true);
        ImGui::Text("Capture");
        ImGui::InputText("Calibration Table", model.calibration_table_path, sizeof(model.calibration_table_path));
        std::size_t table_count = 0;
        {
            std::lock_guard<std::mutex> lock(runtime.mutex);
            table_count = runtime.calibration_entry_count;
        }
        ImGui::TextDisabled("Calibration table entries: %zu", table_count);
        if (ImGui::Button("Load Calibration Table", ImVec2(220, 0)) && !busy && connected) {
            const GuiModel snapshot = model;
            start_worker(runtime, "Loading calibration table", [snapshot, &runtime](std::string &error) {
                dfone::DfOneHost *host = nullptr;
                {
                    std::lock_guard<std::mutex> lock(runtime.mutex);
                    host = runtime.host.get();
                }
                if (!host) {
                    error = "not connected";
                    return false;
                }
                if (!host->load_calibration_table(snapshot.calibration_table_path)) {
                    error = "load calibration table failed";
                    return false;
                }
                {
                    std::lock_guard<std::mutex> lock(runtime.mutex);
                    runtime.calibration_entry_count = host->calibration_entry_count();
                }
                return true;
            });
        }
        ImGui::SameLine();
        if (ImGui::Button("Save Calibration Table", ImVec2(220, 0)) && !busy && connected) {
            const GuiModel snapshot = model;
            start_worker(runtime, "Saving calibration table", [snapshot, &runtime](std::string &error) {
                dfone::DfOneHost *host = nullptr;
                {
                    std::lock_guard<std::mutex> lock(runtime.mutex);
                    host = runtime.host.get();
                }
                if (!host) {
                    error = "not connected";
                    return false;
                }
                if (!host->save_calibration_table(snapshot.calibration_table_path)) {
                    error = "save calibration table failed";
                    return false;
                }
                {
                    std::lock_guard<std::mutex> lock(runtime.mutex);
                    runtime.calibration_entry_count = host->calibration_entry_count();
                }
                return true;
            });
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("Factory Calibration");
        ImGui::TextDisabled("70 MHz -> 6 GHz, 1 MHz step. Updates calibration table only; IQ files are not written.");
        ImGui::InputInt("Factory Frames", &model.factory_cal_samples);
        if (model.factory_cal_samples < 2) {
            model.factory_cal_samples = 2;
        }
        if (ImGui::Button("Start Factory Calibration", ImVec2(240, 0)) && !busy && connected) {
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
                if (snapshot.calibration_table_path[0] == '\0') {
                    error = "calibration table path is empty";
                    return false;
                }

                constexpr int total =
                    static_cast<int>((kFactoryCalEndHz - kFactoryCalStartHz) / kFactoryCalStepHz) + 1;
                {
                    std::lock_guard<std::mutex> lock(runtime.mutex);
                    runtime.factory_cal_running = true;
                    runtime.factory_cal_cancel = false;
                    runtime.factory_cal_step = 0;
                    runtime.factory_cal_total = total;
                    runtime.factory_cal_freq_hz = kFactoryCalStartHz;
                }

                dfone::StreamConfig config = make_stream_config(snapshot);
                dfone::CaptureRequest request = make_capture_request(snapshot);
                request.sample_count = static_cast<std::size_t>(snapshot.factory_cal_samples);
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

                    const std::uint64_t freq = kFactoryCalStartHz +
                                               static_cast<std::uint64_t>(idx) * kFactoryCalStepHz;
                    {
                        std::lock_guard<std::mutex> lock(runtime.mutex);
                        runtime.factory_cal_freq_hz = freq;
                    }

                    if (!host->tune_lo_frequency(freq)) {
                        error = "tune LO failed during factory calibration";
                        ok = false;
                        break;
                    }
                    if (!host->run_calibration_once(request)) {
                        error = "calibration failed during factory calibration";
                        ok = false;
                        break;
                    }

                    completed = idx + 1;
                    {
                        std::lock_guard<std::mutex> lock(runtime.mutex);
                        runtime.factory_cal_step = completed;
                        runtime.calibration_entry_count = host->calibration_entry_count();
                    }

                    if ((completed % kFactoryCalSaveEvery) == 0 || completed == total) {
                        if (!host->save_calibration_table(snapshot.calibration_table_path)) {
                            error = "save calibration table failed during factory calibration";
                            ok = false;
                            break;
                        }
                    }
                }

                if (completed > 0 && !host->save_calibration_table(snapshot.calibration_table_path)) {
                    error = "save calibration table failed during factory calibration";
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
            ImGui::SameLine();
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

        ImGui::Separator();
        ImGui::InputText("Output Path", model.output_path, sizeof(model.output_path));
        ImGui::InputInt("Save Frames", &model.capture_samples);
        if (model.capture_samples < 0) {
            model.capture_samples = 0;
        }
        ImGui::InputInt("Plot Samples", &model.plot_samples);
        if (model.plot_samples < 1) {
            model.plot_samples = 1;
        }
        ImGui::InputInt("Segment Len", &model.segment_len);
        if (model.segment_len < 1) {
            model.segment_len = 1;
        }

        if (ImGui::Button("Calibration Mode Capture", ImVec2(220, 0)) && !busy && connected) {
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
                if (snapshot.calibration_table_path[0] != '\0' &&
                    !host->save_calibration_table(snapshot.calibration_table_path)) {
                    error = "save calibration table failed";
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
        ImGui::SameLine();
        if (ImGui::Button("Normal Sync Capture", ImVec2(190, 0)) && !busy && connected) {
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
                if (snapshot.calibration_table_path[0] != '\0' &&
                    !host->load_calibration_table(snapshot.calibration_table_path)) {
                    error = "load calibration table failed";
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
        ImGui::SameLine();
        if (ImGui::Button("Uncorrected IQ Capture", ImVec2(210, 0)) && !busy && connected) {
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

        ImGui::Spacing();
        ImGui::Text("Last Capture");
        dfone::CalibrationEntry cal_snapshot;
        std::shared_ptr<const dfone::IqAnalysis> internal_analysis;
        std::shared_ptr<const dfone::IqAnalysis> external_analysis;
        std::shared_ptr<const dfone::IqAnalysis> normal_analysis;
        std::shared_ptr<const dfone::IqAnalysis> uncorrected_analysis;
        {
            std::lock_guard<std::mutex> lock(runtime.mutex);
            cal_snapshot = runtime.last_calibration;
            internal_analysis = runtime.internal_analysis;
            external_analysis = runtime.external_analysis;
            normal_analysis = runtime.normal_analysis;
            uncorrected_analysis = runtime.uncorrected_analysis;
        }
        ImGui::Text("sample_rate=%u  rx_lo=%llu",
                    cal_snapshot.key.sample_rate_hz,
                    static_cast<unsigned long long>(cal_snapshot.key.rx_lo_hz));
        ImGui::Separator();

        if (ImGui::BeginTabBar("iq_tabs")) {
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
            if (ImGui::BeginTabItem("Normal IQ")) {
                ImGui::BeginChild("normal_iq_scroll", ImVec2(0, 0), false);
                draw_iq_analysis("Synchronized IQ", normal_analysis ? *normal_analysis : dfone::IqAnalysis{});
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
        }
        ImGui::EndChild();

        ImGui::Columns(1);
        ImGui::End();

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
