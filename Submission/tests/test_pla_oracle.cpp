// Optimality check for the leaf PLA.
//
// For small point sets we compute the minimum number of epsilon-approximate
// segments with an independent dynamic program. A segment is feasible iff the
// intersection of its half-planes is non-empty; feasibility is decided by
// enumerating vertices (intersections of pairs of constraint lines) of the
// 2D (slope, intercept) polyhedron. The result is compared with the streaming
// builder's segment count.

#include "pgm/pla.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <random>
#include <vector>

namespace {

int failures = 0;

void expect_true(bool value, const char* what, int line) {
    if (!value) {
        std::cerr << "FAIL line " << line << ": " << what << '\n';
        ++failures;
    }
}

#define EXPECT_TRUE(cond) expect_true((cond), #cond, __LINE__)

struct Point {
    std::uint64_t x;
    std::uint64_t y;
};

// Mirrors build_leaf_segments' point generation.
std::vector<Point> make_points(const std::vector<std::uint64_t>& keys) {
    std::vector<Point> points;
    if (keys.empty()) {
        return points;
    }
    const std::uint64_t maximum = std::numeric_limits<std::uint64_t>::max();
    const std::size_t n = keys.size();

    std::size_t i = 0;
    while (i < n) {
        std::size_t j = i;
        while (j + 1 < n && keys[j + 1] == keys[i]) {
            ++j;
        }
        points.push_back({keys[i], i});
        if (j + 1 < n && keys[i] != maximum &&
            keys[i] + 1 < keys[j + 1]) {
            points.push_back({keys[i] + 1, j});
        }
        i = j + 1;
    }
    if (keys.back() != maximum) {
        points.push_back({keys.back() + 1, n});
    }
    return points;
}

// Exists a line a*x + b with |a*x_i + b - y_i| <= epsilon for all i in [l,r)?
bool feasible(const std::vector<Point>& points, std::size_t l,
              std::size_t r, std::uint32_t epsilon) {
    const std::size_t k = r - l;
    if (k <= 2) {
        return true;
    }

    const long double eps = static_cast<long double>(epsilon);
    const long double tolerance = 1e-9L;

    // Constraint lines in (a, b) space: b = c - x*a.
    struct Line {
        long double x;
        long double c;
    };
    std::vector<Line> lines;
    lines.reserve(2 * k);
    for (std::size_t i = l; i < r; ++i) {
        const long double x = static_cast<long double>(points[i].x);
        const long double y = static_cast<long double>(points[i].y);
        lines.push_back({x, y + eps});  // b <= c - x*a
        lines.push_back({x, y - eps});  // b >= c - x*a
    }

    for (std::size_t i = 0; i < lines.size(); ++i) {
        for (std::size_t j = i + 1; j < lines.size(); ++j) {
            if (lines[i].x == lines[j].x) {
                continue;  // parallel
            }
            const long double a =
                (lines[j].c - lines[i].c) / (lines[j].x - lines[i].x);
            const long double b = lines[i].c - lines[i].x * a;

            bool ok = true;
            for (std::size_t t = l; t < r; ++t) {
                const long double value =
                    a * static_cast<long double>(points[t].x) + b;
                const long double target =
                    static_cast<long double>(points[t].y);
                if (value < target - eps - tolerance ||
                    value > target + eps + tolerance) {
                    ok = false;
                    break;
                }
            }
            if (ok) {
                return true;
            }
        }
    }
    return false;
}

std::size_t optimal_segments(const std::vector<Point>& points,
                             std::uint32_t epsilon) {
    const std::size_t p = points.size();
    if (p == 0) {
        return 0;
    }

    const std::size_t infinity = std::numeric_limits<std::size_t>::max();
    std::vector<std::size_t> dp(p + 1, infinity);
    dp[0] = 0;

    for (std::size_t i = 1; i <= p; ++i) {
        for (std::size_t j = 0; j < i; ++j) {
            if (dp[j] == infinity) {
                continue;
            }
            if (feasible(points, j, i, epsilon) && dp[j] + 1 < dp[i]) {
                dp[i] = dp[j] + 1;
            }
        }
    }
    return dp[p];
}

void compare(const std::vector<std::uint64_t>& keys, std::uint32_t epsilon,
             int line) {
    const std::vector<Point> points = make_points(keys);
    const std::size_t optimal = optimal_segments(points, epsilon);
    const std::size_t produced = pgmrepro::build_leaf_segments(keys, epsilon).size();
    if (optimal != produced) {
        std::cerr << "FAIL line " << line << ": n=" << keys.size()
                  << " points=" << points.size() << " epsilon=" << epsilon
                  << " optimal=" << optimal << " produced=" << produced
                  << " keys=";
        for (std::uint64_t key : keys) {
            std::cerr << key << ",";
        }
        std::cerr << '\n';
        ++failures;
    }
}

void smooth_quadratic_keys() {
    for (std::size_t n = 5; n <= 18; ++n) {
        std::vector<std::uint64_t> keys;
        for (std::uint64_t i = 0; i < n; ++i) {
            keys.push_back(i * i);
        }
        for (std::uint32_t epsilon : {1u, 2u, 3u, 4u, 5u, 8u}) {
            compare(keys, epsilon, __LINE__);
        }
    }
}

void gappy_cubic_keys() {
    for (std::size_t n = 4; n <= 14; ++n) {
        std::vector<std::uint64_t> keys;
        for (std::uint64_t i = 0; i < n; ++i) {
            keys.push_back(i * i * i);
        }
        for (std::uint32_t epsilon : {1u, 2u, 3u, 6u}) {
            compare(keys, epsilon, __LINE__);
        }
    }
}

void random_distinct_keys() {
    std::mt19937_64 rng(13579);
    for (int trial = 0; trial < 40; ++trial) {
        const std::size_t n = 3 + (rng() % 12);
        std::vector<std::uint64_t> keys;
        while (keys.size() < n) {
            keys.push_back(rng() % 400);
        }
        std::sort(keys.begin(), keys.end());
        keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
        if (keys.size() < 2) {
            continue;
        }
        for (std::uint32_t epsilon : {1u, 2u, 3u, 5u}) {
            compare(keys, epsilon, __LINE__);
        }
    }
}

void random_duplicate_keys() {
    std::mt19937_64 rng(24680);
    for (int trial = 0; trial < 50; ++trial) {
        const std::size_t n = 3 + (rng() % 14);
        std::vector<std::uint64_t> keys(n);
        for (std::uint64_t& key : keys) {
            key = rng() % 30;
        }
        std::sort(keys.begin(), keys.end());
        for (std::uint32_t epsilon : {1u, 2u, 3u, 6u}) {
            compare(keys, epsilon, __LINE__);
        }
    }
}

}  // namespace

int main() {
    smooth_quadratic_keys();
    gappy_cubic_keys();
    random_distinct_keys();
    random_duplicate_keys();

    if (failures != 0) {
        std::cerr << failures << " check(s) failed\n";
        return 1;
    }
    std::cout << "test_pla_oracle: all checks passed\n";
    return 0;
}
