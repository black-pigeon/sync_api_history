#include "dfone_gui_common.hpp"

#include "dfone/internal/socket_compat.hpp"

#ifdef DFONE_FACTORY_MAINTENANCE
#include <openssl/evp.h>
#include <openssl/pem.h>
#endif

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <fstream>
#include <limits>
#include <sstream>
#include <unordered_map>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <netdb.h>
#include <sys/types.h>
#endif

namespace dfone_gui {

namespace {

constexpr int kBoardTcpTimeoutMs = 10000;
constexpr int kBoardFirmwareUpdateTimeoutMs = 30000;
constexpr std::size_t kBoardIdHexLength = 32U;

}  // namespace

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
    config.tx_cal_source = static_cast<std::uint32_t>(model.tx_cal_source != 0 ? 1 : 0);
    config.ref_clock_source = static_cast<std::uint32_t>(model.ref_clock_source & 0x3);
    config.rx_lo_hz = static_cast<std::uint64_t>(std::llround(model.rx_lo_mhz * 1.0e6));
    return config;
}

dfone::CaptureRequest make_capture_request(const GuiModel &model)
{
    dfone::CaptureRequest request;
    request.sample_count = static_cast<std::size_t>(model.capture_samples);
    request.output_path = model.output_path;
    request.save_to_file = model.save_capture_to_file;
    return request;
}

dfone::DoaConfig make_doa_config(const GuiModel &model)
{
    dfone::DoaConfig config;
    switch (model.doa_algorithm) {
    case 1:
        config.algorithm = dfone::DoaAlgorithm::kConventionalCircular;
        break;
    case 2:
        config.algorithm = dfone::DoaAlgorithm::kMusicCircular;
        break;
    case 3:
        config.algorithm = dfone::DoaAlgorithm::kCaponCircular;
        break;
    case 4:
        config.algorithm = dfone::DoaAlgorithm::kConventionalCustom;
        break;
    case 5:
        config.algorithm = dfone::DoaAlgorithm::kMusicCustom;
        break;
    case 6:
        config.algorithm = dfone::DoaAlgorithm::kCaponCustom;
        break;
    default:
        config.algorithm = dfone::DoaAlgorithm::kConventional;
        break;
    }
    config.center_freq_hz = model.doa_center_mhz * 1.0e6;
    config.element_spacing_m = model.doa_element_spacing_m;
    config.array_radius_m = model.doa_array_radius_m;
    config.angle_min_deg = model.doa_angle_min_deg;
    config.angle_max_deg = model.doa_angle_max_deg;
    config.angle_step_deg = model.doa_angle_step_deg;
    config.start_sample = static_cast<std::size_t>(std::max(0, model.doa_start_sample));
    config.sample_count = static_cast<std::size_t>(std::max(0, model.doa_sample_count));
    config.peak_count = static_cast<std::size_t>(std::max(1, model.doa_peak_count));
    config.signal_count = static_cast<std::size_t>(std::max(1, model.doa_signal_count));
    config.remove_dc = model.doa_remove_dc;
    config.normalize_channels = model.doa_normalize_channels;
    for (std::size_t ch = 0; ch < dfone::kIqChannelCount; ++ch) {
        config.enabled_channels[ch] = model.doa_enabled_channels[ch];
        config.custom_x_m[ch] = model.doa_custom_x_m[ch];
        config.custom_y_m[ch] = model.doa_custom_y_m[ch];
    }
    return config;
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

std::string path_for_input(const fs::path &path)
{
    std::error_code ec;
    const auto absolute_path = fs::absolute(path, ec);
    const auto &candidate = ec ? path : absolute_path;
    const auto cwd = fs::current_path(ec);
    if (!ec) {
        const auto relative_path = fs::relative(candidate, cwd, ec);
        if (!ec && !relative_path.empty()) {
            const auto rel = relative_path.generic_string();
            if (rel.rfind("..", 0) != 0) {
                return rel;
            }
        }
    }
    return candidate.generic_string();
}

void copy_path_to_buffer(const std::string &path, char *target, std::size_t target_size)
{
    if (!target || target_size == 0) {
        return;
    }
    std::snprintf(target, target_size, "%s", path.c_str());
}

bool is_existing_directory(const fs::path &path)
{
    std::error_code ec;
    return fs::is_directory(path, ec) && !ec;
}

fs::path nearest_existing_parent(fs::path path)
{
    while (!path.empty()) {
        if (is_existing_directory(path)) {
            return path;
        }
        const auto parent = path.parent_path();
        if (parent.empty() || parent == path) {
            break;
        }
        path = parent;
    }
    return {};
}

int existing_relative_prefix_count(const fs::path &root, const fs::path &relative_path)
{
    int count = 0;
    fs::path probe = root;
    for (const auto &part : relative_path) {
        if (part == "." || part.empty()) {
            continue;
        }
        if (part == "..") {
            return -1;
        }
        probe /= part;
        if (!is_existing_directory(probe)) {
            break;
        }
        ++count;
    }
    return count;
}

fs::path picker_start_dir_for_text(const char *current_text)
{
    std::error_code ec;
    const auto cwd = fs::current_path(ec);
    const fs::path fallback = ec ? fs::path(".") : cwd;
    const fs::path current_path(current_text ? current_text : "");
    if (current_path.empty()) {
        return fallback;
    }

    const fs::path base = current_path.has_parent_path()
                              ? current_path.parent_path()
                              : fs::path();
    if (base.empty()) {
        return fallback;
    }

    if (base.is_absolute()) {
        const auto exact = fs::absolute(base, ec);
        if (!ec && is_existing_directory(exact)) {
            return exact;
        }
        const auto parent = nearest_existing_parent(exact);
        return parent.empty() ? fallback : parent;
    }

    std::vector<fs::path> roots;
    for (fs::path root = fallback; !root.empty();) {
        roots.push_back(root);
        const auto parent = root.parent_path();
        if (parent.empty() || parent == root) {
            break;
        }
        root = parent;
    }

    for (const auto &root : roots) {
        const auto candidate = root / base;
        if (is_existing_directory(candidate)) {
            return candidate;
        }
    }

    int best_match = -1;
    fs::path best_dir;
    for (const auto &root : roots) {
        const int match = existing_relative_prefix_count(root, base);
        const auto candidate = nearest_existing_parent(root / base);
        if (!candidate.empty() && match > best_match) {
            best_match = match;
            best_dir = candidate;
        }
    }

    return best_dir.empty() ? fallback : best_dir;
}

void open_file_picker_for_current_text(FilePickerState &picker, const char *current_text)
{
    picker.current_dir = picker_start_dir_for_text(current_text);
    picker.error.clear();
}

void draw_file_picker_popup(const char *popup_id,
                            FilePickerState &state,
                            char *target,
                            std::size_t target_size)
{
    if (!ImGui::BeginPopupModal(popup_id, nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        return;
    }

    if (state.current_dir.empty()) {
        std::error_code ec;
        state.current_dir = fs::current_path(ec);
        if (ec) {
            state.current_dir = ".";
            state.error = ec.message();
        }
    } else if (!is_existing_directory(state.current_dir)) {
        const auto parent = nearest_existing_parent(state.current_dir);
        state.current_dir = parent.empty() ? fs::path(".") : parent;
    }

    ImGui::TextUnformatted("Current Directory");
    ImGui::TextWrapped("%s", state.current_dir.generic_string().c_str());
    if (ImGui::Button("Up", ImVec2(90, 0))) {
        const auto parent = state.current_dir.parent_path();
        if (!parent.empty()) {
            state.current_dir = parent;
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Use Current Text", ImVec2(150, 0))) {
        ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel", ImVec2(90, 0))) {
        ImGui::CloseCurrentPopup();
    }

    std::vector<fs::directory_entry> dirs;
    std::vector<fs::directory_entry> files;
    std::error_code ec;
    for (const auto &entry : fs::directory_iterator(state.current_dir, ec)) {
        std::error_code type_ec;
        if (entry.is_directory(type_ec)) {
            dirs.push_back(entry);
        } else if (!type_ec && entry.is_regular_file(type_ec)) {
            files.push_back(entry);
        }
    }
    if (ec) {
        state.error = ec.message();
    } else {
        state.error.clear();
    }

    auto by_name = [](const fs::directory_entry &a, const fs::directory_entry &b) {
        return a.path().filename().generic_string() < b.path().filename().generic_string();
    };
    std::sort(dirs.begin(), dirs.end(), by_name);
    std::sort(files.begin(), files.end(), by_name);

    ImGui::Separator();
    ImGui::BeginChild("applied_table_file_list", ImVec2(620, 360), true);
    for (const auto &dir : dirs) {
        const auto label = std::string("[") + dir.path().filename().generic_string() + "]";
        if (ImGui::Selectable(label.c_str(), false)) {
            state.current_dir = dir.path();
        }
    }
    for (const auto &file : files) {
        const auto name = file.path().filename().generic_string();
        if (ImGui::Selectable(name.c_str(), false)) {
            copy_path_to_buffer(path_for_input(file.path()), target, target_size);
            ImGui::CloseCurrentPopup();
        }
    }
    ImGui::EndChild();

    if (!state.error.empty()) {
        ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.25f, 1.0f),
                           "File browser error: %s",
                           state.error.c_str());
    }

    ImGui::EndPopup();
}

std::uint64_t mhz_to_hz(double mhz)
{
    if (mhz <= 0.0) {
        return 0;
    }
    return static_cast<std::uint64_t>(std::llround(mhz * kHzPerMhz));
}

std::string factory_cal_mhz_token(double mhz)
{
    char buf[64] = {};
    std::snprintf(buf, sizeof(buf), "%.6f", mhz);
    std::string token(buf);
    while (!token.empty() && token.back() == '0') {
        token.pop_back();
    }
    if (!token.empty() && token.back() == '.') {
        token.pop_back();
    }
    if (token.empty()) {
        token = "0";
    }
    std::replace(token.begin(), token.end(), '.', 'p');
    token += "MHz";
    return token;
}

const char *tx_cal_source_token(int source)
{
    return source != 0 ? "tone" : "zc";
}

const char *tx_cal_source_label(int source)
{
    return source != 0 ? "Tone" : "ZC Sequence";
}

void update_factory_calibration_table_path(GuiModel &model)
{
    const auto start = factory_cal_mhz_token(model.factory_cal_start_mhz);
    const auto end = factory_cal_mhz_token(model.factory_cal_end_mhz);
    const auto step = factory_cal_mhz_token(model.factory_cal_step_mhz);
    std::snprintf(model.factory_calibration_table_path,
                  sizeof(model.factory_calibration_table_path),
                  "dfone_calibration_%s_%s_%s_step%s.txt",
                  tx_cal_source_token(model.tx_cal_source),
                  start.c_str(),
                  end.c_str(),
                  step.c_str());
    std::snprintf(model.factory_rx_gain_table_path,
                  sizeof(model.factory_rx_gain_table_path),
                  "dfone_gain_%s_%s_%s_step%s.txt",
                  tx_cal_source_token(model.tx_cal_source),
                  start.c_str(),
                  end.c_str(),
                  step.c_str());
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

std::array<std::int16_t, dfone::kPhaseCompCount> add_phase_counts_local(
    const std::array<std::int16_t, dfone::kPhaseCompCount> &a,
    const std::array<std::int16_t, dfone::kPhaseCompCount> &b)
{
    std::array<std::int16_t, dfone::kPhaseCompCount> out{};
    for (std::size_t i = 0; i < out.size(); ++i) {
        out[i] = wrap_phase_counts_local(static_cast<std::int32_t>(a[i]) +
                                         static_cast<std::int32_t>(b[i]));
    }
    return out;
}

std::array<std::int16_t, dfone::kPhaseCompCount> circular_mean_phase_counts(
    const std::vector<std::array<std::int16_t, dfone::kPhaseCompCount>> &values)
{
    constexpr double kCountsToRad = 2.0 * 3.14159265358979323846 / 16384.0;
    constexpr double kRadToCounts = 16384.0 / (2.0 * 3.14159265358979323846);
    std::array<std::int16_t, dfone::kPhaseCompCount> out{};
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

void replace_all(std::string &text, const std::string &from, const std::string &to)
{
    std::size_t pos = 0;
    while ((pos = text.find(from, pos)) != std::string::npos) {
        text.replace(pos, from.size(), to);
        pos += to.size();
    }
}

std::string format_mhz_fixed(std::uint64_t hz)
{
    std::ostringstream oss;
    oss.setf(std::ios::fixed);
    oss.precision(6);
    oss << (static_cast<double>(hz) / 1.0e6);
    return oss.str();
}

std::uint32_t factory_calibration_atten_db_local(std::uint64_t freq_hz)
{
    if (freq_hz > 5'200'000'000ULL) {
        return 0;
    }
    if (freq_hz < 1'400'000'000ULL) {
        return 10;
    }
    if (freq_hz <= 2'200'000'000ULL) {
        return 8;
    }
    return 3;
}

std::uint32_t factory_calibration_atten_db_for_frequency(const GuiModel &model,
                                                         std::uint32_t sample_rate_hz,
                                                         std::uint64_t freq_hz)
{
    std::ifstream in(model.factory_rx_gain_table_path);
    if (!in) {
        return factory_calibration_atten_db_local(freq_hz);
    }

    bool found = false;
    std::uint64_t best_delta = std::numeric_limits<std::uint64_t>::max();
    std::uint32_t best_atten_db = factory_calibration_atten_db_local(freq_hz);
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') {
            continue;
        }

        std::istringstream row(line);
        std::uint32_t row_sample_rate = 0;
        std::uint64_t row_rx_hz = 0;
        std::uint32_t row_rx_gain_db = 0;
        std::uint32_t row_tx_atten_db = 0;
        std::uint32_t row_iq_peak_abs = 0;
        row >> row_sample_rate >> row_rx_hz >> row_rx_gain_db >>
            row_tx_atten_db >> row_iq_peak_abs;
        if (!row || row_sample_rate != sample_rate_hz) {
            continue;
        }

        const std::uint64_t delta = row_rx_hz > freq_hz ? row_rx_hz - freq_hz
                                                        : freq_hz - row_rx_hz;
        if (!found || delta < best_delta) {
            found = true;
            best_delta = delta;
            best_atten_db = row_tx_atten_db;
            if (delta == 0) {
                break;
            }
        }
    }

    return best_atten_db;
}

std::string shell_single_quote(const std::string &text)
{
    std::string quoted = "'";
    for (const char ch : text) {
        if (ch == '\'') {
            quoted += "'\\''";
        } else {
            quoted += ch;
        }
    }
    quoted += "'";
    return quoted;
}

std::string build_pluto_probe_command(const GuiModel &model)
{
    return "iio_attr -q -u " + shell_single_quote(std::string("ip:") + model.pluto_ip) +
           " -c ad9361-phy > /dev/null 2>&1";
}

struct SocketGuard {
    dfone::net::SocketHandle fd = dfone::net::kInvalidSocket;

    ~SocketGuard()
    {
        if (dfone::net::is_valid(fd)) {
            dfone::net::close_socket(fd);
        }
    }

    SocketGuard() = default;
    SocketGuard(const SocketGuard &) = delete;
    SocketGuard &operator=(const SocketGuard &) = delete;
};

bool send_all(dfone::net::SocketHandle fd, const void *data, std::size_t size, std::string &error)
{
    const char *ptr = static_cast<const char *>(data);
    std::size_t sent = 0;
    while (sent < size) {
        const int n = dfone::net::send_socket(fd, ptr + sent, size - sent);
        if (n < 0) {
            if (dfone::net::is_interrupted(dfone::net::last_error_code())) {
                continue;
            }
            error = std::string("send failed: ") + dfone::net::last_error_message();
            return false;
        }
        if (n == 0) {
            error = "send failed: connection closed";
            return false;
        }
        sent += static_cast<std::size_t>(n);
    }
    return true;
}

bool recv_all(dfone::net::SocketHandle fd, void *data, std::size_t size, std::string &error)
{
    char *ptr = static_cast<char *>(data);
    std::size_t received = 0;
    while (received < size) {
        const int n = dfone::net::recv_socket(fd, ptr + received, size - received);
        if (n < 0) {
            if (dfone::net::is_interrupted(dfone::net::last_error_code())) {
                continue;
            }
            error = std::string("receive failed: ") + dfone::net::last_error_message();
            return false;
        }
        if (n == 0) {
            error = "receive failed: connection closed";
            return false;
        }
        received += static_cast<std::size_t>(n);
    }
    return true;
}

bool recv_line(dfone::net::SocketHandle fd, std::string &line, std::size_t max_len, std::string &error)
{
    line.clear();
    while (line.size() < max_len) {
        char ch = '\0';
        const int n = dfone::net::recv_socket(fd, &ch, 1);
        if (n < 0) {
            if (dfone::net::is_interrupted(dfone::net::last_error_code())) {
                continue;
            }
            error = std::string("receive failed: ") + dfone::net::last_error_message();
            return false;
        }
        if (n == 0) {
            error = "receive failed: connection closed";
            return false;
        }
        if (ch == '\n') {
            return true;
        }
        if (ch != '\r') {
            line.push_back(ch);
        }
    }
    error = "response line is too long";
    return false;
}

bool read_file_bytes(const char *path, std::vector<std::uint8_t> &data, std::string &error)
{
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    if (!in) {
        error = std::string("open local file failed: ") + path;
        return false;
    }
    const std::streamoff size = in.tellg();
    if (size < 0) {
        error = "read local file size failed";
        return false;
    }
    if (static_cast<std::uint64_t>(size) > kMaxBoardCalibrationTableBytes) {
        error = "calibration table is too large for TCP transfer";
        return false;
    }
    data.resize(static_cast<std::size_t>(size));
    in.seekg(0, std::ios::beg);
    if (!data.empty() &&
        !in.read(reinterpret_cast<char *>(data.data()), static_cast<std::streamsize>(data.size()))) {
        error = "read local file failed";
        return false;
    }
    return true;
}

bool write_file_bytes(const char *path,
                      const std::vector<std::uint8_t> &data,
                      std::string &error)
{
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) {
        error = std::string("open local file for write failed: ") + path;
        return false;
    }
    if (!data.empty()) {
        out.write(reinterpret_cast<const char *>(data.data()),
                  static_cast<std::streamsize>(data.size()));
    }
    if (!out) {
        error = "write local file failed";
        return false;
    }
    return true;
}

bool connect_board_tcp_service(const char *host,
                               int port,
                               SocketGuard &socket,
                               std::string &error)
{
    if (!dfone::net::initialize_sockets()) {
        error = "initialize socket runtime failed";
        return false;
    }

    const int clamped_port = std::max(1, std::min(65535, port));
    struct addrinfo hints {};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    struct addrinfo *result = nullptr;
    const std::string port_text = std::to_string(clamped_port);
    const int rc = ::getaddrinfo(host, port_text.c_str(), &hints, &result);
    if (rc != 0) {
        error = std::string("resolve board TCP address failed: ") + gai_strerror(rc);
        return false;
    }

    for (struct addrinfo *rp = result; rp != nullptr; rp = rp->ai_next) {
        const auto fd = ::socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (!dfone::net::is_valid(fd)) {
            continue;
        }
        if (::connect(fd, rp->ai_addr, rp->ai_addrlen) == 0) {
            socket.fd = fd;
            dfone::net::set_socket_timeouts(socket.fd, kBoardTcpTimeoutMs);
            ::freeaddrinfo(result);
            return true;
        }
        dfone::net::close_socket(fd);
    }

    ::freeaddrinfo(result);
    error = std::string("connect board TCP service failed: ") + dfone::net::last_error_message();
    return false;
}

bool connect_board_calibration_service(const GuiModel &model, SocketGuard &socket, std::string &error)
{
    return connect_board_tcp_service(model.device_ip, model.board_calibration_port, socket, error);
}

#ifdef DFONE_FACTORY_MAINTENANCE
bool connect_board_hardware_auth_service(const GuiModel &model,
                                         SocketGuard &socket,
                                         std::string &error)
{
    return connect_board_tcp_service(model.device_ip, model.auth_tcp_port, socket, error);
}

bool connect_board_firmware_update_service(const GuiModel &model,
                                           SocketGuard &socket,
                                           std::string &error)
{
    if (!connect_board_tcp_service(model.device_ip, model.firmware_update_port, socket, error)) {
        return false;
    }
    dfone::net::set_socket_timeouts(socket.fd, kBoardFirmwareUpdateTimeoutMs);
    return true;
}

std::string normalize_hex_text(const std::string &text)
{
    std::string out;
    out.reserve(text.size());
    for (const unsigned char ch : text) {
        if (std::isxdigit(ch)) {
            out.push_back(static_cast<char>(std::tolower(ch)));
        }
    }
    return out;
}

bool is_even_hex_text(const std::string &text)
{
    if (text.empty() || (text.size() % 2U) != 0U) {
        return false;
    }
    return std::all_of(text.begin(), text.end(), [](const unsigned char ch) {
        return std::isxdigit(ch) != 0;
    });
}

std::string bytes_to_hex_text(const std::uint8_t *data, std::size_t size)
{
    static constexpr char kHex[] = "0123456789abcdef";
    std::string out;
    out.resize(size * 2U);
    for (std::size_t i = 0; i < size; ++i) {
        out[i * 2U] = kHex[(data[i] >> 4U) & 0x0fU];
        out[i * 2U + 1U] = kHex[data[i] & 0x0fU];
    }
    return out;
}

bool compute_board_id_text(const std::string &qspi_uid,
                           const std::string &zynqmp_dna,
                           std::string &board_id)
{
    EVP_MD_CTX *ctx = EVP_MD_CTX_new();
    if (!ctx) {
        return false;
    }

    std::uint8_t digest[EVP_MAX_MD_SIZE] = {};
    unsigned int digest_len = 0;
    const std::string material =
        "dfone-board-id-v1\nqspi_unique_id=" + qspi_uid +
        "\nzynqmp_dna=" + zynqmp_dna + "\n";

    const bool ok =
        EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr) == 1 &&
        EVP_DigestUpdate(ctx, material.data(), material.size()) == 1 &&
        EVP_DigestFinal_ex(ctx, digest, &digest_len) == 1 &&
        digest_len >= 16U;
    EVP_MD_CTX_free(ctx);
    if (!ok) {
        return false;
    }

    board_id = bytes_to_hex_text(digest, 16U);
    return board_id.size() == kBoardIdHexLength;
}

bool parse_key_value_text(const std::string &text,
                          std::unordered_map<std::string, std::string> &values)
{
    values.clear();
    std::istringstream input(text);
    std::string line;
    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        const auto first = line.find_first_not_of(" \t");
        if (first == std::string::npos || line[first] == '#') {
            continue;
        }
        const auto eq = line.find('=', first);
        if (eq == std::string::npos) {
            return false;
        }
        auto key = line.substr(first, eq - first);
        auto value = line.substr(eq + 1);
        const auto key_end = key.find_last_not_of(" \t");
        const auto value_first = value.find_first_not_of(" \t");
        const auto value_end = value.find_last_not_of(" \t");
        key = key_end == std::string::npos ? std::string{} : key.substr(0, key_end + 1);
        value = value_first == std::string::npos
                    ? std::string{}
                    : value.substr(value_first, value_end - value_first + 1);
        values[key] = value;
    }
    return true;
}

bool parse_board_key_text(const std::string &text,
                          std::string &board_id,
                          std::string &qspi_uid,
                          std::string &zynqmp_dna,
                          std::string &error)
{
    std::unordered_map<std::string, std::string> values;
    if (!parse_key_value_text(text, values)) {
        error = "board key response has invalid key=value format";
        return false;
    }
    if (values["format"] != "dfone-board-key-v1") {
        error = "board key response has invalid format";
        return false;
    }

    qspi_uid = normalize_hex_text(values["qspi_unique_id"]);
    zynqmp_dna = normalize_hex_text(values["zynqmp_dna"]);
    if (!is_even_hex_text(qspi_uid)) {
        error = "board QSPI unique ID is invalid";
        return false;
    }
    if (zynqmp_dna.size() != 24U || !is_even_hex_text(zynqmp_dna)) {
        error = "board ZynqMP DNA is invalid";
        return false;
    }

    board_id = normalize_hex_text(values["board_id"]);
    if (board_id.empty()) {
        if (!compute_board_id_text(qspi_uid, zynqmp_dna, board_id)) {
            error = "failed to derive board ID";
            return false;
        }
    }
    if (board_id.size() != kBoardIdHexLength || !is_even_hex_text(board_id)) {
        error = "board ID is invalid";
        return false;
    }
    return true;
}

bool read_limited_file_bytes(const char *path,
                             std::size_t max_size,
                             std::vector<std::uint8_t> &data,
                             std::string &error)
{
    if (!read_file_bytes(path, data, error)) {
        return false;
    }
    if (data.size() > max_size) {
        error = "local file is too large for hardware authorization transfer";
        return false;
    }
    return true;
}

fs::path resolve_auth_input_path(const char *path_text,
                                 bool require_existing_file,
                                 std::string &error)
{
    if (!path_text || path_text[0] == '\0') {
        error = "hardware authorization path is empty";
        return {};
    }

    const fs::path input(path_text);
    std::error_code ec;
    if (input.is_absolute()) {
        if (require_existing_file && !fs::is_regular_file(input, ec)) {
            error = "file not found: " + input.generic_string();
            return {};
        }
        return input;
    }

    const fs::path cwd = fs::current_path(ec);
    if (ec) {
        error = "get current directory failed: " + ec.message();
        return {};
    }

    for (fs::path dir = cwd; !dir.empty(); dir = dir.parent_path()) {
        const fs::path candidate = dir / input;
        if (require_existing_file) {
            if (fs::is_regular_file(candidate, ec)) {
                return candidate;
            }
        } else {
            const fs::path parent = candidate.parent_path();
            if (parent.empty() || fs::is_directory(parent, ec)) {
                return candidate;
            }
        }

        if (dir == dir.parent_path()) {
            break;
        }
    }

    if (require_existing_file) {
        error = "file not found: " + input.generic_string() +
                " (searched upward from " + cwd.generic_string() + ")";
        return {};
    }
    return cwd / input;
}

bool sign_text_with_private_key(const std::string &private_key_path,
                                const std::string &signed_text,
                                std::vector<std::uint8_t> &signature,
                                std::string &error)
{
    const fs::path resolved =
        resolve_auth_input_path(private_key_path.c_str(), true, error);
    if (resolved.empty()) {
        return false;
    }

    BIO *bio = BIO_new_file(resolved.string().c_str(), "r");
    if (!bio) {
        error = "open private key failed: " + resolved.generic_string();
        return false;
    }
    EVP_PKEY *pkey = PEM_read_bio_PrivateKey(bio, nullptr, nullptr, nullptr);
    BIO_free(bio);
    if (!pkey) {
        error = "read private key failed: " + resolved.generic_string();
        return false;
    }

    EVP_MD_CTX *ctx = EVP_MD_CTX_new();
    if (!ctx) {
        EVP_PKEY_free(pkey);
        error = "create OpenSSL signing context failed";
        return false;
    }

    bool ok = false;
    std::size_t sig_len = 0;
    if (EVP_DigestSignInit(ctx, nullptr, EVP_sha256(), nullptr, pkey) == 1 &&
        EVP_DigestSignUpdate(ctx, signed_text.data(), signed_text.size()) == 1 &&
        EVP_DigestSignFinal(ctx, nullptr, &sig_len) == 1) {
        signature.resize(sig_len);
        ok = EVP_DigestSignFinal(ctx, signature.data(), &sig_len) == 1;
        if (ok) {
            signature.resize(sig_len);
        }
    }

    EVP_MD_CTX_free(ctx);
    EVP_PKEY_free(pkey);
    if (!ok) {
        error = "sign hardware authorization failed";
        return false;
    }
    return true;
}

bool verify_text_with_public_key(const std::string &public_key_path,
                                 const std::string &signed_text,
                                 const std::vector<std::uint8_t> &signature,
                                 std::string &error)
{
    const fs::path resolved =
        resolve_auth_input_path(public_key_path.c_str(), true, error);
    if (resolved.empty()) {
        return false;
    }

    BIO *bio = BIO_new_file(resolved.string().c_str(), "r");
    if (!bio) {
        error = "open public key failed: " + resolved.generic_string();
        return false;
    }
    EVP_PKEY *pkey = PEM_read_bio_PUBKEY(bio, nullptr, nullptr, nullptr);
    BIO_free(bio);
    if (!pkey) {
        error = "read public key failed: " + resolved.generic_string();
        return false;
    }

    EVP_MD_CTX *ctx = EVP_MD_CTX_new();
    if (!ctx) {
        EVP_PKEY_free(pkey);
        error = "create OpenSSL verification context failed";
        return false;
    }

    const bool ok = EVP_DigestVerifyInit(ctx, nullptr, EVP_sha256(), nullptr, pkey) == 1 &&
                    EVP_DigestVerifyUpdate(ctx, signed_text.data(), signed_text.size()) == 1 &&
                    EVP_DigestVerifyFinal(ctx, signature.data(), signature.size()) == 1;

    EVP_MD_CTX_free(ctx);
    EVP_PKEY_free(pkey);
    if (!ok) {
        error = "generated authorization does not verify with public key";
        return false;
    }
    return true;
}

bool write_auth_file_text(const char *path, const std::string &text, std::string &error)
{
    const fs::path out_path = resolve_auth_input_path(path, false, error);
    if (out_path.empty()) {
        return false;
    }

    std::error_code ec;
    const auto parent = out_path.parent_path();
    if (!parent.empty()) {
        fs::create_directories(parent, ec);
        if (ec) {
            error = std::string("create authorization output directory failed: ") + ec.message();
            return false;
        }
    }

    std::ofstream out(out_path, std::ios::binary | std::ios::trunc);
    if (!out) {
        error = "open authorization output file failed: " + out_path.generic_string();
        return false;
    }
    out.write(text.data(), static_cast<std::streamsize>(text.size()));
    if (!out) {
        error = "write authorization output file failed";
        return false;
    }
    return true;
}

bool hardware_auth_receive_payload(SocketGuard &socket,
                                   std::size_t max_size,
                                   std::string &payload,
                                   std::string &error)
{
    std::string response;
    if (!recv_line(socket.fd, response, 1024, error)) {
        return false;
    }
    if (response.rfind("OK ", 0) != 0) {
        error = response.rfind("ERR ", 0) == 0 ? response.substr(4) : response;
        return false;
    }

    std::istringstream iss(response.substr(3));
    std::uint64_t size64 = 0;
    iss >> size64;
    if (!iss || size64 > max_size) {
        error = "invalid hardware authorization TCP response size";
        return false;
    }

    std::vector<char> data(static_cast<std::size_t>(size64));
    if (!data.empty() && !recv_all(socket.fd, data.data(), data.size(), error)) {
        return false;
    }
    payload.assign(data.begin(), data.end());
    return true;
}

bool receive_sized_payload(SocketGuard &socket,
                           std::size_t max_size,
                           const char *context,
                           std::string &payload,
                           std::string &error)
{
    std::string response;
    if (!recv_line(socket.fd, response, 1024, error)) {
        return false;
    }
    if (response.rfind("FAIL ", 0) == 0) {
        std::istringstream iss(response.substr(5));
        std::uint64_t size64 = 0;
        iss >> size64;
        if (!iss || size64 > max_size) {
            error = std::string("invalid ") + context + " TCP failure size";
            return false;
        }
        std::vector<char> data(static_cast<std::size_t>(size64));
        if (!data.empty() && !recv_all(socket.fd, data.data(), data.size(), error)) {
            return false;
        }
        error.assign(data.begin(), data.end());
        return false;
    }
    if (response.rfind("OK ", 0) != 0) {
        error = response.rfind("ERR ", 0) == 0 ? response.substr(4) : response;
        return false;
    }

    std::istringstream iss(response.substr(3));
    std::uint64_t size64 = 0;
    iss >> size64;
    if (!iss || size64 > max_size) {
        error = std::string("invalid ") + context + " TCP response size";
        return false;
    }

    std::vector<char> data(static_cast<std::size_t>(size64));
    if (!data.empty() && !recv_all(socket.fd, data.data(), data.size(), error)) {
        return false;
    }
    payload.assign(data.begin(), data.end());
    return true;
}

fs::path resolve_existing_input_path(const char *path_text,
                                     const char *what,
                                     std::string &error)
{
    if (!path_text || path_text[0] == '\0') {
        error = std::string(what) + " path is empty";
        return {};
    }

    const fs::path input(path_text);
    std::error_code ec;
    if (input.is_absolute()) {
        if (!fs::is_regular_file(input, ec)) {
            error = std::string(what) + " file not found: " + input.generic_string();
            return {};
        }
        return input;
    }

    const fs::path cwd = fs::current_path(ec);
    if (ec) {
        error = "get current directory failed: " + ec.message();
        return {};
    }

    for (fs::path dir = cwd; !dir.empty(); dir = dir.parent_path()) {
        const fs::path candidate = dir / input;
        if (fs::is_regular_file(candidate, ec)) {
            return candidate;
        }
        if (dir == dir.parent_path()) {
            break;
        }
    }

    error = std::string(what) + " file not found: " + input.generic_string() +
            " (searched upward from " + cwd.generic_string() + ")";
    return {};
}

bool send_file_stream(dfone::net::SocketHandle fd,
                      const fs::path &path,
                      std::uint64_t size,
                      GuiRuntime *runtime,
                      std::string &error)
{
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        error = "open firmware package failed: " + path.generic_string();
        return false;
    }

    std::array<char, 64 * 1024> buffer{};
    std::uint64_t remaining = size;
    std::uint64_t sent = 0;
    while (remaining > 0) {
        const std::size_t chunk =
            static_cast<std::size_t>(std::min<std::uint64_t>(remaining, buffer.size()));
        in.read(buffer.data(), static_cast<std::streamsize>(chunk));
        if (in.gcount() != static_cast<std::streamsize>(chunk)) {
            error = "read firmware package failed";
            return false;
        }
        if (!send_all(fd, buffer.data(), chunk, error)) {
            return false;
        }
        remaining -= chunk;
        sent += chunk;
        if (runtime && size > 0) {
            std::lock_guard<std::mutex> lock(runtime->mutex);
            runtime->firmware_update_progress =
                std::min(0.50, static_cast<double>(sent) / static_cast<double>(size) * 0.50);
            runtime->firmware_update_stage =
                "Uploading firmware package " + std::to_string(sent) + "/" +
                std::to_string(size) + " bytes";
        }
    }
    return true;
}
#endif  // DFONE_FACTORY_MAINTENANCE

bool board_put_calibration_table_tcp(const GuiModel &model,
                                     const char *local_path,
                                     const char *remote_path,
                                     std::string &error)
{
    if (!local_path || local_path[0] == '\0' || !remote_path || remote_path[0] == '\0') {
        error = "calibration table path is empty";
        return false;
    }

    std::vector<std::uint8_t> data;
    if (!read_file_bytes(local_path, data, error)) {
        return false;
    }

    const std::string remote(remote_path);
    SocketGuard socket;
    if (!connect_board_calibration_service(model, socket, error)) {
        return false;
    }

    const std::string header =
        "PUT " + std::to_string(remote.size()) + " " + std::to_string(data.size()) + "\n";
    if (!send_all(socket.fd, header.data(), header.size(), error) ||
        !send_all(socket.fd, remote.data(), remote.size(), error) ||
        (!data.empty() && !send_all(socket.fd, data.data(), data.size(), error))) {
        return false;
    }

    std::string response;
    if (!recv_line(socket.fd, response, 1024, error)) {
        return false;
    }
    if (response == "OK") {
        return true;
    }
    error = response.rfind("ERR ", 0) == 0 ? response.substr(4) : response;
    return false;
}

bool board_get_calibration_table_tcp(const GuiModel &model,
                                     const char *remote_path,
                                     const char *local_path,
                                     std::string &error)
{
    if (!local_path || local_path[0] == '\0' || !remote_path || remote_path[0] == '\0') {
        error = "calibration table path is empty";
        return false;
    }

    const std::string remote(remote_path);
    SocketGuard socket;
    if (!connect_board_calibration_service(model, socket, error)) {
        return false;
    }

    const std::string header = "GET " + std::to_string(remote.size()) + "\n";
    if (!send_all(socket.fd, header.data(), header.size(), error) ||
        !send_all(socket.fd, remote.data(), remote.size(), error)) {
        return false;
    }

    std::string response;
    if (!recv_line(socket.fd, response, 1024, error)) {
        return false;
    }
    if (response.rfind("OK ", 0) != 0) {
        error = response.rfind("ERR ", 0) == 0 ? response.substr(4) : response;
        return false;
    }

    std::istringstream iss(response.substr(3));
    std::uint64_t size64 = 0;
    iss >> size64;
    if (!iss || size64 > kMaxBoardCalibrationTableBytes) {
        error = "invalid board TCP response size";
        return false;
    }

    std::vector<std::uint8_t> data(static_cast<std::size_t>(size64));
    if (!data.empty() && !recv_all(socket.fd, data.data(), data.size(), error)) {
        return false;
    }
    return write_file_bytes(local_path, data, error);
}

#ifdef DFONE_FACTORY_MAINTENANCE
std::string calibration_path_with_board_id(const char *local_path, const std::string &board_id)
{
    const fs::path input(local_path ? local_path : "");
    const fs::path dir = input.has_parent_path() ? input.parent_path() : fs::path();
    const std::string stem = input.stem().empty() ? std::string("dfone_calibration_table")
                                                  : input.stem().generic_string();
    const std::string ext = input.has_extension() ? input.extension().generic_string()
                                                  : std::string(".txt");
    const std::string suffix = "_" + board_id;
    if (stem.size() >= suffix.size() &&
        stem.compare(stem.size() - suffix.size(), suffix.size(), suffix) == 0) {
        return (dir / (stem + ext)).generic_string();
    }
    return (dir / (stem + suffix + ext)).generic_string();
}

std::string current_time_text()
{
    const std::time_t now = std::time(nullptr);
    char buf[64] = {};
    if (std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", std::localtime(&now)) == 0) {
        return "unknown";
    }
    return buf;
}

bool write_calibration_board_meta(const std::string &table_path,
                                  const std::string &remote_path,
                                  const std::string &board_id,
                                  std::string &error)
{
    std::ofstream out(table_path + ".meta", std::ios::trunc);
    if (!out) {
        error = "open calibration metadata file failed: " + table_path + ".meta";
        return false;
    }

    out << "format=dfone-calibration-table-meta-v1\n";
    out << "board_id=" << board_id << "\n";
    out << "remote_path=" << remote_path << "\n";
    out << "local_table=" << table_path << "\n";
    out << "downloaded_at=" << current_time_text() << "\n";
    if (!out) {
        error = "write calibration metadata file failed";
        return false;
    }
    return true;
}

bool board_get_calibration_table_for_board_tcp(const GuiModel &model,
                                               const char *remote_path,
                                               const char *local_path,
                                               std::string &actual_local_path,
                                               std::string &board_id,
                                               std::string &error)
{
    std::string qspi_uid;
    std::string zynqmp_dna;
    std::string board_key;
    if (!hardware_auth_read_board_key_tcp(model, board_id, qspi_uid, zynqmp_dna, board_key, error)) {
        error = error.empty() ? "read board ID failed" : "read board ID failed: " + error;
        return false;
    }

    actual_local_path = calibration_path_with_board_id(local_path, board_id);
    if (!board_get_calibration_table_tcp(model, remote_path, actual_local_path.c_str(), error)) {
        return false;
    }

    if (!write_calibration_board_meta(actual_local_path,
                                      remote_path ? remote_path : "",
                                      board_id,
                                      error)) {
        return false;
    }
    return true;
}

bool hardware_auth_read_board_key_tcp(const GuiModel &model,
                                      std::string &board_id,
                                      std::string &qspi_uid,
                                      std::string &zynqmp_dna,
                                      std::string &output,
                                      std::string &error)
{
    SocketGuard socket;
    if (!connect_board_hardware_auth_service(model, socket, error)) {
        return false;
    }

    const std::string command = "GET_KEY\n";
    if (!send_all(socket.fd, command.data(), command.size(), error)) {
        return false;
    }

    if (!hardware_auth_receive_payload(socket, kMaxBoardHardwareAuthBytes, output, error)) {
        return false;
    }
    return parse_board_key_text(output, board_id, qspi_uid, zynqmp_dna, error);
}

void auto_read_board_id_on_startup(const GuiModel &model, GuiRuntime &runtime)
{
    std::thread([snapshot = model, &runtime]() {
        std::string board_id;
        std::string qspi_uid;
        std::string zynqmp_dna;
        std::string output;
        std::string error;
        if (!hardware_auth_read_board_key_tcp(snapshot,
                                              board_id,
                                              qspi_uid,
                                              zynqmp_dna,
                                              output,
                                              error)) {
            return;
        }

        std::lock_guard<std::mutex> lock(runtime.mutex);
        if (runtime.auth_board_id.empty()) {
            runtime.auth_board_id = board_id;
            runtime.auth_qspi_uid = qspi_uid;
            runtime.auth_zynqmp_dna = zynqmp_dna;
            runtime.auth_last_output = output;
        }
    }).detach();
}

bool hardware_auth_generate_file(const GuiModel &model,
                                 std::string &board_id,
                                 std::string &qspi_uid,
                                 std::string &zynqmp_dna,
                                 std::string &output,
                                 std::string &error)
{
    std::string board_key;
    if (!hardware_auth_read_board_key_tcp(model, board_id, qspi_uid, zynqmp_dna, board_key, error)) {
        return false;
    }

    const std::string signed_text =
        "format=dfone-hardware-auth-v1\n"
        "vendor=microphase\n"
        "product=dfone\n"
        "qspi_unique_id=" + qspi_uid + "\n"
        "zynqmp_dna=" + zynqmp_dna + "\n";

    std::vector<std::uint8_t> signature;
    if (!sign_text_with_private_key(model.auth_private_key_path, signed_text, signature, error)) {
        return false;
    }
    if (model.auth_public_key_path[0] != '\0' &&
        !verify_text_with_public_key(model.auth_public_key_path, signed_text, signature, error)) {
        return false;
    }

    output = signed_text + "signature=" +
             bytes_to_hex_text(signature.data(), signature.size()) + "\n";
    if (!write_auth_file_text(model.auth_output_path, output, error)) {
        return false;
    }
    return true;
}

bool hardware_auth_install_file_tcp(const GuiModel &model,
                                    std::string &output,
                                    std::string &error)
{
    const fs::path auth_path =
        resolve_auth_input_path(model.auth_output_path, true, error);
    if (auth_path.empty()) {
        return false;
    }
    std::vector<std::uint8_t> data;
    if (!read_limited_file_bytes(auth_path.string().c_str(),
                                 kMaxBoardHardwareAuthBytes,
                                 data,
                                 error)) {
        return false;
    }

    SocketGuard socket;
    if (!connect_board_hardware_auth_service(model, socket, error)) {
        return false;
    }

    const std::string remote = model.auth_remote_path;
    const std::string header =
        "PUT_AUTH " + std::to_string(remote.size()) + " " +
        std::to_string(data.size()) + "\n";
    if (!send_all(socket.fd, header.data(), header.size(), error) ||
        !send_all(socket.fd, remote.data(), remote.size(), error) ||
        (!data.empty() && !send_all(socket.fd, data.data(), data.size(), error))) {
        return false;
    }

    std::string response;
    if (!recv_line(socket.fd, response, 1024, error)) {
        return false;
    }
    if (response != "OK") {
        error = response.rfind("ERR ", 0) == 0 ? response.substr(4) : response;
        return false;
    }
    output = "Installed hardware authorization to " + remote;
    return true;
}

bool hardware_auth_verify_board_tcp(const GuiModel &model,
                                    std::string &output,
                                    std::string &error)
{
    SocketGuard socket;
    if (!connect_board_hardware_auth_service(model, socket, error)) {
        return false;
    }

    const std::string remote = model.auth_remote_path;
    const std::string command = "VERIFY " + std::to_string(remote.size()) + "\n";
    if (!send_all(socket.fd, command.data(), command.size(), error) ||
        !send_all(socket.fd, remote.data(), remote.size(), error)) {
        return false;
    }

    return hardware_auth_receive_payload(socket, kMaxBoardHardwareAuthBytes, output, error);
}

bool board_firmware_update_status_tcp(const GuiModel &model,
                                      std::string &output,
                                      std::string &error)
{
    SocketGuard socket;
    if (!connect_board_firmware_update_service(model, socket, error)) {
        return false;
    }

    const std::string command = "STATUS\n";
    if (!send_all(socket.fd, command.data(), command.size(), error)) {
        return false;
    }

    return receive_sized_payload(socket,
                                 kMaxBoardFirmwareUpdateResponseBytes,
                                 "firmware update",
                                 output,
                                 error);
}

bool board_get_network_config_tcp(const GuiModel &model,
                                  std::string &config,
                                  std::string &error)
{
    SocketGuard socket;
    if (!connect_board_firmware_update_service(model, socket, error)) {
        return false;
    }

    const std::string command = "GET_NETWORK\n";
    if (!send_all(socket.fd, command.data(), command.size(), error)) {
        return false;
    }

    return receive_sized_payload(socket,
                                 kMaxBoardFirmwareUpdateResponseBytes,
                                 "network config",
                                 config,
                                 error);
}

bool board_set_network_config_tcp(const GuiModel &model,
                                  const std::string &config,
                                  std::string &output,
                                  std::string &error)
{
    if (config.empty()) {
        error = "network config is empty";
        return false;
    }

    SocketGuard socket;
    if (!connect_board_firmware_update_service(model, socket, error)) {
        return false;
    }

    const std::string header = "SET_NETWORK " + std::to_string(config.size()) + "\n";
    if (!send_all(socket.fd, header.data(), header.size(), error) ||
        !send_all(socket.fd, config.data(), config.size(), error)) {
        return false;
    }

    return receive_sized_payload(socket,
                                 kMaxBoardFirmwareUpdateResponseBytes,
                                 "network config",
                                 output,
                                 error);
}

bool board_firmware_update_tcp(const GuiModel &model,
                               const char *mode,
                               const char *local_path,
                               bool reboot_after,
                               GuiRuntime *runtime,
                               std::string &output,
                               std::string &error)
{
    if (!mode || (std::strcmp(mode, "emmc") != 0 && std::strcmp(mode, "qspi") != 0)) {
        error = "invalid firmware update mode";
        return false;
    }

    const fs::path firmware_path =
        resolve_existing_input_path(local_path, "firmware package", error);
    if (firmware_path.empty()) {
        return false;
    }

    std::error_code ec;
    const auto size = fs::file_size(firmware_path, ec);
    if (ec || size == 0) {
        error = "read firmware package size failed: " +
                (ec ? ec.message() : std::string("empty file"));
        return false;
    }

    SocketGuard socket;
    if (!connect_board_firmware_update_service(model, socket, error)) {
        return false;
    }

    const std::string header = "UPDATE " + std::string(mode) + " " +
                               (reboot_after ? "1" : "0") + " " +
                               std::to_string(size) + "\n";
    if (!send_all(socket.fd, header.data(), header.size(), error) ||
        !send_file_stream(socket.fd, firmware_path, size, runtime, error)) {
        return false;
    }

    output.clear();
    bool script_reported_complete = false;
    while (true) {
        std::string response;
        if (!recv_line(socket.fd, response, 1024, error)) {
            if (script_reported_complete) {
                if (runtime) {
                    std::lock_guard<std::mutex> lock(runtime->mutex);
                    runtime->firmware_update_progress = 1.0;
                    runtime->firmware_update_stage = reboot_after
                                                         ? "Firmware update complete; board rebooting"
                                                         : "Firmware update complete";
                    runtime->firmware_update_last_output = output;
                }
                error.clear();
                return true;
            }
            if (reboot_after && std::strcmp(mode, "emmc") == 0) {
                output = output.empty()
                             ? "eMMC firmware update connection was lost before the final "
                               "completion event. Check the board serial log."
                             : output + "\nConnection lost after eMMC update progress. "
                               "The board may be rebooting.";
                if (runtime) {
                    std::lock_guard<std::mutex> lock(runtime->mutex);
                    runtime->firmware_update_stage = "Connection lost during eMMC update";
                    runtime->firmware_update_last_output = output;
                }
            }
            return false;
        }

        if (response.rfind("PROGRESS ", 0) == 0) {
            std::istringstream iss(response.substr(9));
            int percent = 0;
            iss >> percent;
            std::string stage;
            std::getline(iss, stage);
            const auto first = stage.find_first_not_of(" \t");
            if (first != std::string::npos) {
                stage = stage.substr(first);
            }
            percent = std::max(0, std::min(100, percent));
            if (runtime) {
                std::lock_guard<std::mutex> lock(runtime->mutex);
                runtime->firmware_update_progress =
                    std::max(runtime->firmware_update_progress,
                             static_cast<double>(percent) / 100.0);
                if (!stage.empty()) {
                    runtime->firmware_update_stage = stage;
                }
            }
            continue;
        }

        if (response.rfind("LOG ", 0) == 0 || response.rfind("DONE ", 0) == 0 ||
            response.rfind("FAIL ", 0) == 0) {
            const bool done = response.rfind("DONE ", 0) == 0;
            const bool fail = response.rfind("FAIL ", 0) == 0;
            const std::size_t prefix_len = done || fail ? 5U : 4U;
            std::istringstream iss(response.substr(prefix_len));
            std::uint64_t size64 = 0;
            iss >> size64;
            if (!iss || size64 > kMaxBoardFirmwareUpdateResponseBytes) {
                error = "invalid firmware update TCP event size";
                return false;
            }
            std::vector<char> data(static_cast<std::size_t>(size64));
            if (!data.empty() && !recv_all(socket.fd, data.data(), data.size(), error)) {
                return false;
            }
            const std::string text(data.begin(), data.end());
            if (!text.empty()) {
                output += text;
                if (text.find("DFONE firmware update complete.") != std::string::npos) {
                    script_reported_complete = true;
                }
                if (runtime) {
                    std::lock_guard<std::mutex> lock(runtime->mutex);
                    runtime->firmware_update_last_output = output;
                }
            }
            if (fail) {
                error = output.empty() ? std::string("firmware update failed") : output;
                return false;
            }
            if (done) {
                if (runtime) {
                    std::lock_guard<std::mutex> lock(runtime->mutex);
                    runtime->firmware_update_progress = 1.0;
                    runtime->firmware_update_stage = "Firmware update complete";
                    runtime->firmware_update_last_output = output;
                }
                return true;
            }
            continue;
        }

        if (response.rfind("OK ", 0) == 0 || response.rfind("FAIL ", 0) == 0) {
            error = "unexpected legacy firmware update response";
            return false;
        }

        if (response.rfind("ERR ", 0) == 0) {
            error = response.substr(4);
            return false;
        }

        error = response.empty() ? std::string("empty firmware update response") : response;
        return false;
    }
}

void apply_network_config_to_model(GuiModel &model, const std::string &config)
{
    std::unordered_map<std::string, std::string> values;
    if (!parse_key_value_text(config, values)) {
        return;
    }

    const auto mode_it = values.find("mode");
    const std::string mode = mode_it == values.end() ? "static" : mode_it->second;
    if (mode == "static") {
        model.board_network_mode = 0;
    } else if (mode == "none" || mode == "manual" || mode == "disabled") {
        model.board_network_mode = 2;
    } else {
        model.board_network_mode = 1;
    }

    const auto copy_if_present = [](const auto &map,
                                    const char *key,
                                    char *target,
                                    std::size_t target_size) {
        const auto it = map.find(key);
        if (it != map.end()) {
            copy_path_to_buffer(it->second, target, target_size);
        }
    };
    copy_if_present(values, "mac", model.board_network_mac, sizeof(model.board_network_mac));
    copy_if_present(values, "address", model.board_network_ip, sizeof(model.board_network_ip));
    copy_if_present(values, "ip", model.board_network_ip, sizeof(model.board_network_ip));
    copy_if_present(values,
                    "netmask",
                    model.board_network_netmask,
                    sizeof(model.board_network_netmask));
    copy_if_present(values,
                    "gateway",
                    model.board_network_gateway,
                    sizeof(model.board_network_gateway));
    copy_if_present(values, "dns", model.board_network_dns, sizeof(model.board_network_dns));
}

std::string make_network_config_text(const GuiModel &model)
{
    std::ostringstream out;
    out << "# DFONE persistent eth0 network configuration\n";
    out << "# Generated by DFONE Factory Maintenance.\n";
    if (model.board_network_mode == 0) {
        out << "mode=static\n";
    } else if (model.board_network_mode == 2) {
        out << "mode=none\n";
    } else {
        out << "mode=dhcp\n";
    }
    if (model.board_network_mac[0] != '\0') {
        out << "mac=" << model.board_network_mac << "\n";
    }
    if (model.board_network_mode == 0) {
        out << "address=" << model.board_network_ip << "\n";
        out << "netmask=" << model.board_network_netmask << "\n";
        if (model.board_network_gateway[0] != '\0') {
            out << "gateway=" << model.board_network_gateway << "\n";
        }
        if (model.board_network_dns[0] != '\0') {
            out << "dns=" << model.board_network_dns << "\n";
        }
    }
    return out.str();
}

void draw_maintenance_auth_tab(GuiModel &model,
                               GuiRuntime &runtime,
                               bool busy,
                               GuiMaintenanceWindowState &state,
                               const GuiWorkerStarter &start_worker)
{
    ImGui::InputInt("Auth TCP Port", &model.auth_tcp_port);
    model.auth_tcp_port = std::max(1, std::min(65535, model.auth_tcp_port));
    ImGui::InputText("Board Auth Path",
                     model.auth_remote_path,
                     sizeof(model.auth_remote_path));

    const float button_width = 95.0f;
    {
        const float input_width =
            std::max(170.0f, ImGui::GetContentRegionAvail().x - button_width -
                                 ImGui::GetStyle().ItemSpacing.x);
        ImGui::PushItemWidth(input_width);
        ImGui::InputText("##maintenance_auth_private_key",
                         model.auth_private_key_path,
                         sizeof(model.auth_private_key_path));
        ImGui::PopItemWidth();
        ImGui::SameLine();
        if (ImGui::Button("Browse##maintenance_auth_private_key", ImVec2(button_width, 0))) {
            open_file_picker_for_current_text(state.auth_private_key_picker,
                                              model.auth_private_key_path);
            ImGui::OpenPopup("Select Factory Private Key");
        }
        ImGui::SameLine();
        ImGui::TextUnformatted("Private Key");
    }
    draw_file_picker_popup("Select Factory Private Key",
                           state.auth_private_key_picker,
                           model.auth_private_key_path,
                           sizeof(model.auth_private_key_path));

    {
        const float input_width =
            std::max(170.0f, ImGui::GetContentRegionAvail().x - button_width -
                                 ImGui::GetStyle().ItemSpacing.x);
        ImGui::PushItemWidth(input_width);
        ImGui::InputText("##maintenance_auth_public_key",
                         model.auth_public_key_path,
                         sizeof(model.auth_public_key_path));
        ImGui::PopItemWidth();
        ImGui::SameLine();
        if (ImGui::Button("Browse##maintenance_auth_public_key", ImVec2(button_width, 0))) {
            open_file_picker_for_current_text(state.auth_public_key_picker,
                                              model.auth_public_key_path);
            ImGui::OpenPopup("Select Factory Public Key");
        }
        ImGui::SameLine();
        ImGui::TextUnformatted("Public Key");
    }
    draw_file_picker_popup("Select Factory Public Key",
                           state.auth_public_key_picker,
                           model.auth_public_key_path,
                           sizeof(model.auth_public_key_path));

    {
        const float input_width =
            std::max(170.0f, ImGui::GetContentRegionAvail().x - button_width -
                                 ImGui::GetStyle().ItemSpacing.x);
        ImGui::PushItemWidth(input_width);
        ImGui::InputText("##maintenance_auth_output",
                         model.auth_output_path,
                         sizeof(model.auth_output_path));
        ImGui::PopItemWidth();
        ImGui::SameLine();
        if (ImGui::Button("Browse##maintenance_auth_output", ImVec2(button_width, 0))) {
            open_file_picker_for_current_text(state.auth_output_picker,
                                              model.auth_output_path);
            ImGui::OpenPopup("Select Authorization Output");
        }
        ImGui::SameLine();
        ImGui::TextUnformatted("Output File");
    }
    draw_file_picker_popup("Select Authorization Output",
                           state.auth_output_picker,
                           model.auth_output_path,
                           sizeof(model.auth_output_path));

    std::string board_id;
    std::string qspi_uid;
    std::string zynqmp_dna;
    std::string last_output;
    {
        std::lock_guard<std::mutex> lock(runtime.mutex);
        board_id = runtime.auth_board_id;
        qspi_uid = runtime.auth_qspi_uid;
        zynqmp_dna = runtime.auth_zynqmp_dna;
        last_output = runtime.auth_last_output;
    }
    ImGui::TextDisabled("Board ID: %s", board_id.empty() ? "not read" : board_id.c_str());
    ImGui::TextDisabled("Board UID: %s", qspi_uid.empty() ? "not read" : qspi_uid.c_str());
    ImGui::TextDisabled("ZynqMP DNA: %s", zynqmp_dna.empty() ? "not read" : zynqmp_dna.c_str());

    if (ImGui::Button("Read Board ID", ImVec2(145, 0)) && !busy) {
        const GuiModel snapshot = model;
        start_worker("Reading board authorization ID", [snapshot, &runtime](std::string &error) {
            std::string local_board_id;
            std::string local_qspi_uid;
            std::string local_zynqmp_dna;
            std::string output;
            if (!hardware_auth_read_board_key_tcp(snapshot,
                                                  local_board_id,
                                                  local_qspi_uid,
                                                  local_zynqmp_dna,
                                                  output,
                                                  error)) {
                return false;
            }
            std::lock_guard<std::mutex> lock(runtime.mutex);
            runtime.auth_board_id = local_board_id;
            runtime.auth_qspi_uid = local_qspi_uid;
            runtime.auth_zynqmp_dna = local_zynqmp_dna;
            runtime.auth_last_output = output;
            return true;
        });
    }
    ImGui::SameLine();
    if (ImGui::Button("Generate Auth", ImVec2(155, 0)) && !busy) {
        const GuiModel snapshot = model;
        start_worker("Generating hardware authorization", [snapshot, &runtime](std::string &error) {
            std::string local_board_id;
            std::string local_qspi_uid;
            std::string local_zynqmp_dna;
            std::string output;
            if (!hardware_auth_generate_file(snapshot,
                                             local_board_id,
                                             local_qspi_uid,
                                             local_zynqmp_dna,
                                             output,
                                             error)) {
                return false;
            }
            std::lock_guard<std::mutex> lock(runtime.mutex);
            runtime.auth_board_id = local_board_id;
            runtime.auth_qspi_uid = local_qspi_uid;
            runtime.auth_zynqmp_dna = local_zynqmp_dna;
            runtime.auth_last_output =
                "Generated " + std::string(snapshot.auth_output_path) +
                "\nboard_id=" + local_board_id +
                "\nqspi_unique_id=" + local_qspi_uid +
                "\nzynqmp_dna=" + local_zynqmp_dna;
            return true;
        });
    }
    ImGui::SameLine();
    if (ImGui::Button("Install Auth", ImVec2(135, 0)) && !busy) {
        const GuiModel snapshot = model;
        start_worker("Installing hardware authorization", [snapshot, &runtime](std::string &error) {
            std::string output;
            if (!hardware_auth_install_file_tcp(snapshot, output, error)) {
                return false;
            }
            std::lock_guard<std::mutex> lock(runtime.mutex);
            runtime.auth_last_output = output;
            return true;
        });
    }
    ImGui::SameLine();
    if (ImGui::Button("Verify Auth", ImVec2(130, 0)) && !busy) {
        const GuiModel snapshot = model;
        start_worker("Verifying hardware authorization", [snapshot, &runtime](std::string &error) {
            std::string output;
            if (!hardware_auth_verify_board_tcp(snapshot, output, error)) {
                return false;
            }
            std::lock_guard<std::mutex> lock(runtime.mutex);
            runtime.auth_last_output = output;
            return true;
        });
    }
    if (ImGui::Button("Authorize Board", ImVec2(170, 0)) && !busy) {
        const GuiModel snapshot = model;
        start_worker("Authorizing hardware", [snapshot, &runtime](std::string &error) {
            std::string local_board_id;
            std::string local_qspi_uid;
            std::string local_zynqmp_dna;
            std::string generated;
            if (!hardware_auth_generate_file(snapshot,
                                             local_board_id,
                                             local_qspi_uid,
                                             local_zynqmp_dna,
                                             generated,
                                             error)) {
                return false;
            }
            std::string install_output;
            if (!hardware_auth_install_file_tcp(snapshot, install_output, error)) {
                return false;
            }
            std::string verify_output;
            if (!hardware_auth_verify_board_tcp(snapshot, verify_output, error)) {
                return false;
            }
            std::lock_guard<std::mutex> lock(runtime.mutex);
            runtime.auth_board_id = local_board_id;
            runtime.auth_qspi_uid = local_qspi_uid;
            runtime.auth_zynqmp_dna = local_zynqmp_dna;
            runtime.auth_last_output =
                "Generated " + std::string(snapshot.auth_output_path) +
                "\nboard_id=" + local_board_id +
                "\nqspi_unique_id=" + local_qspi_uid +
                "\nzynqmp_dna=" + local_zynqmp_dna +
                "\n" + install_output + "\n" + verify_output;
            return true;
        });
    }

    if (!last_output.empty()) {
        ImGui::Separator();
        ImGui::TextWrapped("%s", last_output.c_str());
    }
}

void draw_maintenance_network_tab(GuiModel &model,
                                  GuiRuntime &runtime,
                                  bool busy,
                                  const GuiWorkerStarter &start_worker)
{
    std::string pending_config;
    {
        std::lock_guard<std::mutex> lock(runtime.mutex);
        if (runtime.has_pending_board_network_config) {
            pending_config = std::move(runtime.pending_board_network_config);
            runtime.pending_board_network_config.clear();
            runtime.has_pending_board_network_config = false;
        }
    }
    if (!pending_config.empty()) {
        apply_network_config_to_model(model, pending_config);
    }

    ImGui::InputInt("Firmware TCP Port", &model.firmware_update_port);
    model.firmware_update_port = std::max(1, std::min(65535, model.firmware_update_port));
    ImGui::Combo("eth0 Mode", &model.board_network_mode, "Static IP\0DHCP\0Disabled\0");
    model.board_network_mode = std::max(0, std::min(2, model.board_network_mode));
    ImGui::InputText("eth0 MAC", model.board_network_mac, sizeof(model.board_network_mac));
    if (model.board_network_mode == 0) {
        ImGui::InputText("eth0 IP", model.board_network_ip, sizeof(model.board_network_ip));
        ImGui::InputText("eth0 Netmask",
                         model.board_network_netmask,
                         sizeof(model.board_network_netmask));
        ImGui::InputText("eth0 Gateway",
                         model.board_network_gateway,
                         sizeof(model.board_network_gateway));
        ImGui::InputText("eth0 DNS", model.board_network_dns, sizeof(model.board_network_dns));
    }
    ImGui::TextDisabled(
        "Writes /data/dfone/network/eth0.conf through firmware TCP service; reboot board to apply.");

    if (ImGui::Button("Read Ethernet Config", ImVec2(190, 0)) && !busy) {
        const GuiModel snapshot = model;
        start_worker("Reading ethernet config", [snapshot, &runtime](std::string &error) {
            std::string config;
            if (!board_get_network_config_tcp(snapshot, config, error)) {
                return false;
            }
            std::lock_guard<std::mutex> lock(runtime.mutex);
            runtime.pending_board_network_config = config;
            runtime.has_pending_board_network_config = true;
            runtime.firmware_update_last_output =
                config.empty()
                    ? "No persistent eth0 config; board will create static 192.168.1.10/24 on boot."
                    : config;
            return true;
        });
    }
    ImGui::SameLine();
    if (ImGui::Button("Apply Ethernet Config", ImVec2(205, 0)) && !busy) {
        const GuiModel snapshot = model;
        start_worker("Writing ethernet config", [snapshot, &runtime](std::string &error) {
            std::string output;
            if (!board_set_network_config_tcp(snapshot,
                                              make_network_config_text(snapshot),
                                              output,
                                              error)) {
                return false;
            }
            std::lock_guard<std::mutex> lock(runtime.mutex);
            runtime.firmware_update_last_output =
                output + "Ethernet config written. Reboot board to apply.\n";
            return true;
        });
    }
}

void draw_maintenance_firmware_tab(GuiModel &model,
                                   GuiRuntime &runtime,
                                   bool busy,
                                   GuiMaintenanceWindowState &state,
                                   const GuiWorkerStarter &start_worker)
{
    ImGui::InputInt("Firmware TCP Port", &model.firmware_update_port);
    model.firmware_update_port = std::max(1, std::min(65535, model.firmware_update_port));
    ImGui::Checkbox("Reboot After Update", &model.firmware_update_reboot_after);

    const float button_width = 95.0f;
    {
        const float input_width =
            std::max(170.0f, ImGui::GetContentRegionAvail().x - button_width -
                                 ImGui::GetStyle().ItemSpacing.x);
        ImGui::PushItemWidth(input_width);
        ImGui::InputText("##maintenance_emmc_firmware",
                         model.emmc_firmware_path,
                         sizeof(model.emmc_firmware_path));
        ImGui::PopItemWidth();
        ImGui::SameLine();
        if (ImGui::Button("Browse##maintenance_emmc_firmware", ImVec2(button_width, 0))) {
            open_file_picker_for_current_text(state.emmc_firmware_picker,
                                              model.emmc_firmware_path);
            ImGui::OpenPopup("Select eMMC Firmware Package");
        }
        ImGui::SameLine();
        ImGui::TextUnformatted("eMMC .frm");
    }
    draw_file_picker_popup("Select eMMC Firmware Package",
                           state.emmc_firmware_picker,
                           model.emmc_firmware_path,
                           sizeof(model.emmc_firmware_path));

    {
        const float input_width =
            std::max(170.0f, ImGui::GetContentRegionAvail().x - button_width -
                                 ImGui::GetStyle().ItemSpacing.x);
        ImGui::PushItemWidth(input_width);
        ImGui::InputText("##maintenance_qspi_firmware",
                         model.qspi_firmware_path,
                         sizeof(model.qspi_firmware_path));
        ImGui::PopItemWidth();
        ImGui::SameLine();
        if (ImGui::Button("Browse##maintenance_qspi_firmware", ImVec2(button_width, 0))) {
            open_file_picker_for_current_text(state.qspi_firmware_picker,
                                              model.qspi_firmware_path);
            ImGui::OpenPopup("Select QSPI Firmware Package");
        }
        ImGui::SameLine();
        ImGui::TextUnformatted("QSPI .frm");
    }
    draw_file_picker_popup("Select QSPI Firmware Package",
                           state.qspi_firmware_picker,
                           model.qspi_firmware_path,
                           sizeof(model.qspi_firmware_path));

    ImGui::TextColored(ImVec4(1.0f, 0.70f, 0.25f, 1.0f),
                       "Firmware update writes boot media. Keep power stable and use the matching package type.");

    if (ImGui::Button("Check Update Service", ImVec2(190, 0)) && !busy) {
        const GuiModel snapshot = model;
        start_worker("Checking firmware update service", [snapshot, &runtime](std::string &error) {
            std::string output;
            if (!board_firmware_update_status_tcp(snapshot, output, error)) {
                return false;
            }
            std::lock_guard<std::mutex> lock(runtime.mutex);
            runtime.firmware_update_last_output = output;
            return true;
        });
    }
    ImGui::SameLine();
    if (ImGui::Button("Update eMMC Firmware", ImVec2(210, 0)) && !busy) {
        const GuiModel snapshot = model;
        start_worker("Updating eMMC firmware", [snapshot, &runtime](std::string &error) {
            std::string output;
            {
                std::lock_guard<std::mutex> lock(runtime.mutex);
                runtime.firmware_update_running = true;
                runtime.firmware_update_progress = 0.0;
                runtime.firmware_update_stage = "Starting eMMC firmware update";
                runtime.firmware_update_last_output.clear();
            }
            if (!board_firmware_update_tcp(snapshot,
                                           "emmc",
                                           snapshot.emmc_firmware_path,
                                           snapshot.firmware_update_reboot_after,
                                           &runtime,
                                           output,
                                           error)) {
                std::lock_guard<std::mutex> lock(runtime.mutex);
                runtime.firmware_update_running = false;
                return false;
            }
            std::lock_guard<std::mutex> lock(runtime.mutex);
            runtime.firmware_update_running = false;
            runtime.firmware_update_progress = 1.0;
            runtime.firmware_update_stage = "eMMC firmware update complete";
            runtime.firmware_update_last_output = output;
            return true;
        });
    }
    ImGui::SameLine();
    if (ImGui::Button("Update QSPI Firmware", ImVec2(210, 0)) && !busy) {
        const GuiModel snapshot = model;
        start_worker("Updating QSPI firmware", [snapshot, &runtime](std::string &error) {
            std::string output;
            {
                std::lock_guard<std::mutex> lock(runtime.mutex);
                runtime.firmware_update_running = true;
                runtime.firmware_update_progress = 0.0;
                runtime.firmware_update_stage = "Starting QSPI firmware update";
                runtime.firmware_update_last_output.clear();
            }
            if (!board_firmware_update_tcp(snapshot,
                                           "qspi",
                                           snapshot.qspi_firmware_path,
                                           snapshot.firmware_update_reboot_after,
                                           &runtime,
                                           output,
                                           error)) {
                std::lock_guard<std::mutex> lock(runtime.mutex);
                runtime.firmware_update_running = false;
                return false;
            }
            std::lock_guard<std::mutex> lock(runtime.mutex);
            runtime.firmware_update_running = false;
            runtime.firmware_update_progress = 1.0;
            runtime.firmware_update_stage = "QSPI firmware update complete";
            runtime.firmware_update_last_output = output;
            return true;
        });
    }
}

void draw_maintenance_output_panel(GuiRuntime &runtime)
{
    std::string output;
    bool running = false;
    double progress = 0.0;
    std::string stage;
    {
        std::lock_guard<std::mutex> lock(runtime.mutex);
        output = runtime.firmware_update_last_output;
        running = runtime.firmware_update_running;
        progress = runtime.firmware_update_progress;
        stage = runtime.firmware_update_stage;
    }

    if (running || progress > 0.0) {
        const float fraction = static_cast<float>(std::max(0.0, std::min(1.0, progress)));
        char overlay[160];
        std::snprintf(overlay,
                      sizeof(overlay),
                      "%.1f%%  %s",
                      progress * 100.0,
                      stage.empty() ? "Firmware update" : stage.c_str());
        ImGui::ProgressBar(fraction, ImVec2(-1, 0), overlay);
    }
    if (!output.empty()) {
        ImGui::Separator();
        ImGui::TextWrapped("%s", output.c_str());
    }
}

void draw_factory_maintenance_window(GuiModel &model,
                                     GuiRuntime &runtime,
                                     GuiMaintenanceWindowState &state,
                                     const GuiWorkerStarter &start_worker)
{
    if (!state.open) {
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(820.0f, 620.0f), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Board Maintenance", &state.open)) {
        ImGui::End();
        return;
    }

    bool busy = false;
    {
        std::lock_guard<std::mutex> lock(runtime.mutex);
        busy = runtime.busy;
    }

    ImGui::InputText("Device IP", model.device_ip, sizeof(model.device_ip));
    ImGui::Spacing();

    if (ImGui::BeginTabBar("board_maintenance_tabs")) {
        if (ImGui::BeginTabItem("Authorization")) {
            draw_maintenance_auth_tab(model, runtime, busy, state, start_worker);
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Ethernet")) {
            draw_maintenance_network_tab(model, runtime, busy, start_worker);
            draw_maintenance_output_panel(runtime);
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Firmware")) {
            draw_maintenance_firmware_tab(model, runtime, busy, state, start_worker);
            draw_maintenance_output_panel(runtime);
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }

    ImGui::End();
}
#endif  // DFONE_FACTORY_MAINTENANCE

std::string build_compensation_source_command(const GuiModel &model,
                                              std::uint64_t rx_hz,
                                              std::uint64_t tx_hz,
                                              std::uint32_t atten_db)
{
    const auto tx_gain_db = -static_cast<int>(atten_db);
    std::string cmd = model.compensation_verify_source_command;
    replace_all(cmd, "{pluto_ip}", model.pluto_ip);
    replace_all(cmd, "{rx_hz}", std::to_string(rx_hz));
    replace_all(cmd, "{tx_hz}", std::to_string(tx_hz));
    replace_all(cmd, "{rx_mhz}", format_mhz_fixed(rx_hz));
    replace_all(cmd, "{tx_mhz}", format_mhz_fixed(tx_hz));
    replace_all(cmd, "{atten_db}", std::to_string(atten_db));
    replace_all(cmd, "{tx_gain_db}", std::to_string(tx_gain_db));
    return cmd;
}

bool write_compensation_verified_table(
    const char *path,
    const std::vector<dfone::CalibrationEntry> &entries,
    const GuiModel &model)
{
    std::ofstream out(path);
    if (!out) {
        return false;
    }

    out << "# DFONE calibration table v2\n";
    out << "# external residual verified with PlutoSDR ip=" << model.pluto_ip << '\n';
    out << "# source_offset_hz " << model.compensation_verify_source_offset_hz << '\n';
    out << "# verification_range_hz "
        << mhz_to_hz(model.compensation_verify_start_mhz) << ' '
        << mhz_to_hz(model.compensation_verify_end_mhz) << '\n';
    out << "# sample_rate_hz rx_lo_hz switch_phase_delta[7]\n";
    for (const auto &entry : entries) {
        out << entry.key.sample_rate_hz << ' ' << entry.key.rx_lo_hz;
        for (const auto v : entry.switch_phase_delta) {
            out << ' ' << v;
        }
        out << '\n';
    }

    return static_cast<bool>(out);
}

bool write_factory_rx_gain_table(const char *path,
                                 const std::vector<FactoryRxGainEntry> &entries,
                                 const GuiModel &model)
{
    std::ofstream out(path);
    if (!out) {
        return false;
    }

    out << "# DFONE factory calibration gain table v2\n";
    out << "# fixed_rx_gain_db 30\n";
    out << "# tx_atten_db is auto-selected per frequency\n";
    out << "# preferred_iq_peak_abs 900 1024\n";
    out << "# tolerated_iq_peak_abs 1024 1150\n";
    out << "# fail_iq_peak_abs 1150\n";
    out << "# tx_cal_source " << tx_cal_source_token(model.tx_cal_source) << '\n';
    out << "# sample_rate_hz rx_lo_hz rx_gain_db tx_atten_db iq_peak_abs\n";
    for (const auto &entry : entries) {
        out << entry.sample_rate_hz << ' '
            << entry.rx_lo_hz << ' '
            << entry.rx_gain_db << ' '
            << entry.tx_atten_db << ' '
            << entry.iq_peak_abs << '\n';
    }

    return static_cast<bool>(out);
}

}  // namespace dfone_gui
