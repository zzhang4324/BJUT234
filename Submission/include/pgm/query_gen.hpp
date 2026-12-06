#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace pgmrepro {

// Draws `count` queries uniformly by rank from an existing sorted key array.
// Queries are materialised here and must be generated before any timed loop.
// Throws std::invalid_argument when sorted_keys is empty.
//
// The same (sorted_keys, count, seed) always yields the same sequence for a
// fixed standard library, so a query trace can be shared by all methods.
std::vector<std::uint64_t> generate_existing_key_queries(
    const std::vector<std::uint64_t>& sorted_keys,
    std::size_t count,
    std::uint64_t seed);

// Builds a mixed workload with a fixed hit ratio (0.5 by default).
// Hits are drawn uniformly by rank from existing keys. Misses prefer a gap
// inside the key range next to a random existing key, and are verified absent
// with std::binary_search; a random 64-bit fallback is used only when the key
// range is densely occupied. This avoids making every miss larger than the
// maximum key, which would give all methods an unrealistically predictable
// search path.
// The hit/miss pattern is shuffled with the same RNG, so the exact number of
// hits is round(count * hit_ratio) and the result is reproducible.
//
// Throws std::invalid_argument for empty keys or a ratio outside [0, 1], and
// std::runtime_error if no verified miss can be found.
std::vector<std::uint64_t> generate_mixed_queries(
    const std::vector<std::uint64_t>& sorted_keys,
    std::size_t count,
    std::uint64_t seed,
    double hit_ratio = 0.5);

}  // namespace pgmrepro
