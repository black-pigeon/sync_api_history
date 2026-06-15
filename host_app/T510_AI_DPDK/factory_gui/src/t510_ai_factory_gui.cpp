#define GLFW_INCLUDE_NONE
#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include "imgui.h"

#include <openssl/bio.h>
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/rsa.h>

#include <array>
#include <atomic>
#include <chrono>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iomanip>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#ifndef T510_AI_REPO_ROOT
#define T510_AI_REPO_ROOT "."
#endif

#ifndef T510_AI_AUTH_PUBLIC_OVERLAY
#define T510_AI_AUTH_PUBLIC_OVERLAY "board/t510-ai/buildroot/rootfs-overlay/etc/t510-ai/auth-public.pem"
#endif

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#endif

namespace {

namespace fs = std::filesystem;

constexpr const char* kAuthFormat = "t510-ai-hardware-auth-v1";
constexpr const char* kBoardKeyFormat = "t510-ai-board-key-v1";
constexpr const char* kAuthVendor = "microphase";
constexpr const char* kAuthProduct = "t510-ai";
constexpr std::size_t kMaxFactoryResponse = 64U * 1024U;
constexpr std::size_t kBoardIdHexLen = 32U;

std::atomic<bool> g_busy{false};
std::thread g_worker;
std::mutex g_log_mutex;
std::string g_log = "Ready.\n";

#ifdef _WIN32
using socket_t = SOCKET;
constexpr socket_t kInvalidSocket = INVALID_SOCKET;
#else
using socket_t = int;
constexpr socket_t kInvalidSocket = -1;
#endif

struct socket_runtime
{
    socket_runtime()
    {
#ifdef _WIN32
        WSADATA data{};
        if (WSAStartup(MAKEWORD(2, 2), &data) != 0) {
            throw std::runtime_error("WSAStartup failed");
        }
#endif
    }

    ~socket_runtime()
    {
#ifdef _WIN32
        WSACleanup();
#endif
    }
};

struct socket_guard
{
    socket_t fd = kInvalidSocket;

    ~socket_guard()
    {
        close();
    }

    socket_guard() = default;
    socket_guard(const socket_guard&) = delete;
    socket_guard& operator=(const socket_guard&) = delete;
    socket_guard(socket_guard&& other) noexcept
        : fd(other.fd)
    {
        other.fd = kInvalidSocket;
    }

    socket_guard& operator=(socket_guard&& other) noexcept
    {
        if (this != &other) {
            close();
            fd = other.fd;
            other.fd = kInvalidSocket;
        }
        return *this;
    }

    void close()
    {
        if (fd == kInvalidSocket) {
            return;
        }
#ifdef _WIN32
        closesocket(fd);
#else
        ::close(fd);
#endif
        fd = kInvalidSocket;
    }
};

struct cleanup_guard
{
    std::function<void()> fn;

    ~cleanup_guard()
    {
        if (fn) {
            fn();
        }
    }
};

void append_log(const std::string& text)
{
    std::lock_guard<std::mutex> lock(g_log_mutex);
    g_log += text;
    if (!g_log.empty() && g_log.back() != '\n') {
        g_log += '\n';
    }
}

std::string snapshot_log()
{
    std::lock_guard<std::mutex> lock(g_log_mutex);
    return g_log;
}

void append_task_log(const std::string& title, const std::string& text, bool ok)
{
    std::lock_guard<std::mutex> lock(g_log_mutex);
    g_log += "\n== " + title + " ==\n";
    g_log += text;
    if (!g_log.empty() && g_log.back() != '\n') {
        g_log += '\n';
    }
    g_log += ok ? (title + " OK\n") : (title + " FAILED\n");
}

std::string trim_copy(std::string text)
{
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return {};
    }
    const auto last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

std::unordered_map<std::string, std::string> parse_key_value_text(const std::string& text)
{
    std::unordered_map<std::string, std::string> values;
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
            throw std::runtime_error("invalid key=value text");
        }
        values[trim_copy(line.substr(first, eq - first))] = trim_copy(line.substr(eq + 1));
    }
    return values;
}

std::string normalize_hex(const std::string& value)
{
    std::string out;
    out.reserve(value.size());
    for (const unsigned char ch : value) {
        if (std::isxdigit(ch)) {
            out.push_back(static_cast<char>(std::tolower(ch)));
        }
    }
    return out;
}

bool is_even_hex(const std::string& value)
{
    return !value.empty() && (value.size() % 2U) == 0U &&
           std::all_of(value.begin(), value.end(), [](const unsigned char ch) {
               return std::isxdigit(ch) != 0;
           });
}

std::string bytes_to_hex(const unsigned char* data, std::size_t size)
{
    static constexpr char kHex[] = "0123456789abcdef";
    std::string out(size * 2U, '0');
    for (std::size_t i = 0; i < size; ++i) {
        out[i * 2U] = kHex[(data[i] >> 4U) & 0x0fU];
        out[i * 2U + 1U] = kHex[data[i] & 0x0fU];
    }
    return out;
}

std::string base64_encode(const std::vector<unsigned char>& data)
{
    BIO* b64 = BIO_new(BIO_f_base64());
    BIO* mem = BIO_new(BIO_s_mem());
    if (!b64 || !mem) {
        BIO_free_all(b64);
        BIO_free_all(mem);
        throw std::runtime_error("create OpenSSL base64 encoder failed");
    }
    BIO_set_flags(b64, BIO_FLAGS_BASE64_NO_NL);
    BIO_push(b64, mem);
    if (BIO_write(b64, data.data(), static_cast<int>(data.size())) <= 0 ||
        BIO_flush(b64) != 1) {
        BIO_free_all(b64);
        throw std::runtime_error("base64 encode failed");
    }
    BUF_MEM* ptr = nullptr;
    BIO_get_mem_ptr(b64, &ptr);
    std::string out(ptr && ptr->data ? std::string(ptr->data, ptr->length) : std::string{});
    BIO_free_all(b64);
    return out;
}

std::string path_join(const std::string& base, const std::string& leaf)
{
    if (base.empty() || base == ".") {
        return leaf;
    }
    if (base.back() == '/') {
        return base + leaf;
    }
    return base + "/" + leaf;
}

void ensure_parent_dir(const fs::path& path)
{
    const auto parent = path.parent_path();
    if (parent.empty()) {
        return;
    }
    std::error_code ec;
    fs::create_directories(parent, ec);
    if (ec) {
        throw std::runtime_error("create directory failed: " + parent.generic_string() +
                                 ": " + ec.message());
    }
}

std::string read_file_text(const std::string& path)
{
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw std::runtime_error("open file failed: " + path);
    }
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

void write_file_text(const std::string& path, const std::string& text, int chmod_mode = -1)
{
    const fs::path out_path(path);
    ensure_parent_dir(out_path);
    std::ofstream out(out_path, std::ios::binary | std::ios::trunc);
    if (!out) {
        throw std::runtime_error("open file for write failed: " + path);
    }
    out.write(text.data(), static_cast<std::streamsize>(text.size()));
    if (!out) {
        throw std::runtime_error("write file failed: " + path);
    }
#ifndef _WIN32
    if (chmod_mode >= 0) {
        chmod(path.c_str(), static_cast<mode_t>(chmod_mode));
    }
#else
    (void)chmod_mode;
#endif
}

std::string timestamp_text()
{
    const auto now = std::chrono::system_clock::now();
    const std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    std::ostringstream out;
    out << std::put_time(&tm, "%Y%m%d-%H%M%S");
    return out.str();
}

bool send_all(socket_t fd, const void* data, std::size_t size)
{
    const char* p = static_cast<const char*>(data);
    std::size_t sent = 0;
    while (sent < size) {
#ifdef _WIN32
        const int n = ::send(fd, p + sent, static_cast<int>(size - sent), 0);
#else
        const ssize_t n = ::send(fd, p + sent, size - sent, 0);
#endif
        if (n <= 0) {
            return false;
        }
        sent += static_cast<std::size_t>(n);
    }
    return true;
}

bool recv_exact(socket_t fd, void* data, std::size_t size)
{
    char* p = static_cast<char*>(data);
    std::size_t got = 0;
    while (got < size) {
#ifdef _WIN32
        const int n = ::recv(fd, p + got, static_cast<int>(size - got), 0);
#else
        const ssize_t n = ::recv(fd, p + got, size - got, 0);
#endif
        if (n <= 0) {
            return false;
        }
        got += static_cast<std::size_t>(n);
    }
    return true;
}

std::string recv_line(socket_t fd, std::size_t max_len = 1024)
{
    std::string line;
    while (line.size() < max_len) {
        char ch = '\0';
        if (!recv_exact(fd, &ch, 1)) {
            throw std::runtime_error("connection closed while reading response");
        }
        if (ch == '\n') {
            return line;
        }
        if (ch != '\r') {
            line.push_back(ch);
        }
    }
    throw std::runtime_error("factory response line is too long");
}

socket_guard connect_factory_service(const std::string& host, int port)
{
    socket_runtime sockets;
    (void)sockets;

    addrinfo hints{};
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_family = AF_UNSPEC;
    addrinfo* result = nullptr;
    const std::string port_text = std::to_string(port);
    if (getaddrinfo(host.c_str(), port_text.c_str(), &hints, &result) != 0 || !result) {
        throw std::runtime_error("resolve target failed: " + host);
    }

    socket_guard sock;
    for (addrinfo* rp = result; rp; rp = rp->ai_next) {
        const socket_t fd = ::socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (fd == kInvalidSocket) {
            continue;
        }
        if (::connect(fd, rp->ai_addr, static_cast<int>(rp->ai_addrlen)) == 0) {
            sock.fd = fd;
            break;
        }
#ifdef _WIN32
        closesocket(fd);
#else
        ::close(fd);
#endif
    }
    freeaddrinfo(result);
    if (sock.fd == kInvalidSocket) {
        throw std::runtime_error("connect factory service failed: " + host + ":" + port_text);
    }
    return sock;
}

std::string factory_request(const std::string& host,
                            int port,
                            const std::string& command,
                            const std::string& payload = {})
{
    socket_guard sock = connect_factory_service(host, port);
    const std::string header = command + "\n";
    if (!send_all(sock.fd, header.data(), header.size()) ||
        (!payload.empty() && !send_all(sock.fd, payload.data(), payload.size()))) {
        throw std::runtime_error("send factory request failed");
    }

    const std::string line = recv_line(sock.fd);
    if (line.rfind("ERR ", 0) == 0) {
        throw std::runtime_error(line.substr(4));
    }

    std::istringstream iss(line);
    std::string tag;
    std::uint64_t size = 0;
    iss >> tag >> size;
    if (!iss || size > kMaxFactoryResponse) {
        throw std::runtime_error("invalid factory response header: " + line);
    }

    std::string data(static_cast<std::size_t>(size), '\0');
    if (size > 0 && !recv_exact(sock.fd, data.data(), data.size())) {
        throw std::runtime_error("read factory response payload failed");
    }
    if (tag == "OK") {
        return data;
    }
    if (tag == "FAIL") {
        throw std::runtime_error(trim_copy(data).empty() ? "factory command failed" : trim_copy(data));
    }
    throw std::runtime_error("invalid factory response tag: " + tag);
}

std::string board_id_from_material(const std::string& qspi_uid, const std::string& dna)
{
    const std::string material =
        "t510-ai-board-id-v1\nqspi_unique_id=" + qspi_uid + "\nzynqmp_dna=" + dna + "\n";
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    if (!ctx) {
        throw std::runtime_error("create SHA256 context failed");
    }
    unsigned char digest[EVP_MAX_MD_SIZE] = {};
    unsigned int digest_len = 0;
    const bool ok = EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr) == 1 &&
                    EVP_DigestUpdate(ctx, material.data(), material.size()) == 1 &&
                    EVP_DigestFinal_ex(ctx, digest, &digest_len) == 1 && digest_len >= 16U;
    EVP_MD_CTX_free(ctx);
    if (!ok) {
        throw std::runtime_error("compute board ID failed");
    }
    return bytes_to_hex(digest, 16U);
}

struct board_key
{
    std::string text;
    std::string board_id;
    std::string qspi_uid;
    std::string dna;
};

board_key parse_board_key(const std::string& text)
{
    const auto values = parse_key_value_text(text);
    const auto format = values.find("format");
    if (format == values.end() || format->second != kBoardKeyFormat) {
        throw std::runtime_error("board key response has invalid format");
    }
    board_key key;
    key.text = text;
    auto qspi = values.find("qspi_unique_id");
    auto dna = values.find("zynqmp_dna");
    if (qspi == values.end() || dna == values.end()) {
        throw std::runtime_error("board key response is missing material");
    }
    key.qspi_uid = normalize_hex(qspi->second);
    key.dna = normalize_hex(dna->second);
    if (!is_even_hex(key.qspi_uid)) {
        throw std::runtime_error("board QSPI unique ID is invalid");
    }
    if (key.dna.size() != 24U || !is_even_hex(key.dna)) {
        throw std::runtime_error("board ZynqMP DNA is invalid");
    }
    auto board_id = values.find("board_id");
    key.board_id = board_id == values.end() ? board_id_from_material(key.qspi_uid, key.dna)
                                             : normalize_hex(board_id->second);
    if (key.board_id.size() != kBoardIdHexLen || !is_even_hex(key.board_id)) {
        throw std::runtime_error("board ID is invalid");
    }
    return key;
}

std::string signed_text_for_board(const board_key& key)
{
    return std::string("format=") + kAuthFormat + "\n" +
           "vendor=" + kAuthVendor + "\n" +
           "product=" + kAuthProduct + "\n" +
           "qspi_unique_id=" + key.qspi_uid + "\n" +
           "zynqmp_dna=" + key.dna + "\n";
}

EVP_PKEY* read_private_key(const std::string& path)
{
    BIO* bio = BIO_new_file(path.c_str(), "r");
    if (!bio) {
        throw std::runtime_error("open private key failed: " + path);
    }
    EVP_PKEY* key = PEM_read_bio_PrivateKey(bio, nullptr, nullptr, nullptr);
    BIO_free(bio);
    if (!key) {
        throw std::runtime_error("read private key failed: " + path);
    }
    return key;
}

EVP_PKEY* read_public_key(const std::string& path)
{
    BIO* bio = BIO_new_file(path.c_str(), "r");
    if (!bio) {
        throw std::runtime_error("open public key failed: " + path);
    }
    EVP_PKEY* key = PEM_read_bio_PUBKEY(bio, nullptr, nullptr, nullptr);
    BIO_free(bio);
    if (!key) {
        throw std::runtime_error("read public key failed: " + path);
    }
    return key;
}

std::vector<unsigned char> sign_text(const std::string& private_key_path, const std::string& text)
{
    EVP_PKEY* key = read_private_key(private_key_path);
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    if (!ctx) {
        EVP_PKEY_free(key);
        throw std::runtime_error("create signing context failed");
    }
    std::size_t sig_len = 0;
    bool ok = EVP_DigestSignInit(ctx, nullptr, EVP_sha256(), nullptr, key) == 1 &&
              EVP_DigestSignUpdate(ctx, text.data(), text.size()) == 1 &&
              EVP_DigestSignFinal(ctx, nullptr, &sig_len) == 1;
    std::vector<unsigned char> sig(sig_len);
    if (ok) {
        ok = EVP_DigestSignFinal(ctx, sig.data(), &sig_len) == 1;
        sig.resize(sig_len);
    }
    EVP_MD_CTX_free(ctx);
    EVP_PKEY_free(key);
    if (!ok) {
        throw std::runtime_error("sign authorization failed");
    }
    return sig;
}

void verify_text_signature(const std::string& public_key_path,
                           const std::string& text,
                           const std::vector<unsigned char>& sig)
{
    if (public_key_path.empty()) {
        return;
    }
    EVP_PKEY* key = read_public_key(public_key_path);
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    if (!ctx) {
        EVP_PKEY_free(key);
        throw std::runtime_error("create verification context failed");
    }
    const bool ok = EVP_DigestVerifyInit(ctx, nullptr, EVP_sha256(), nullptr, key) == 1 &&
                    EVP_DigestVerifyUpdate(ctx, text.data(), text.size()) == 1 &&
                    EVP_DigestVerifyFinal(ctx, sig.data(), sig.size()) == 1;
    EVP_MD_CTX_free(ctx);
    EVP_PKEY_free(key);
    if (!ok) {
        throw std::runtime_error("private key does not match selected public key");
    }
}

std::string build_auth_text(const board_key& key,
                            const std::string& private_key_path,
                            const std::string& public_key_path)
{
    const std::string signed_text = signed_text_for_board(key);
    const auto sig = sign_text(private_key_path, signed_text);
    verify_text_signature(public_key_path, signed_text, sig);
    return signed_text + "signature=" + base64_encode(sig) + "\n";
}

board_key read_board_key_tcp(const std::string& host, int port)
{
    return parse_board_key(factory_request(host, port, "GET_KEY_MATERIAL"));
}

std::string verify_eeprom_tcp(const std::string& host, int port, const std::string& eeprom)
{
    std::string command = "CHECK_AUTH";
    if (!eeprom.empty()) {
        command += " " + eeprom;
    }
    return factory_request(host, port, command);
}

std::string write_auth_tcp(const std::string& host,
                           int port,
                           const std::string& auth_text,
                           const std::string& eeprom)
{
    std::string command = "WRITE_AUTH " + std::to_string(auth_text.size());
    if (!eeprom.empty()) {
        command += " " + eeprom;
    }
    return factory_request(host, port, command, auth_text);
}

void save_artifacts(const std::string& artifacts_dir, const board_key& key, const std::string& auth)
{
    if (artifacts_dir.empty()) {
        return;
    }
    const fs::path out_dir = fs::path(artifacts_dir) / (key.board_id + "-" + timestamp_text());
    ensure_parent_dir(out_dir / "x");
    write_file_text((out_dir / "t510-ai-board-key.txt").string(), key.text);
    write_file_text((out_dir / "t510-ai-auth.txt").string(), auth);
}

std::string read_board_key_report(const std::string& host, int port)
{
    const auto key = read_board_key_tcp(host, port);
    return "format=" + std::string(kBoardKeyFormat) + "\n" +
           "board_id=" + key.board_id + "\n" +
           "qspi_unique_id=" + key.qspi_uid + "\n" +
           "zynqmp_dna=" + key.dna + "\n";
}

std::string program_and_verify(const std::string& host,
                               int port,
                               const std::string& private_key_path,
                               const std::string& public_key_path,
                               const std::string& artifacts_dir,
                               const std::string& eeprom)
{
    std::ostringstream log;
    log << "reading board key from " << host << ":" << port << "...\n";
    const auto key = read_board_key_tcp(host, port);
    const auto auth = build_auth_text(key, private_key_path, public_key_path);
    save_artifacts(artifacts_dir, key, auth);
    log << "saved artifacts: " << artifacts_dir << "\n";
    log << "programming EEPROM on " << host << ":" << port << "...\n";
    log << write_auth_tcp(host, port, auth, eeprom);
    log << "verifying EEPROM authorization on " << host << ":" << port << "...\n";
    log << verify_eeprom_tcp(host, port, eeprom);
    log << "T510-AI factory authorization complete: board_id=" << key.board_id << "\n";
    return log.str();
}

void generate_key_pair(const std::string& private_key_path,
                       const std::string& public_key_path,
                       const std::string& overlay_public_key_path)
{
    EVP_PKEY_CTX* ctx = EVP_PKEY_CTX_new_id(EVP_PKEY_RSA, nullptr);
    if (!ctx) {
        throw std::runtime_error("create RSA key context failed");
    }
    EVP_PKEY* pkey = nullptr;
    const bool ok = EVP_PKEY_keygen_init(ctx) == 1 &&
                    EVP_PKEY_CTX_set_rsa_keygen_bits(ctx, 3072) == 1 &&
                    EVP_PKEY_keygen(ctx, &pkey) == 1;
    EVP_PKEY_CTX_free(ctx);
    if (!ok || !pkey) {
        EVP_PKEY_free(pkey);
        throw std::runtime_error("generate RSA key pair failed");
    }

    ensure_parent_dir(private_key_path);
    BIO* priv = BIO_new_file(private_key_path.c_str(), "w");
    if (!priv || PEM_write_bio_PrivateKey(priv, pkey, nullptr, nullptr, 0, nullptr, nullptr) != 1) {
        BIO_free(priv);
        EVP_PKEY_free(pkey);
        throw std::runtime_error("write private key failed: " + private_key_path);
    }
    BIO_free(priv);
#ifndef _WIN32
    chmod(private_key_path.c_str(), 0400);
#endif

    ensure_parent_dir(public_key_path);
    BIO* pub = BIO_new_file(public_key_path.c_str(), "w");
    if (!pub || PEM_write_bio_PUBKEY(pub, pkey) != 1) {
        BIO_free(pub);
        EVP_PKEY_free(pkey);
        throw std::runtime_error("write public key failed: " + public_key_path);
    }
    BIO_free(pub);
    EVP_PKEY_free(pkey);

    if (!overlay_public_key_path.empty()) {
        write_file_text(overlay_public_key_path, read_file_text(public_key_path));
    }
}

template <typename Fn>
void start_task(const std::string& title, Fn fn)
{
    if (g_busy.load()) {
        return;
    }
    if (g_worker.joinable()) {
        g_worker.join();
    }
    {
        std::lock_guard<std::mutex> lock(g_log_mutex);
        g_log += "\n== " + title + " ==\n";
    }

    g_busy.store(true);
    g_worker = std::thread([title, fn]() mutable {
        std::string output;
        bool ok = false;
        try {
            output = fn();
            ok = true;
        } catch (const std::exception& ex) {
            output = std::string("error: ") + ex.what() + "\n";
        }
        append_task_log(title, output, ok);
        g_busy.store(false);
    });
}

void apply_style()
{
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 0.0f;
    style.FrameRounding = 4.0f;
    style.GrabRounding = 4.0f;
    style.TabRounding = 4.0f;
    style.WindowBorderSize = 0.0f;

    ImVec4* colors = style.Colors;
    colors[ImGuiCol_WindowBg] = ImVec4(0.05f, 0.06f, 0.07f, 1.0f);
    colors[ImGuiCol_ChildBg] = ImVec4(0.08f, 0.09f, 0.10f, 1.0f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.14f, 0.16f, 0.18f, 1.0f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.20f, 0.23f, 0.25f, 1.0f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.24f, 0.29f, 0.31f, 1.0f);
    colors[ImGuiCol_Button] = ImVec4(0.12f, 0.33f, 0.42f, 1.0f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.16f, 0.47f, 0.58f, 1.0f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.13f, 0.58f, 0.67f, 1.0f);
    colors[ImGuiCol_Header] = ImVec4(0.12f, 0.27f, 0.33f, 1.0f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.15f, 0.40f, 0.48f, 1.0f);
    colors[ImGuiCol_Text] = ImVec4(0.90f, 0.94f, 0.96f, 1.0f);
    colors[ImGuiCol_TextDisabled] = ImVec4(0.48f, 0.54f, 0.58f, 1.0f);
}

bool labeled_input_text(const char* label, char* buffer, std::size_t buffer_size)
{
    ImGui::TextUnformatted(label);
    ImGui::SetNextItemWidth(-1.0f);
    return ImGui::InputText((std::string("##") + label).c_str(), buffer, buffer_size);
}

bool labeled_input_int(const char* label, int* value)
{
    ImGui::TextUnformatted(label);
    ImGui::SetNextItemWidth(-1.0f);
    return ImGui::InputInt((std::string("##") + label).c_str(), value);
}

} // namespace

int main()
{
    if (!glfwInit()) {
        std::fprintf(stderr, "glfwInit failed\n");
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    GLFWwindow* window = glfwCreateWindow(980, 720, "T510-AI Factory Authorization", nullptr, nullptr);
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

    cleanup_guard cleanup{[&]() {
        if (g_worker.joinable()) {
            g_worker.join();
        }
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        glfwDestroyWindow(window);
        glfwTerminate();
    }};

    char device_ip[128] = "192.168.10.3";
    int factory_port = 49312;
    char private_key[512] = "";
    char public_key[512] = "";
    char artifacts_dir[512] = "";
    char remote_eeprom[512] = "";
    const std::string repo_root = T510_AI_REPO_ROOT;
    std::snprintf(private_key,
                  sizeof(private_key),
                  "%s",
                  path_join(repo_root, "factory-auth/t510-ai/microphase-factory-private.pem").c_str());
    std::snprintf(public_key,
                  sizeof(public_key),
                  "%s",
                  path_join(repo_root, "factory-auth/t510-ai/microphase-factory-public.pem").c_str());
    std::snprintf(artifacts_dir,
                  sizeof(artifacts_dir),
                  "%s",
                  path_join(repo_root, "factory-auth/t510-ai/artifacts").c_str());

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        const ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->WorkPos);
        ImGui::SetNextWindowSize(viewport->WorkSize);
        ImGui::Begin(
            "T510-AI Factory Authorization",
            nullptr,
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove
                | ImGuiWindowFlags_NoCollapse);

        ImGui::TextColored(ImVec4(0.42f, 0.86f, 0.96f, 1.0f), "T510-AI Factory Authorization");
        ImGui::SameLine();
        ImGui::TextDisabled("EEPROM signing and verification");
        ImGui::Separator();

        ImGui::BeginChild("ConfigPane", ImVec2(430.0f, 0.0f), true);
        ImGui::TextColored(ImVec4(0.42f, 0.86f, 0.96f, 1.0f), "Target");
        labeled_input_text("Device IP", device_ip, sizeof(device_ip));
        labeled_input_int("Factory Port", &factory_port);
        if (factory_port < 1) {
            factory_port = 1;
        } else if (factory_port > 65535) {
            factory_port = 65535;
        }
        labeled_input_text("Remote EEPROM", remote_eeprom, sizeof(remote_eeprom));
        ImGui::Spacing();

        ImGui::TextColored(ImVec4(0.42f, 0.86f, 0.96f, 1.0f), "Factory Key");
        labeled_input_text("Private Key", private_key, sizeof(private_key));
        labeled_input_text("Public Key", public_key, sizeof(public_key));
        labeled_input_text("Artifacts Dir", artifacts_dir, sizeof(artifacts_dir));

        const bool busy = g_busy.load();
        ImGui::Spacing();
        ImGui::BeginDisabled(busy);
        if (ImGui::Button("Generate Key Pair", ImVec2(-1.0f, 0.0f))) {
            const std::string priv = private_key;
            const std::string pub = public_key;
            const std::string overlay_pub = T510_AI_AUTH_PUBLIC_OVERLAY;
            start_task("Generate factory key pair", [priv, pub, overlay_pub]() {
                generate_key_pair(priv, pub, overlay_pub);
                return "generated private key: " + priv + "\n"
                       "generated public key: " + pub + "\n"
                       "updated board image public key overlay: " + overlay_pub + "\n";
            });
        }
        if (ImGui::Button("Read Board Key", ImVec2(-1.0f, 0.0f))) {
            const std::string host = device_ip;
            const int port = factory_port;
            start_task("Read board key", [host, port]() {
                return read_board_key_report(host, port);
            });
        }
        if (ImGui::Button("Program EEPROM And Verify", ImVec2(-1.0f, 0.0f))) {
            const std::string host = device_ip;
            const int port = factory_port;
            const std::string priv = private_key;
            const std::string pub = public_key;
            const std::string artifacts = artifacts_dir;
            const std::string eeprom = remote_eeprom;
            start_task("Program EEPROM and verify", [host, port, priv, pub, artifacts, eeprom]() {
                return program_and_verify(host, port, priv, pub, artifacts, eeprom);
            });
        }
        if (ImGui::Button("Verify EEPROM", ImVec2(-1.0f, 0.0f))) {
            const std::string host = device_ip;
            const int port = factory_port;
            const std::string eeprom = remote_eeprom;
            start_task("Verify EEPROM", [host, port, eeprom]() {
                return verify_eeprom_tcp(host, port, eeprom);
            });
        }
        ImGui::EndDisabled();
        if (busy) {
            ImGui::TextDisabled("Working...");
        }
        ImGui::EndChild();

        ImGui::SameLine();
        ImGui::BeginChild("LogPane", ImVec2(0.0f, 0.0f), true);
        ImGui::TextColored(ImVec4(0.42f, 0.86f, 0.96f, 1.0f), "Output");
        ImGui::Separator();
        const std::string log = snapshot_log();
        std::vector<char> log_buffer(log.begin(), log.end());
        log_buffer.push_back('\0');
        ImGui::InputTextMultiline(
            "##log",
            log_buffer.data(),
            log_buffer.size(),
            ImVec2(-1.0f, -1.0f),
            ImGuiInputTextFlags_ReadOnly);
        ImGui::EndChild();

        ImGui::End();
        ImGui::Render();

        int display_w = 0;
        int display_h = 0;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(0.05f, 0.06f, 0.07f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    return 0;
}
