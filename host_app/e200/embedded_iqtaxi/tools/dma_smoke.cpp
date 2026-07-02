#include "embedded_iqtaxi/axi_dma_channel.hpp"

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void usage(const char* argv0)
{
    std::cerr
        << "Usage: " << argv0 << " [--device PATH] [--block BYTES] [--reset] [--dump-regs]\n"
        << "       " << argv0 << " [--device PATH] --rx BYTES --out FILE\n"
        << "       " << argv0 << " [--device PATH] --tx FILE\n";
}

std::size_t parse_size(const std::string& text)
{
    std::size_t pos = 0;
    const auto value = std::stoull(text, &pos, 0);
    if (pos != text.size())
        throw std::runtime_error("invalid size: " + text);
    return static_cast<std::size_t>(value);
}

std::vector<std::uint8_t> read_file(const std::string& path)
{
    std::ifstream in(path, std::ios::binary);
    if (!in)
        throw std::runtime_error("failed to open input file: " + path);
    return std::vector<std::uint8_t>(
        std::istreambuf_iterator<char>(in),
        std::istreambuf_iterator<char>());
}

void write_file(const std::string& path, const std::uint8_t* data, std::size_t bytes)
{
    std::ofstream out(path, std::ios::binary);
    if (!out)
        throw std::runtime_error("failed to open output file: " + path);
    out.write(reinterpret_cast<const char*>(data), static_cast<std::streamsize>(bytes));
}

} // namespace

int main(int argc, char** argv)
{
    embedded_iqtaxi::AxiDmaConfig config;
    bool do_reset = false;
    bool do_dump_regs = false;
    std::size_t rx_bytes = 0;
    std::string out_file;
    std::string tx_file;

    try {
        for (int i = 1; i < argc; ++i) {
            const std::string arg = argv[i];
            if (arg == "--device" && i + 1 < argc) {
                config.device = argv[++i];
            } else if (arg == "--block" && i + 1 < argc) {
                config.block_bytes = parse_size(argv[++i]);
            } else if (arg == "--reset") {
                do_reset = true;
            } else if (arg == "--dump-regs") {
                do_dump_regs = true;
            } else if (arg == "--rx" && i + 1 < argc) {
                rx_bytes = parse_size(argv[++i]);
            } else if (arg == "--out" && i + 1 < argc) {
                out_file = argv[++i];
            } else if (arg == "--tx" && i + 1 < argc) {
                tx_file = argv[++i];
            } else if (arg == "--help" || arg == "-h") {
                usage(argv[0]);
                return 0;
            } else {
                usage(argv[0]);
                return 2;
            }
        }

        embedded_iqtaxi::AxiDmaChannel dma(config);
        dma.open();
        std::cout << "DMA ready: " << dma.device()
                  << ", block_bytes=" << dma.block_bytes() << "\n";

        if (do_reset) {
            dma.reset();
            std::cout << "DMA reset complete\n";
        }
        if (do_dump_regs)
            dma.dump_regs();

        if (!tx_file.empty()) {
            const auto data = read_file(tx_file);
            if (data.empty() || data.size() > dma.block_bytes())
                throw std::runtime_error("TX file size must be 1..block_bytes");
            std::copy(data.begin(), data.end(), dma.tx_buffer());
            dma.transmit(data.size());
            std::cout << "TX complete: " << data.size() << " bytes\n";
        }

        if (rx_bytes != 0) {
            if (out_file.empty())
                throw std::runtime_error("--rx requires --out");
            dma.receive(rx_bytes);
            write_file(out_file, dma.rx_buffer(), rx_bytes);
            std::cout << "RX complete: " << rx_bytes << " bytes -> " << out_file << "\n";
        }

        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "embedded_iqtaxi_dma_smoke: " << ex.what() << "\n";
        return 1;
    }
}
