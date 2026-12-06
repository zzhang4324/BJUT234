#include "pgm/pla.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

namespace pgmrepro {
namespace {

// Exact signed arithmetic for slope and cross-product comparisons. 64-bit key
// differences multiplied by rank differences need more than 64 bits.
__extension__ typedef __int128 Wide;

struct Point {
    std::uint64_t x;
    // Signed because the lower constraint y - epsilon is negative near rank 0.
    std::int64_t y;
};

// True iff slope(a -> b) < slope(c -> d). Denominator signs are normalised by
// construction (x strictly increases within a segment), except for degenerate
// same-x points, which compare as infinite slopes.
bool slope_less(const Point& a, const Point& b, const Point& c,
                const Point& d) {
    const Wide dy1 = static_cast<Wide>(b.y) - static_cast<Wide>(a.y);
    const Wide dx1 = static_cast<Wide>(b.x) - static_cast<Wide>(a.x);
    const Wide dy2 = static_cast<Wide>(d.y) - static_cast<Wide>(c.y);
    const Wide dx2 = static_cast<Wide>(d.x) - static_cast<Wide>(c.x);
    return dy1 * dx2 < dy2 * dx1;
}

bool slope_greater(const Point& a, const Point& b, const Point& c,
                   const Point& d) {
    return slope_less(c, d, a, b);
}

Wide cross(const Point& o, const Point& a, const Point& b) {
    const Wide oax = static_cast<Wide>(a.x) - static_cast<Wide>(o.x);
    const Wide oay = static_cast<Wide>(a.y) - static_cast<Wide>(o.y);
    const Wide obx = static_cast<Wide>(b.x) - static_cast<Wide>(o.x);
    const Wide oby = static_cast<Wide>(b.y) - static_cast<Wide>(o.y);
    return oax * oby - oay * obx;
}

// Streaming construction of one optimal epsilon-approximate PLA segment.
//
// The feasible lines for the points seen so far form a convex region. It is
// represented by two extreme lines: the minimum-slope line (upper-left to
// lower-right of rect_) and the maximum-slope line (lower-left to upper-right).
// Adding a point outside either extreme makes the segment infeasible; the
// caller then emits the segment and restarts with that point.
class StreamingPLA {
public:
    explicit StreamingPLA(std::uint32_t epsilon) : epsilon_(epsilon) {}

    bool has_segment() const { return has_segment_; }

    bool add(const Point& point) {
        if (!has_segment_) {
            start(point);
            return true;
        }

        const Point upper{point.x, point.y + epsilon_};
        const Point lower{point.x, point.y - epsilon_};

        if (count_ == 0) {
            start(point);
            return true;
        }

        if (count_ == 1) {
            rect_[2] = lower;
            rect_[3] = upper;
            upper_hull_.push_back(upper);
            lower_hull_.push_back(lower);
            count_ = 2;
            return true;
        }

        const bool outside_upper =
            slope_less(rect_[2], upper, rect_[0], rect_[2]);
        const bool outside_lower =
            slope_greater(rect_[3], lower, rect_[1], rect_[3]);

        if (outside_upper || outside_lower) {
            finished_count_ = count_;
            count_ = 0;
            return false;
        }

        // New upper point may tighten the maximum-slope line.
        if (slope_less(rect_[1], upper, rect_[1], rect_[3])) {
            std::size_t best = lower_start_;
            for (std::size_t i = lower_start_ + 1; i < lower_hull_.size();
                 ++i) {
                if (slope_greater(lower_hull_[i], upper, lower_hull_[best],
                                  upper)) {
                    break;
                }
                best = i;
            }
            rect_[1] = lower_hull_[best];
            rect_[3] = upper;
            lower_start_ = best;

            std::size_t end = upper_hull_.size();
            while (end >= upper_start_ + 2 &&
                   cross(upper_hull_[end - 2], upper_hull_[end - 1], upper) <=
                       0) {
                --end;
            }
            upper_hull_.resize(end);
            upper_hull_.push_back(upper);
        }

        // New lower point may tighten the minimum-slope line.
        if (slope_greater(rect_[0], lower, rect_[0], rect_[2])) {
            std::size_t best = upper_start_;
            for (std::size_t i = upper_start_ + 1; i < upper_hull_.size();
                 ++i) {
                if (slope_less(upper_hull_[i], lower, upper_hull_[best],
                               lower)) {
                    break;
                }
                best = i;
            }
            rect_[0] = upper_hull_[best];
            rect_[2] = lower;
            upper_start_ = best;

            std::size_t end = lower_hull_.size();
            while (end >= lower_start_ + 2 &&
                   cross(lower_hull_[end - 2], lower_hull_[end - 1], lower) >=
                       0) {
                --end;
            }
            lower_hull_.resize(end);
            lower_hull_.push_back(lower);
        }

        ++count_;
        return true;
    }

    Segment finish() const {
        const std::size_t points = count_ > 0 ? count_ : finished_count_;
        if (!has_segment_ || points == 0) {
            throw std::logic_error("finish() called without a segment");
        }

        Segment segment;
        segment.key = first_x_;

        if (points == 1 || rect_[3].x <= rect_[1].x) {
            segment.slope = 0.0;
            segment.intercept = rank_to_intercept(first_y_);
            return segment;
        }

        const long double slope =
            (static_cast<long double>(rect_[3].y) -
             static_cast<long double>(rect_[1].y)) /
            (static_cast<long double>(rect_[3].x) -
             static_cast<long double>(rect_[1].x));
        const long double intercept =
            static_cast<long double>(rect_[1].y) +
            slope * (static_cast<long double>(first_x_) -
                     static_cast<long double>(rect_[1].x));

        const long long rounded = std::llround(intercept);
        if (rounded < static_cast<long long>(
                          std::numeric_limits<std::int32_t>::min()) ||
            rounded > static_cast<long long>(
                          std::numeric_limits<std::int32_t>::max())) {
            throw std::overflow_error(
                "segment intercept does not fit in int32_t");
        }

        segment.slope = static_cast<double>(slope);
        segment.intercept = static_cast<std::int32_t>(rounded);
        return segment;
    }

    void reset() {
        has_segment_ = false;
        count_ = 0;
        finished_count_ = 0;
        upper_hull_.clear();
        lower_hull_.clear();
        upper_start_ = 0;
        lower_start_ = 0;
    }

private:
    static std::int32_t rank_to_intercept(std::int64_t rank) {
        if (rank < std::numeric_limits<std::int32_t>::min() ||
            rank > std::numeric_limits<std::int32_t>::max()) {
            throw std::overflow_error(
                "segment intercept does not fit in int32_t");
        }
        return static_cast<std::int32_t>(rank);
    }

    void start(const Point& point) {
        const Point upper{point.x, point.y + epsilon_};
        const Point lower{point.x, point.y - epsilon_};

        first_x_ = point.x;
        first_y_ = point.y;
        rect_[0] = upper;
        rect_[1] = lower;
        upper_hull_.clear();
        lower_hull_.clear();
        upper_hull_.push_back(upper);
        lower_hull_.push_back(lower);
        upper_start_ = 0;
        lower_start_ = 0;
        count_ = 1;
        finished_count_ = 0;
        has_segment_ = true;
    }

    std::uint32_t epsilon_;
    bool has_segment_ = false;
    std::size_t count_ = 0;
    std::size_t finished_count_ = 0;
    std::uint64_t first_x_ = 0;
    std::int64_t first_y_ = 0;

    // [0] upper at first x, [1] lower at first x,
    // [2] lower at current x, [3] upper at current x.
    Point rect_[4]{};

    std::vector<Point> upper_hull_;
    std::vector<Point> lower_hull_;
    std::size_t upper_start_ = 0;
    std::size_t lower_start_ = 0;
};

}  // namespace

std::vector<Segment> build_leaf_segments(
    const std::vector<std::uint64_t>& sorted_keys,
    std::uint32_t epsilon) {
    if (epsilon == 0) {
        throw std::invalid_argument("epsilon must be at least 1");
    }

    std::vector<Segment> segments;
    if (sorted_keys.empty()) {
        return segments;
    }

    StreamingPLA builder(epsilon);

    const auto feed = [&](std::uint64_t x, std::int64_t y) {
        const Point point{x, y};
        if (builder.add(point)) {
            return;
        }
        segments.push_back(builder.finish());
        builder.reset();
        if (!builder.add(point)) {
            throw std::logic_error("a single point must be feasible");
        }
    };

    const std::uint64_t key_max = std::numeric_limits<std::uint64_t>::max();
    const std::size_t n = sorted_keys.size();

    std::size_t i = 0;
    while (i < n) {
        std::size_t j = i;
        while (j + 1 < n && sorted_keys[j + 1] == sorted_keys[i]) {
            ++j;
        }

        // A duplicate run is represented by its first rank (lower_bound rank).
        feed(sorted_keys[i], static_cast<std::int64_t>(i));

        // Virtual point at the end of a gap: keeps predictions for absent
        // integer keys inside the search window. The last rank, not the
        // insertion rank, is used deliberately, matching the reference
        // semantics for duplicate runs.
        if (j + 1 < n && sorted_keys[i] != key_max &&
            sorted_keys[i] + 1 < sorted_keys[j + 1]) {
            feed(sorted_keys[i] + 1, static_cast<std::int64_t>(j));
        }

        i = j + 1;
    }

    // Values greater than the largest key have lower_bound rank n.
    if (sorted_keys.back() != key_max) {
        feed(sorted_keys.back() + 1, static_cast<std::int64_t>(n));
    }

    segments.push_back(builder.finish());
    return segments;
}

}  // namespace pgmrepro
