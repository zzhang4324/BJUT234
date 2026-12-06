#pragma once

#include "pgm/segment.hpp"

#include <cstdint>
#include <vector>

namespace pgmrepro {

// Builds the optimal bounded piecewise-linear approximation of the points
// (key_i, first_rank_i), using a streaming convex-hull algorithm in the style
// of the PGM-index paper (Section 2.1, Lemma 1).
//
// The returned segments are ordered by key and their first key equals the
// smallest input key. Duplicate runs are represented by their first rank, and
// virtual points are inserted at the end of gaps so that lower_bound queries
// for absent keys are covered.
//
// epsilon must be at least 1. Throws std::invalid_argument otherwise.
std::vector<Segment> build_leaf_segments(
    const std::vector<std::uint64_t>& sorted_keys,
    std::uint32_t epsilon);

}  // namespace pgmrepro
