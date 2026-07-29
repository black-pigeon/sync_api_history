#include "src/driver/M300/m300_xdma_impl.hpp"
#include "src/driver/M300/m300_xdma_protocol.hpp"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

using namespace sdr::driver;

namespace {

constexpr std::size_t kPageBytes = 256u;
constexpr std::size_t kHandshakeBytes = 4096u;
constexpr std::size_t kEraseBlockBytes = 65536u;
constexpr auto kPollInterval = std::chrono::milliseconds(20);

struct Config
{
    std::string base = "/dev/xdma0";
    std::string bin_path;
    bool assume_yes = false;
    bool reboot = true;
};

void usage(const char* program)
{
    std::cout
        << "Usage: " << program << " --bin m300_update.bin [options]\n"
        << "Options:\n"
        << "  --base /dev/xdma0  XDMA device base (default /dev/xdma0)\n"
        << "  --yes              Skip the destructive-operation prompt\n"
        << "  --no-reboot        Do not reload Golden after programming\n"
        << "  --help              Show this help\n";
}

Config parse_args(int argc, char** argv)
{
    Config cfg;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        auto value = [&](const char* option) -> std::string {
            if (i + 1 >= argc)
                throw std::runtime_error(std::string("missing value for ") + option);
            return argv[++i];
        };

        if (arg == "--bin") {
            cfg.bin_path = value("--bin");
        } else if (arg == "--base") {
            cfg.base = value("--base");
        } else if (arg == "--yes") {
            cfg.assume_yes = true;
        } else if (arg == "--no-reboot") {
            cfg.reboot = false;
        } else if (arg == "--help" || arg == "-h") {
            usage(argv[0]);
            std::exit(0);
        } else {
            throw std::runtime_error("unknown argument: " + arg);
        }
    }

    if (cfg.bin_path.empty())
        throw std::runtime_error("--bin is required");
    return cfg;
}

std::vector<uint8_t> read_bin(const std::string& path)
{
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    if (!input)
        throw std::runtime_error("cannot open BIN: " + path);

    const std::streamoff end = input.tellg();
    if (end <= 0)
        throw std::runtime_error("BIN is empty: " + path);
    if (static_cast<uint64_t>(end) >
        static_cast<uint64_t>(M300_FLASH_BYTES - M300_FLASH_UPDATE_ADDR)) {
        throw std::runtime_error("BIN does not fit in the M300 Update slot");
    }

    std::vector<uint8_t> data(static_cast<std::size_t>(end));
    input.seekg(0, std::ios::beg);
    if (!input.read(reinterpret_cast<char*>(data.data()), end))
        throw std::runtime_error("failed to read BIN: " + path);
    return data;
}

uint32_t load_be32(const uint8_t* p)
{
    return (static_cast<uint32_t>(p[0]) << 24) |
           (static_cast<uint32_t>(p[1]) << 16) |
           (static_cast<uint32_t>(p[2]) << 8) |
           static_cast<uint32_t>(p[3]);
}

void validate_update_bin(const std::vector<uint8_t>& data)
{
    if ((data.size() % kPageBytes) != 0u)
        throw std::runtime_error("Update BIN size must be padded to a 256-byte boundary");

    const std::size_t header_bytes = std::min<std::size_t>(data.size(), 4096u);
    bool sync_found = false;
    bool wbstar_found = false;
    uint32_t wbstar = 0xffffffffu;

    for (std::size_t i = 0; i + 8u <= header_bytes; ++i) {
        if (data[i] == 0xaau && data[i + 1u] == 0x99u &&
            data[i + 2u] == 0x55u && data[i + 3u] == 0x66u) {
            sync_found = true;
        }
        if (data[i] == 0x30u && data[i + 1u] == 0x02u &&
            data[i + 2u] == 0x00u && data[i + 3u] == 0x01u) {
            wbstar = load_be32(data.data() + i + 4u);
            wbstar_found = true;
            break;
        }
    }

    if (!sync_found)
        throw std::runtime_error("BIN has no Xilinx sync word; use the generated m300_update.bin");
    if (!wbstar_found)
        throw std::runtime_error("BIN has no WBSTAR packet; cannot confirm that it is an Update image");
    if (wbstar != 0u) {
        throw std::runtime_error(
            "BIN WBSTAR is 0x" + [&] {
                std::ostringstream out;
                out << std::hex << std::setw(8) << std::setfill('0') << wbstar;
                return out.str();
            }() + "; refusing a Golden/combined image");
    }
}

template <typename Predicate>
uint32_t wait_status(const std::shared_ptr<m300_xdma_ctrl>& ctrl,
                     Predicate done,
                     std::chrono::steady_clock::duration timeout,
                     const char* operation)
{
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    for (;;) {
        const uint32_t status = ctrl->flash_status();
        if (done(status))
            return status;
        if (std::chrono::steady_clock::now() >= deadline)
            throw std::runtime_error(std::string(operation) + " timed out");
        std::this_thread::sleep_for(kPollInterval);
    }
}

void send_chunk(const sdr::core::xdma_zero_copy::sptr& tx,
                const uint8_t* data,
                std::size_t bytes)
{
    auto buffer = tx->get_send_buff(5.0, static_cast<uint32_t>(bytes));
    if (!buffer)
        throw std::runtime_error("timed out acquiring h2c_1 send buffer");
    if (buffer->size() < bytes)
        throw std::runtime_error("h2c_1 send buffer is smaller than the update chunk");

    std::memcpy(buffer->cast<void*>(), data, bytes);
    buffer->commit(bytes);
    buffer.reset(); // Releasing the managed buffer performs the XDMA write.
}

void confirm_update(const Config& cfg,
                    std::size_t bytes,
                    uint32_t erase_blocks)
{
    std::cout << "M300 firmware update plan:\n"
              << "  BIN:          " << cfg.bin_path << "\n"
              << "  bytes:        " << bytes << "\n"
              << "  Flash start:  0x" << std::hex << std::setw(8)
              << std::setfill('0') << M300_FLASH_UPDATE_ADDR << std::dec << "\n"
              << "  erase blocks: " << erase_blocks << " x 64 KiB\n"
              << "  reboot:       " << (cfg.reboot ? "Golden then Update" : "disabled") << "\n";

    if (cfg.assume_yes)
        return;

    std::cout << "Type UPDATE to erase and program the Update slot: " << std::flush;
    std::string answer;
    std::getline(std::cin, answer);
    if (answer != "UPDATE")
        throw std::runtime_error("update cancelled");
}

void run_update(const Config& cfg, const std::vector<uint8_t>& image)
{
    const uint32_t erase_blocks = static_cast<uint32_t>(
        (image.size() + kEraseBlockBytes - 1u) / kEraseBlockBytes);
    confirm_update(cfg, image.size(), erase_blocks);

    auto device = std::make_shared<M300XdmaImpl>(cfg.base, true);
    if (!device->isInitialSuccess())
        throw std::runtime_error("M300 device initialization failed: " + device->last_error());

    const auto ctrl = device->get_ctrl();
    const auto tx = device->get_tx_xport();
    if (!tx)
        throw std::runtime_error("M300 h2c_1 transport is unavailable");

    bool update_mode = false;
    bool programming = false;
    try {
        (void)ctrl->get_version();
        ctrl->set_flash_update_mode(true);
        update_mode = true;

        const uint32_t mode_status = ctrl->flash_status();
        if ((mode_status & M300_FLASH_STATUS_MODE) == 0u)
            throw std::runtime_error("FPGA did not enter Flash update mode");

        std::cout << "Erasing Update slot..." << std::flush;
        ctrl->configure_flash_erase(M300_FLASH_UPDATE_ADDR, erase_blocks);
        ctrl->start_flash_erase();
        wait_status(ctrl,
                    [](uint32_t status) {
                        return (status & M300_FLASH_STATUS_ERASE_DONE) != 0u;
                    },
                    std::chrono::minutes(10), "Flash erase");
        std::cout << " done\n";

        ctrl->start_flash_program(M300_FLASH_UPDATE_ADDR);
        programming = true;

        std::size_t sent = 0;
        unsigned last_percent = 0;
        while (sent < image.size()) {
            const std::size_t bytes =
                std::min<std::size_t>(kHandshakeBytes, image.size() - sent);
            send_chunk(tx, image.data() + sent, bytes);
            sent += bytes;

            if ((sent % kHandshakeBytes) == 0u) {
                wait_status(ctrl,
                            [](uint32_t status) {
                                return (status & M300_FLASH_STATUS_4K_DONE) != 0u;
                            },
                            std::chrono::seconds(30), "4 KiB page programming");
                ctrl->ack_flash_4k();
            }

            const unsigned percent = static_cast<unsigned>(sent * 100u / image.size());
            if (percent != last_percent) {
                std::cout << "\rProgramming: " << std::setw(3) << percent << "%" << std::flush;
                last_percent = percent;
            }
        }

        const auto fifo_deadline = std::chrono::steady_clock::now() + std::chrono::seconds(30);
        while (ctrl->flash_fifo_level() != 0u) {
            if (std::chrono::steady_clock::now() >= fifo_deadline)
                throw std::runtime_error("Flash FIFO drain timed out");
            std::this_thread::sleep_for(kPollInterval);
        }

        ctrl->stop_flash_program();
        wait_status(ctrl,
                    [](uint32_t status) {
                        return (status & M300_FLASH_STATUS_BUSY) == 0u;
                    },
                    std::chrono::seconds(30), "final page programming");
        programming = false;
        ctrl->set_flash_update_mode(false);
        update_mode = false;
        std::cout << "\rProgramming: 100%\nUpdate BIN written successfully.\n";

        if (cfg.reboot) {
            std::cout << "Reloading Golden at address 0; PCIe will disconnect...\n";
            ctrl->multiboot(0u);
        }
    } catch (...) {
        if (programming) {
            try {
                ctrl->stop_flash_program();
            } catch (...) {
            }
        }
        if (update_mode) {
            try {
                ctrl->set_flash_update_mode(false);
            } catch (...) {
            }
        }
        throw;
    }
}

} // namespace

int main(int argc, char** argv)
{
    try {
        const Config cfg = parse_args(argc, argv);
        const std::vector<uint8_t> image = read_bin(cfg.bin_path);
        validate_update_bin(image);
        run_update(cfg, image);
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "m300_flash_update: " << ex.what() << "\n";
        return 1;
    }
}
