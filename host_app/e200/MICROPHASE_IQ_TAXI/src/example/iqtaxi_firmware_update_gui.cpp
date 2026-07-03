#define GLFW_INCLUDE_NONE
#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"

#include <algorithm>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <cctype>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <mutex>
#include <netdb.h>
#include <sstream>
#include <stdexcept>
#include <string>
#include <sys/socket.h>
#include <sys/types.h>
#include <thread>
#include <utility>
#include <unistd.h>
#include <vector>

namespace {

constexpr int kDefaultPort = 49312;
constexpr std::size_t kMaxResponseBytes = 128u * 1024u;
constexpr std::size_t kLogLimitBytes = 512u * 1024u;

struct GuiState {
    char host[128] = "192.168.1.10";
    char qspi_package_path[1024] = "/home/wcc/vm_box/xilinx_image_builder/build/e206/firmware/e206-qspi.frm";
    char sd_package_path[1024] = "/home/wcc/vm_box/xilinx_image_builder/build/e206/firmware/e206-sd.frm";
    int port = kDefaultPort;
    int device_index = 0;
    bool reboot = true;
    bool auto_scroll = true;

    std::atomic<bool> busy{false};
    std::atomic<bool> cancel_requested{false};
    std::atomic<int> active_socket{-1};
    std::thread worker;
    std::mutex mutex;
    std::string status = "idle";
    std::string log;
    std::string last_progress_log_line;
    int progress = 0;
    bool error = false;
};

class TcpClient {
public:
    TcpClient(const std::string& host, int port)
    {
        connect_to(host, port);
    }

    ~TcpClient()
    {
        if (_fd >= 0) {
            close(_fd);
        }
    }

    TcpClient(const TcpClient&) = delete;
    TcpClient& operator=(const TcpClient&) = delete;

    int fd() const
    {
        return _fd;
    }

    void send_all(const void* data, std::size_t size)
    {
        const char* ptr = static_cast<const char*>(data);
        std::size_t sent = 0;
        while (sent < size) {
            const ssize_t n = send(_fd, ptr + sent, size - sent, 0);
            if (n < 0) {
                if (errno == EINTR) {
                    continue;
                }
                throw std::runtime_error(std::string("send failed: ") + std::strerror(errno));
            }
            if (n == 0) {
                throw std::runtime_error("connection closed while sending");
            }
            sent += static_cast<std::size_t>(n);
        }
    }

    std::string recv_line(std::size_t max_len = 1024)
    {
        std::string line;
        line.reserve(128);
        while (line.size() < max_len) {
            char ch = '\0';
            const ssize_t n = recv(_fd, &ch, 1, 0);
            if (n < 0) {
                if (errno == EINTR) {
                    continue;
                }
                throw std::runtime_error(std::string("recv failed: ") + std::strerror(errno));
            }
            if (n == 0) {
                throw std::runtime_error("connection closed while receiving line");
            }
            if (ch == '\n') {
                return line;
            }
            if (ch != '\r') {
                line.push_back(ch);
            }
        }
        throw std::runtime_error("response line is too long");
    }

    std::string recv_exact(std::size_t size)
    {
        std::string data(size, '\0');
        std::size_t received = 0;
        while (received < size) {
            const ssize_t n = recv(_fd, &data[received], size - received, 0);
            if (n < 0) {
                if (errno == EINTR) {
                    continue;
                }
                throw std::runtime_error(std::string("recv failed: ") + std::strerror(errno));
            }
            if (n == 0) {
                throw std::runtime_error("connection closed while receiving payload");
            }
            received += static_cast<std::size_t>(n);
        }
        return data;
    }

private:
    void connect_to(const std::string& host, int port)
    {
        if (port <= 0 || port > 65535) {
            throw std::runtime_error("invalid TCP port");
        }

        addrinfo hints{};
        hints.ai_family = AF_UNSPEC;
        hints.ai_socktype = SOCK_STREAM;

        const std::string service = std::to_string(port);
        addrinfo* result = nullptr;
        const int rc = getaddrinfo(host.c_str(), service.c_str(), &hints, &result);
        if (rc != 0) {
            throw std::runtime_error(std::string("getaddrinfo failed: ") + gai_strerror(rc));
        }

        std::string last_error;
        for (addrinfo* ai = result; ai != nullptr; ai = ai->ai_next) {
            const int fd = socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
            if (fd < 0) {
                last_error = std::strerror(errno);
                continue;
            }

            timeval timeout{};
            timeout.tv_sec = 30;
            setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
            setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));

            if (connect(fd, ai->ai_addr, ai->ai_addrlen) == 0) {
                _fd = fd;
                freeaddrinfo(result);
                return;
            }

            last_error = std::strerror(errno);
            close(fd);
        }

        freeaddrinfo(result);
        throw std::runtime_error("connect failed: " + last_error);
    }

    int _fd = -1;
};

class ActiveSocket {
public:
    ActiveSocket(GuiState& state, int fd) : _state(state), _fd(fd)
    {
        _state.active_socket.store(fd);
    }

    ~ActiveSocket()
    {
        int expected = _fd;
        _state.active_socket.compare_exchange_strong(expected, -1);
    }

    ActiveSocket(const ActiveSocket&) = delete;
    ActiveSocket& operator=(const ActiveSocket&) = delete;

private:
    GuiState& _state;
    int _fd = -1;
};

static void request_cancel(GuiState& state)
{
    state.cancel_requested.store(true);
    const int fd = state.active_socket.load();
    if (fd >= 0) {
        shutdown(fd, SHUT_RDWR);
    }
}

static void throw_if_cancelled(const GuiState& state)
{
    if (state.cancel_requested.load()) {
        throw std::runtime_error("operation canceled");
    }
}

static void glfw_error_callback(int error, const char* description)
{
    std::fprintf(stderr, "GLFW error %d: %s\n", error, description);
}

static bool path_is_regular_file(const std::string& path)
{
    std::ifstream file(path, std::ios::binary);
    return file.good();
}

static bool path_contains_token(const std::string& path, const std::string& token)
{
    std::string lower = path;
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return lower.find(token) != std::string::npos;
}

static bool is_e200_device(const std::string& device)
{
    return device == "E200";
}

static std::uint64_t file_size(const std::string& path)
{
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) {
        throw std::runtime_error("cannot open firmware package");
    }
    return static_cast<std::uint64_t>(file.tellg());
}

static std::string shell_quote(const std::string& value)
{
    std::string out = "'";
    for (char ch : value) {
        if (ch == '\'') {
            out += "'\\''";
        } else {
            out += ch;
        }
    }
    out += "'";
    return out;
}

static std::string trim_copy(std::string text)
{
    while (!text.empty() && (text.back() == '\n' || text.back() == '\r' ||
                             text.back() == ' ' || text.back() == '\t')) {
        text.pop_back();
    }
    std::size_t start = 0;
    while (start < text.size() &&
           (text[start] == ' ' || text[start] == '\t' ||
            text[start] == '\n' || text[start] == '\r')) {
        start++;
    }
    if (start != 0) {
        text.erase(0, start);
    }
    return text;
}

static std::string run_file_dialog()
{
    const char* home = std::getenv("HOME");
    const std::string start_dir = home ? home : ".";
    const std::vector<std::string> commands = {
        "zenity --file-selection --title='Select IQTAXI firmware package' "
        "--file-filter='FRM packages (*.frm) | *.frm' --file-filter='All files | *'",
        "kdialog --getopenfilename " + shell_quote(start_dir) +
            " '*.frm|FRM packages (*.frm)'"
    };

    for (const std::string& command : commands) {
        FILE* pipe = popen((command + " 2>/dev/null").c_str(), "r");
        if (!pipe) {
            continue;
        }

        char buffer[4096];
        std::string output;
        while (std::fgets(buffer, sizeof(buffer), pipe) != nullptr) {
            output += buffer;
        }
        const int rc = pclose(pipe);
        output = trim_copy(output);
        if (rc == 0 && !output.empty()) {
            return output;
        }
    }

    return {};
}

static void append_log(GuiState& state, const std::string& text)
{
    std::lock_guard<std::mutex> lock(state.mutex);
    state.log += text;
    if (state.log.size() > kLogLimitBytes) {
        state.log.erase(0, state.log.size() - kLogLimitBytes);
    }
}

static void set_status(GuiState& state, std::string status, bool error, int progress = -1)
{
    std::lock_guard<std::mutex> lock(state.mutex);
    state.status = std::move(status);
    state.error = error;
    if (progress >= 0) {
        state.progress = std::clamp(progress, 0, 100);
    }
}

static std::string read_sized_payload(TcpClient& client, const std::string& header,
                                      const std::string& context)
{
    const std::size_t space = header.find(' ');
    if (space == std::string::npos) {
        throw std::runtime_error("invalid " + context + " header: " + header);
    }
    const std::string size_text = header.substr(space + 1);
    const std::size_t size = static_cast<std::size_t>(std::stoull(size_text));
    if (size > kMaxResponseBytes) {
        throw std::runtime_error(context + " payload too large");
    }
    return client.recv_exact(size);
}

static void send_status_request(GuiState& state, std::string host, int port)
{
    try {
        set_status(state, "connecting", false, 0);
        append_log(state, "$ STATUS " + host + ":" + std::to_string(port) + "\n");
        TcpClient client(host, port);
        ActiveSocket active_socket(state, client.fd());
        throw_if_cancelled(state);
        const std::string command = "STATUS\n";
        client.send_all(command.data(), command.size());

        const std::string header = client.recv_line();
        if (header.rfind("ERR ", 0) == 0) {
            throw std::runtime_error(header.substr(4));
        }
        if (header.rfind("OK ", 0) != 0) {
            throw std::runtime_error("unexpected status response: " + header);
        }
        const std::string payload = read_sized_payload(client, header, "status");
        append_log(state, payload);
        if (payload.empty() || payload.back() != '\n') {
            append_log(state, "\n");
        }
        set_status(state, "service ready", false, 100);
    } catch (const std::exception& ex) {
        if (state.cancel_requested.load()) {
            append_log(state, "operation canceled\n");
            set_status(state, "operation canceled", false);
            return;
        }
        append_log(state, std::string("error: ") + ex.what() + "\n");
        set_status(state, ex.what(), true);
    }
}

static void send_update_request(GuiState& state, std::string host, int port,
                                std::string device,
                                std::string package_path, std::string mode, bool reboot)
{
    try {
        if (mode != "qspi" && mode != "sd") {
            throw std::runtime_error("unsupported firmware update mode");
        }
        if (is_e200_device(device) && mode == "qspi") {
            throw std::runtime_error(
                "E200 does not support QSPI firmware updates; use SD update. "
                "QSPI is intentionally left for the PlutoSDR-compatible firmware.");
        }
        if (!path_contains_token(package_path, mode)) {
            throw std::runtime_error("selected FRM path does not look like a " + mode + " package");
        }
        if (!path_is_regular_file(package_path)) {
            throw std::runtime_error("firmware package not found");
        }
        const std::uint64_t size = file_size(package_path);
        if (size == 0) {
            throw std::runtime_error("firmware package is empty");
        }

        {
            std::lock_guard<std::mutex> lock(state.mutex);
            state.log.clear();
            state.last_progress_log_line.clear();
            state.progress = 0;
            state.error = false;
            state.status = "connecting";
        }
        append_log(state, "$ UPDATE " + device + " " + mode + " " + host + ":" + std::to_string(port) +
                          " " + package_path + "\n");

        TcpClient client(host, port);
        ActiveSocket active_socket(state, client.fd());
        throw_if_cancelled(state);
        std::ostringstream header;
        header << "UPDATE " << mode << " " << (reboot ? 1 : 0) << " " << size << "\n";
        const std::string header_text = header.str();
        client.send_all(header_text.data(), header_text.size());

        std::ifstream file(package_path, std::ios::binary);
        if (!file) {
            throw std::runtime_error("cannot read firmware package");
        }

        std::vector<char> buffer(64u * 1024u);
        std::uint64_t sent = 0;
        while (file) {
            throw_if_cancelled(state);
            file.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
            const std::streamsize n = file.gcount();
            if (n <= 0) {
                break;
            }
            client.send_all(buffer.data(), static_cast<std::size_t>(n));
            sent += static_cast<std::uint64_t>(n);
            const int pct = size ? static_cast<int>((sent * 50u) / size) : 50;
            set_status(state, "uploading firmware package", false, pct);
        }

        bool script_reported_complete = false;
        bool reboot_progress_seen = false;
        while (true) {
            throw_if_cancelled(state);
            std::string line;
            try {
                line = client.recv_line();
            } catch (const std::exception&) {
                if (script_reported_complete || reboot_progress_seen) {
                    set_status(state,
                               reboot && reboot_progress_seen ?
                                   "firmware update complete, board is rebooting" :
                                   "firmware update complete",
                               false,
                               100);
                    break;
                }
                throw;
            }
            if (line.rfind("ERR ", 0) == 0) {
                throw std::runtime_error(line.substr(4));
            }
            if (line.rfind("PROGRESS ", 0) == 0) {
                std::istringstream iss(line);
                std::string tag;
                int pct = 0;
                iss >> tag >> pct;
                std::string message;
                std::getline(iss, message);
                message = trim_copy(message);
                if (pct >= 100 && message.find("Rebooting") != std::string::npos) {
                    reboot_progress_seen = true;
                }
                set_status(state, message.empty() ? "updating firmware" : message, false, pct);
                {
                    std::lock_guard<std::mutex> lock(state.mutex);
                    if (state.last_progress_log_line != line) {
                        state.log += line + "\n";
                        state.last_progress_log_line = line;
                        if (state.log.size() > kLogLimitBytes) {
                            state.log.erase(0, state.log.size() - kLogLimitBytes);
                        }
                    }
                }
                continue;
            }
            if (line.rfind("LOG ", 0) == 0) {
                const std::string log = read_sized_payload(client, line, "log");
                if (log.find("E206 firmware update complete") != std::string::npos ||
                    log.find("E200 firmware update complete") != std::string::npos) {
                    script_reported_complete = true;
                }
                append_log(state, log);
                continue;
            }
            if (line.rfind("FAIL ", 0) == 0) {
                const std::string failure = trim_copy(read_sized_payload(client, line, "failure"));
                throw std::runtime_error(failure.empty() ? "firmware update failed" : failure);
            }
            if (line.rfind("DONE ", 0) == 0) {
                const std::string done = read_sized_payload(client, line, "done");
                if (!done.empty()) {
                    append_log(state, done);
                    if (done.back() != '\n') {
                        append_log(state, "\n");
                    }
                }
                set_status(state, "firmware update complete", false, 100);
                break;
            }
            throw std::runtime_error("unexpected update response: " + line);
        }
    } catch (const std::exception& ex) {
        if (state.cancel_requested.load()) {
            append_log(state, "operation canceled\n");
            set_status(state, "operation canceled", false);
            return;
        }
        append_log(state, std::string("error: ") + ex.what() + "\n");
        set_status(state, ex.what(), true);
    }
}

template <typename Fn>
static void start_worker(GuiState& state, Fn&& fn)
{
    if (state.worker.joinable()) {
        state.worker.join();
    }
    state.cancel_requested.store(false);
    state.active_socket.store(-1);
    state.busy.store(true);
    state.worker = std::thread([&state, task = std::forward<Fn>(fn)]() mutable {
        task();
        state.busy.store(false);
    });
}

static void render_gui(GuiState& state)
{
    ImGuiIO& io = ImGui::GetIO();
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);
    ImGui::SetNextWindowSize(io.DisplaySize, ImGuiCond_Always);
    constexpr ImGuiWindowFlags window_flags =
        ImGuiWindowFlags_NoDecoration |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoBringToFrontOnFocus;
    ImGui::Begin("IQTAXI Firmware Update", nullptr, window_flags);

    const char* devices[] = {"E206", "E200"};
    ImGui::TextUnformatted("Device");
    ImGui::SameLine(92.0f);
    ImGui::SetNextItemWidth(140.0f);
    ImGui::Combo("##Device", &state.device_index, devices, IM_ARRAYSIZE(devices));
    const std::string selected_device = devices[state.device_index];
    const bool e200_selected = is_e200_device(selected_device);

    ImGui::TextUnformatted("Address");
    ImGui::SameLine(92.0f);
    ImGui::SetNextItemWidth(220.0f);
    ImGui::InputText("##Host", state.host, sizeof(state.host));
    ImGui::SameLine();
    ImGui::TextUnformatted("Port");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(90.0f);
    ImGui::InputInt("##Port", &state.port, 0, 0);

    ImGui::TextUnformatted("QSPI FRM");
    ImGui::SameLine(92.0f);
    ImGui::SetNextItemWidth(-92.0f);
    if (e200_selected) {
        ImGui::BeginDisabled();
    }
    ImGui::InputText("##QspiPackage", state.qspi_package_path, sizeof(state.qspi_package_path));
    ImGui::SameLine();
    if (ImGui::Button("Browse##Qspi")) {
        const std::string selected = run_file_dialog();
        if (!selected.empty()) {
            std::snprintf(state.qspi_package_path, sizeof(state.qspi_package_path), "%s", selected.c_str());
        } else {
            append_log(state, "file dialog unavailable or canceled\n");
        }
    }
    if (e200_selected) {
        ImGui::EndDisabled();
        ImGui::TextColored(ImVec4(0.95f, 0.60f, 0.18f, 1.0f),
                           "E200 QSPI update is disabled; use SD update.");
    }

    ImGui::TextUnformatted("SD FRM");
    ImGui::SameLine(92.0f);
    ImGui::SetNextItemWidth(-92.0f);
    ImGui::InputText("##SdPackage", state.sd_package_path, sizeof(state.sd_package_path));
    ImGui::SameLine();
    if (ImGui::Button("Browse##Sd")) {
        const std::string selected = run_file_dialog();
        if (!selected.empty()) {
            std::snprintf(state.sd_package_path, sizeof(state.sd_package_path), "%s", selected.c_str());
        } else {
            append_log(state, "file dialog unavailable or canceled\n");
        }
    }

    ImGui::Checkbox("Reboot after update", &state.reboot);
    ImGui::SameLine();
    ImGui::Checkbox("Auto scroll log", &state.auto_scroll);

    const bool busy = state.busy.load();
    if (busy) {
        ImGui::BeginDisabled();
    }
    if (ImGui::Button("Check Service")) {
        const std::string host = state.host;
        const int port = state.port;
        start_worker(state, [&state, host, port]() {
            send_status_request(state, host, port);
        });
    }
    ImGui::SameLine();
    if (e200_selected) {
        ImGui::BeginDisabled();
    }
    if (ImGui::Button("Update QSPI")) {
        const std::string host = state.host;
        const int port = state.port;
        const std::string device = selected_device;
        const std::string package_path = state.qspi_package_path;
        const bool reboot = state.reboot;
        start_worker(state, [&state, host, port, device, package_path, reboot]() {
            send_update_request(state, host, port, device, package_path, "qspi", reboot);
        });
    }
    if (e200_selected) {
        ImGui::EndDisabled();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
            ImGui::SetTooltip("E200 only supports SD firmware update.");
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Update SD")) {
        const std::string host = state.host;
        const int port = state.port;
        const std::string device = selected_device;
        const std::string package_path = state.sd_package_path;
        const bool reboot = state.reboot;
        start_worker(state, [&state, host, port, device, package_path, reboot]() {
            send_update_request(state, host, port, device, package_path, "sd", reboot);
        });
    }
    if (busy) {
        ImGui::EndDisabled();
    }
    ImGui::SameLine();
    if (ImGui::Button("Clear Log")) {
        std::lock_guard<std::mutex> lock(state.mutex);
        state.log.clear();
        state.last_progress_log_line.clear();
        state.progress = 0;
        state.status = "idle";
        state.error = false;
    }

    std::string status;
    std::string log;
    int progress = 0;
    bool error = false;
    {
        std::lock_guard<std::mutex> lock(state.mutex);
        status = state.status;
        log = state.log;
        progress = state.progress;
        error = state.error;
    }

    ImGui::ProgressBar(static_cast<float>(progress) / 100.0f, ImVec2(-1.0f, 0.0f));
    if (error) {
        ImGui::TextColored(ImVec4(1.0f, 0.25f, 0.25f, 1.0f), "%s", status.c_str());
    } else {
        ImGui::TextWrapped("%s", status.c_str());
    }

    ImGui::BeginChild("UpdateLog", ImVec2(0.0f, 0.0f), true,
                      ImGuiWindowFlags_HorizontalScrollbar);
    ImGui::TextUnformatted(log.empty() ? "idle" : log.c_str());
    if (state.auto_scroll && ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - 4.0f) {
        ImGui::SetScrollHereY(1.0f);
    }
    ImGui::EndChild();

    ImGui::End();
}

} // namespace

int main()
{
    glfwSetErrorCallback(glfw_error_callback);
    if (!glfwInit()) {
        return 1;
    }

    const char* glsl_version = "#version 130";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);

    GLFWwindow* window = glfwCreateWindow(900, 620, "IQTAXI Firmware Update", nullptr, nullptr);
    if (window == nullptr) {
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    if (glewInit() != GLEW_OK) {
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glsl_version);

    GuiState state;
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        render_gui(state);

        ImGui::Render();
        int display_w = 0;
        int display_h = 0;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(0.08f, 0.09f, 0.10f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }

    if (state.worker.joinable()) {
        request_cancel(state);
        state.worker.join();
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
