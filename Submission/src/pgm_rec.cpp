#include "pgm/pgm_rec.hpp"

#include "pgm/pla.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <utility>
#include <vector>

namespace pgmrepro {

RecursiveIndex build_recursive_index(
    const std::vector<std::uint64_t>& sorted_keys,
    std::uint32_t epsilon_leaf,
    std::uint32_t epsilon_recursive) {
    if (epsilon_leaf == 0 || epsilon_recursive == 0) {
        throw std::invalid_argument("epsilons must be at least 1");
    }

    RecursiveIndex index;
    index.epsilon_leaf = epsilon_leaf;
    index.epsilon_recursive = epsilon_recursive;

    if (sorted_keys.empty()) {
        return index;
    }

    index.levels.push_back(build_leaf_segments(sorted_keys, epsilon_leaf));

    std::size_t guard = 0;
    while (index.levels.back().size() > 1) {
        std::vector<std::uint64_t> parent_keys;
        parent_keys.reserve(index.levels.back().size());
        for (const Segment& segment : index.levels.back()) {
            parent_keys.push_back(segment.key);
        }

        index.levels.push_back(
            build_leaf_segments(parent_keys, epsilon_recursive));

        if (++guard > 64) {
            throw std::runtime_error("recursive PLA levels did not converge");
        }
    }

    return index;
}

std::size_t lower_bound_rec(const std::vector<std::uint64_t>& keys,
                            const RecursiveIndex& index,
                            std::uint64_t query) {
    if (keys.empty() || index.levels.empty()) {
        return 0;
    }

    const std::size_t n = keys.size();
    const std::uint64_t q = std::max(query, keys.front());
    const std::size_t eps_rec = index.epsilon_recursive;

    std::size_t level = index.levels.size() - 1;  // root
    std::size_t segment_index = 0;                // root has one segment
    Segment current = index.levels[level].front();

    // Descend from the root to the leaf level.
    while (level > 0) {
        const std::vector<Segment>& current_level = index.levels[level];
        const std::vector<Segment>& child_level = index.levels[level - 1];

        std::size_t prediction = current.prediction(q);

        // Cap at the next segment's first-rank estimate, otherwise at the
        // number of child segments. This is the recursive analogue of the
        // leaf sentinel used by the reference implementation.
        std::size_t cap = child_level.size();
        if (segment_index + 1 < current_level.size()) {
            const std::int32_t next_intercept =
                current_level[segment_index + 1].intercept;
            cap = next_intercept > 0
                      ? static_cast<std::size_t>(next_intercept)
                      : 0;
        }
        if (prediction > cap) {
            prediction = cap;
        }

        const std::size_t lo =
            prediction > eps_rec + 1 ? prediction - (eps_rec + 1) : 0;
        std::size_t hi = prediction + eps_rec + 2;
        if (hi > child_level.size()) {
            hi = child_level.size();
        }

        // Rightmost child segment whose first key is <= q.
        const auto it = std::upper_bound(
            child_level.begin() + static_cast<std::ptrdiff_t>(lo),
            child_level.begin() + static_cast<std::ptrdiff_t>(hi), q,
            [](std::uint64_t value, const Segment& segment) {
                return value < segment.key;
            });
        const std::size_t index_in_child =
            (it == child_level.begin() + static_cast<std::ptrdiff_t>(lo))
                ? lo
                : static_cast<std::size_t>(it - child_level.begin() - 1);

        current = child_level[index_in_child];
        segment_index = index_in_child;
        --level;
    }

    // Leaf-level prediction and exact local search.
    std::size_t prediction = current.prediction(q);
    std::size_t leaf_cap = n;
    if (segment_index + 1 < index.levels.front().size()) {
        const std::int32_t next_intercept =
            index.levels.front()[segment_index + 1].intercept;
        leaf_cap = next_intercept > 0
                       ? static_cast<std::size_t>(next_intercept)
                       : 0;
    }
    if (prediction > leaf_cap) {
        prediction = leaf_cap;
    }
    if (prediction > n) {
        prediction = n;
    }

    const std::size_t eps_leaf = index.epsilon_leaf;
    const std::size_t lo = prediction > eps_leaf ? prediction - eps_leaf : 0;
    std::size_t hi = prediction + eps_leaf + 2;
    if (hi > n) {
        hi = n;
    }

    const auto result =
        std::lower_bound(keys.begin() + static_cast<std::ptrdiff_t>(lo),
                         keys.begin() + static_cast<std::ptrdiff_t>(hi), query);
    return static_cast<std::size_t>(result - keys.begin());
}

}  // namespace pgmrepro
