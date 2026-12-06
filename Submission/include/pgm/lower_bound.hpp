#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace pgmrepro {

// Ground truth for every index under test.
//
// Contract: return the first position i in [0, n] such that
// keys[i] >= key, or keys.size() when no such position exists.
// This is exactly std::lower_bound on the full sorted array.
inline std::size_t lower_bound_truth(const std::vector<std::uint64_t>& keys,
                                     std::uint64_t key) {
    return static_cast<std::size_t>(
        std::lower_bound(keys.begin(), keys.end(), key) - keys.begin());
}

}  // namespace pgmrepro
