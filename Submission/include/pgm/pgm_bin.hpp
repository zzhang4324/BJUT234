#pragma once

#include "pgm/segment.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace pgmrepro {

// PGM-BIN: binary search the leaf segment starts, predict a position, then run
// an exact lower_bound inside the predicted window.
//
// Returns the first index i in [0, n] with keys[i] >= key, or n if absent.
// No fallback to a full-array search is performed.
std::size_t lower_bound_bin(
    const std::vector<std::uint64_t>& keys,
    const std::vector<Segment>& segments,
    std::uint64_t key,
    std::uint32_t epsilon);

}  // namespace pgmrepro
