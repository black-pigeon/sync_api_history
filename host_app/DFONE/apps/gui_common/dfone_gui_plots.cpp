#include "dfone_gui_common.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <unordered_map>

namespace dfone_gui {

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
    constexpr double kIqDefaultMin = -4096.0;
    constexpr double kIqDefaultMax = 4096.0;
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

void draw_x_axis_labels(ImDrawList *draw_list,
                        const ImVec2 &origin,
                        const ImVec2 &size,
                        const PlotView &view,
                        const char *unit,
                        int decimals)
{
    const ImU32 text_color = IM_COL32(180, 205, 205, 255);
    for (int i = 0; i <= 4; ++i) {
        const double x = view.x_min + (view.x_max - view.x_min) * static_cast<double>(i) / 4.0;
        const float tick_x = origin.x + size.x * static_cast<float>(i) / 4.0f;
        char text[64];
        if (decimals > 0) {
            std::snprintf(text, sizeof(text), "%.*f%s", decimals, x, unit);
        } else {
            std::snprintf(text, sizeof(text), "%.0f%s", x, unit);
        }
        const ImVec2 text_size = ImGui::CalcTextSize(text);
        const float px = std::max(origin.x + 3.0f,
                                  std::min(tick_x - text_size.x * 0.5f,
                                           origin.x + size.x - text_size.x - 3.0f));
        draw_list->AddText(ImVec2(px, origin.y + size.y - text_size.y - 4.0f), text_color, text);
    }
}

void draw_doa_spectrum_plot(const char *label, const dfone::DoaResult &result)
{
    ImGui::PushID(label);
    ImGui::TextUnformatted(label);
    if (!result.valid || result.angles_deg.empty() ||
        result.angles_deg.size() != result.spectrum_db.size()) {
        ImGui::TextDisabled("No DOA result available");
        ImGui::PopID();
        return;
    }

    double min_db = 0.0;
    double max_db = 0.0;
    bool have = false;
    for (const double v : result.spectrum_db) {
        if (!have) {
            min_db = v;
            max_db = v;
            have = true;
        } else {
            min_db = std::min(min_db, v);
            max_db = std::max(max_db, v);
        }
    }
    min_db = std::max(-80.0, std::floor(min_db / 10.0) * 10.0);
    max_db = std::max(0.0, std::ceil(max_db));
    if (max_db - min_db < 10.0) {
        min_db = max_db - 10.0;
    }

    PlotView view;
    view.initialized = true;
    view.sample_count = result.angles_deg.size();
    view.data_min_y = min_db;
    view.data_max_y = max_db;
    view.x_min = result.angles_deg.front();
    view.x_max = result.angles_deg.back();
    view.y_min = min_db;
    view.y_max = max_db;

    const ImVec2 canvas_size(ImGui::GetContentRegionAvail().x, 280.0f);
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    ImDrawList *draw_list = ImGui::GetWindowDrawList();
    ImGui::InvisibleButton("doa_canvas", canvas_size);

    draw_list->AddRectFilled(origin,
                             ImVec2(origin.x + canvas_size.x, origin.y + canvas_size.y),
                             IM_COL32(16, 22, 23, 255));
    draw_plot_grid(draw_list, origin, canvas_size);
    draw_y_axis_labels(draw_list, origin, canvas_size, view, " dB", 0);
    draw_x_axis_labels(draw_list, origin, canvas_size, view, " deg", 0);

    draw_list->PushClipRect(origin,
                            ImVec2(origin.x + canvas_size.x, origin.y + canvas_size.y),
                            true);
    for (std::size_t i = 1; i < result.angles_deg.size(); ++i) {
        draw_list->AddLine(map_plot_point_view(origin,
                                               canvas_size,
                                               result.angles_deg[i - 1],
                                               result.spectrum_db[i - 1],
                                               view),
                           map_plot_point_view(origin,
                                               canvas_size,
                                               result.angles_deg[i],
                                               result.spectrum_db[i],
                                               view),
                           IM_COL32(88, 210, 180, 255),
                           1.5f);
    }
    for (const auto &peak : result.peaks) {
        const ImVec2 p = map_plot_point_view(origin, canvas_size, peak.angle_deg, peak.value_db, view);
        draw_list->AddLine(ImVec2(p.x, origin.y),
                           ImVec2(p.x, origin.y + canvas_size.y),
                           IM_COL32(245, 166, 35, 190),
                           1.0f);
        draw_list->AddCircleFilled(p, 4.0f, IM_COL32(245, 166, 35, 255));
    }
    draw_list->PopClipRect();

    draw_hover_value(draw_list, origin, canvas_size, view, " dB", 1);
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

}  // namespace dfone_gui
