#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>

namespace pgmrepro {

// A static leaf segment: a line through the segment's first key.
//
// prediction(k) = intercept + floor(slope * (k - key))
//
// Coordinates are relative to `key`, which keeps the double-precision error
// small even when absolute 64-bit keys differ by large amounts.
struct Segment {
    std::uint64_t key = 0;
    double slope = 0.0;
    // May be negative for a segment that starts at a small rank: a line can
    // legitimately predict position -epsilon at rank 0. Lookups clamp the
    // final prediction to [0, n].
    std::int32_t intercept = 0;

    std::size_t prediction(std::uint64_t query) const {
        if (query < key) {
            return intercept > 0 ? static_cast<std::size_t>(intercept) : 0;
        }
        const long double value =
            static_cast<long double>(intercept) +
            static_cast<long double>(slope) *
                static_cast<long double>(query - key);
        if (value <= 0.0L) {
            return 0;
        }
        // Gaps between segments can make the extrapolated value enormous.
        // Clamp before the integer cast, which is undefined on overflow.
        if (value >= static_cast<long double>(
                         std::numeric_limits<std::size_t>::max())) {
            return std::numeric_limits<std::size_t>::max();
        }
        return static_cast<std::size_t>(value);
    }
};

}  // namespace pgmrepro
