#include "pgm/pgm_bin.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace pgmrepro {

std::size_t lower_bound_bin(const std::vector<std::uint64_t>& keys,
                            const std::vector<Segment>& segments,
                            std::uint64_t key,
                            std::uint32_t epsilon) {
    if (keys.empty() || segments.empty()) {
        return 0;
    }

    const std::uint64_t query = std::max(key, keys.front());

    const auto it = std::upper_bound(
        segments.begin(), segments.end(), query,
        [](std::uint64_t value, const Segment& segment) {
            return value < segment.key;
        });

    const std::size_t index =
        (it == segments.begin())
            ? 0
            : static_cast<std::size_t>(it - segments.begin() - 1);

    const std::size_t n = keys.size();
    std::size_t prediction = segments[index].prediction(query);

    // Across a gap between two segments, the current segment's line may be
    // extrapolated far beyond its last fitted point. Cap the prediction at the
    // next segment's first-rank estimate (n for the last segment). This is the
    // same guard used by the reference implementation's sentinel segment.
    std::size_t upper_cap = n;
    if (index + 1 < segments.size()) {
        const std::int32_t next_intercept = segments[index + 1].intercept;
        upper_cap = next_intercept > 0
                        ? static_cast<std::size_t>(next_intercept)
                        : 0;
    }
    if (prediction > upper_cap) {
        prediction = upper_cap;
    }

    const std::size_t eps = epsilon;
    const std::size_t lo = prediction > eps ? prediction - eps : 0;
    std::size_t hi = prediction + eps + 2;
    if (hi > n) {
        hi = n;
    }

    const auto result = std::lower_bound(keys.begin() + lo, keys.begin() + hi,
                                         key);
    return static_cast<std::size_t>(result - keys.begin());
}

}  // namespace pgmrepro
