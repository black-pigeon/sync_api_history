#include "dfone_gui_common.hpp"

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <limits>
#include <netdb.h>
#include <sstream>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

namespace dfone_gui {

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
    int fd = -1;

    ~SocketGuard()
    {
        if (fd >= 0) {
            ::close(fd);
        }
    }

    SocketGuard() = default;
    SocketGuard(const SocketGuard &) = delete;
    SocketGuard &operator=(const SocketGuard &) = delete;
};

bool send_all(int fd, const void *data, std::size_t size, std::string &error)
{
    const char *ptr = static_cast<const char *>(data);
    std::size_t sent = 0;
    while (sent < size) {
        const ssize_t n = ::send(fd, ptr + sent, size - sent, 0);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            error = std::string("send failed: ") + std::strerror(errno);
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

bool recv_all(int fd, void *data, std::size_t size, std::string &error)
{
    char *ptr = static_cast<char *>(data);
    std::size_t received = 0;
    while (received < size) {
        const ssize_t n = ::recv(fd, ptr + received, size - received, 0);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            error = std::string("receive failed: ") + std::strerror(errno);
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

bool recv_line(int fd, std::string &line, std::size_t max_len, std::string &error)
{
    line.clear();
    while (line.size() < max_len) {
        char ch = '\0';
        const ssize_t n = ::recv(fd, &ch, 1, 0);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            error = std::string("receive failed: ") + std::strerror(errno);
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

bool connect_board_calibration_service(const GuiModel &model, SocketGuard &socket, std::string &error)
{
    const int port = std::max(1, std::min(65535, model.board_calibration_port));
    struct addrinfo hints {};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    struct addrinfo *result = nullptr;
    const std::string port_text = std::to_string(port);
    const int rc = ::getaddrinfo(model.device_ip, port_text.c_str(), &hints, &result);
    if (rc != 0) {
        error = std::string("resolve board TCP address failed: ") + gai_strerror(rc);
        return false;
    }

    for (struct addrinfo *rp = result; rp != nullptr; rp = rp->ai_next) {
        const int fd = ::socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (fd < 0) {
            continue;
        }
        if (::connect(fd, rp->ai_addr, rp->ai_addrlen) == 0) {
            socket.fd = fd;
            ::freeaddrinfo(result);
            return true;
        }
        ::close(fd);
    }

    ::freeaddrinfo(result);
    error = std::string("connect board TCP service failed: ") + std::strerror(errno);
    return false;
}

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
