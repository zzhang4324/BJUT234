#pragma once

#include "pgm/segment.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace pgmrepro {

// Multi-level static PGM-index. levels[0] is the leaf PLA over the keys;
// levels[i] is the PLA over the segment keys of levels[i - 1]. The last level
// has exactly one segment (the root).
struct RecursiveIndex {
    std::vector<std::vector<Segment>> levels;
    std::uint32_t epsilon_leaf = 0;
    std::uint32_t epsilon_recursive = 0;

    std::size_t height() const { return levels.size(); }

    std::size_t leaf_segments() const {
        return levels.empty() ? 0 : levels.front().size();
    }

    std::size_t index_bytes() const {
        std::size_t bytes = 0;
        for (const auto& level : levels) {
            bytes += level.size() * sizeof(Segment);
        }
        return bytes;
    }
};

// Builds the leaf level and recursively indexes its segment starts until a
// single root segment remains. Both epsilons must be at least 1.
RecursiveIndex build_recursive_index(
    const std::vector<std::uint64_t>& sorted_keys,
    std::uint32_t epsilon_leaf,
    std::uint32_t epsilon_recursive);

// PGM-REC lookup. Returns the first index i in [0, n] with keys[i] >= query,
// or n if absent. The final search window is exact; no full-array fallback.
std::size_t lower_bound_rec(const std::vector<std::uint64_t>& keys,
                            const RecursiveIndex& index,
                            std::uint64_t query);

}  // namespace pgmrepro
