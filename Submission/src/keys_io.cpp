#include "pgm/keys_io.hpp"

#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace pgmrepro {
namespace {

std::uint64_t read_le_u64(const unsigned char* p) {
    return static_cast<std::uint64_t>(p[0]) |
           (static_cast<std::uint64_t>(p[1]) << 8) |
           (static_cast<std::uint64_t>(p[2]) << 16) |
           (static_cast<std::uint64_t>(p[3]) << 24) |
           (static_cast<std::uint64_t>(p[4]) << 32) |
           (static_cast<std::uint64_t>(p[5]) << 40) |
           (static_cast<std::uint64_t>(p[6]) << 48) |
           (static_cast<std::uint64_t>(p[7]) << 56);
}

}  // namespace

KeyDataset load_u64_key_file(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw std::runtime_error("cannot open key file: " + path);
    }

    unsigned char header[8];
    in.read(reinterpret_cast<char*>(header), 8);
    if (in.gcount() != 8) {
        throw std::runtime_error("file is shorter than the 8-byte header: " + path);
    }

    const std::uint64_t n = read_le_u64(header);

    if (n > (std::numeric_limits<std::uint64_t>::max() - 8) / 8) {
        throw std::runtime_error("record count overflows the file format: " + path);
    }
    if (n > static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max())) {
        throw std::runtime_error("record count does not fit in size_t: " + path);
    }

    const std::uint64_t expected_size = 8 + n * 8;

    in.seekg(0, std::ios::end);
    if (!in) {
        throw std::runtime_error("cannot seek in key file: " + path);
    }
    const std::streamoff end_pos = in.tellg();
    if (end_pos < 0) {
        throw std::runtime_error("cannot determine key file size: " + path);
    }
    if (static_cast<std::uint64_t>(end_pos) != expected_size) {
        throw std::runtime_error(
            "file size " + std::to_string(static_cast<std::uint64_t>(end_pos)) +
            " does not match header (expected " + std::to_string(expected_size) +
            " bytes for " + std::to_string(n) + " keys): " + path);
    }

    if (n > static_cast<std::uint64_t>(
                std::numeric_limits<std::streamsize>::max() / 8)) {
        throw std::runtime_error("dataset is too large for a single read: " + path);
    }

    std::vector<std::uint64_t> keys(static_cast<std::size_t>(n));
    in.seekg(8, std::ios::beg);
    if (!in) {
        throw std::runtime_error("cannot seek to the first key: " + path);
    }

    if (n != 0) {
        const std::streamsize bytes = static_cast<std::streamsize>(n * 8);
        in.read(reinterpret_cast<char*>(keys.data()), bytes);
        if (in.gcount() != bytes) {
            throw std::runtime_error("truncated key payload: " + path);
        }
    }

    for (std::size_t i = 1; i < keys.size(); ++i) {
        if (keys[i - 1] > keys[i]) {
            throw std::runtime_error(
                "keys are not sorted at index " + std::to_string(i) + ": " + path);
        }
    }

    return KeyDataset{std::move(keys), path};
}

}  // namespace pgmrepro
