#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace pgmrepro {

// In-memory representation of a key-only dataset.
//
// File format (little endian), produced by scripts/prepare_data.py:
//   bytes 0..7   : uint64 record count N
//   bytes 8..    : N sorted uint64 keys, no padding
struct KeyDataset {
    std::vector<std::uint64_t> keys;
    std::string source;
};

// Loads and validates a key file. Throws std::runtime_error when the file is
// missing, truncated, has an inconsistent length, or contains unsorted keys.
// An empty dataset (N == 0) is valid: the file is exactly 8 bytes.
KeyDataset load_u64_key_file(const std::string& path);

}  // namespace pgmrepro
