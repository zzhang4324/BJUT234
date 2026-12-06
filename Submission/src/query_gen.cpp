#include "pgm/query_gen.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <random>
#include <stdexcept>
#include <vector>

namespace pgmrepro {
namespace {

bool is_present(const std::vector<std::uint64_t>& keys, std::uint64_t query) {
    return std::binary_search(keys.begin(), keys.end(), query);
}

std::uint64_t draw_verified_miss(const std::vector<std::uint64_t>& keys,
                                 std::mt19937_64& rng) {
    const std::uint64_t minimum = keys.front();
    const std::uint64_t maximum = keys.back();

    // Prefer a gap inside the key range, next to an existing key. This keeps
    // misses realistic: a draw above the maximum key would follow the same
    // binary-search path every time and distort the mixed workload.
    std::uniform_int_distribution<std::size_t> rank_dist(0, keys.size() - 1);
    for (int base_attempt = 0; base_attempt < 32; ++base_attempt) {
        const std::uint64_t base = keys[rank_dist(rng)];
        for (std::uint64_t delta = 1; delta <= 4096; ++delta) {
            if (delta <= maximum - base) {
                const std::uint64_t above = base + delta;
                if (!is_present(keys, above)) {
                    return above;
                }
            }
            if (delta <= base - minimum) {
                const std::uint64_t below = base - delta;
                if (!is_present(keys, below)) {
                    return below;
                }
            }
        }
    }

    // Fallback for arrays that are dense over their whole range.
    const std::uint64_t universe_max =
        std::numeric_limits<std::uint64_t>::max();
    std::uniform_int_distribution<std::uint64_t> key_dist(0, universe_max);
    for (int attempt = 0; attempt < 256; ++attempt) {
        const std::uint64_t candidate = key_dist(rng);
        if (!is_present(keys, candidate)) {
            return candidate;
        }
    }

    throw std::runtime_error("could not generate a verified miss");
}

}  // namespace

std::vector<std::uint64_t> generate_existing_key_queries(
    const std::vector<std::uint64_t>& sorted_keys,
    std::size_t count,
    std::uint64_t seed) {
    if (sorted_keys.empty()) {
        throw std::invalid_argument(
            "cannot draw existing-key queries from an empty array");
    }

    std::mt19937_64 rng(seed);
    std::uniform_int_distribution<std::size_t> rank_dist(0,
                                                         sorted_keys.size() - 1);

    std::vector<std::uint64_t> queries(count);
    for (std::uint64_t& query : queries) {
        query = sorted_keys[rank_dist(rng)];
    }
    return queries;
}

std::vector<std::uint64_t> generate_mixed_queries(
    const std::vector<std::uint64_t>& sorted_keys,
    std::size_t count,
    std::uint64_t seed,
    double hit_ratio) {
    if (sorted_keys.empty()) {
        throw std::invalid_argument(
            "cannot draw mixed queries from an empty array");
    }
    if (!(hit_ratio >= 0.0 && hit_ratio <= 1.0)) {
        throw std::invalid_argument("hit_ratio must be in [0, 1]");
    }

    std::mt19937_64 rng(seed);

    const std::size_t hit_count = std::min(
        count, static_cast<std::size_t>(
                   std::llround(static_cast<double>(count) * hit_ratio)));

    std::vector<char> is_hit(count, 0);
    std::fill(is_hit.begin(),
              is_hit.begin() + static_cast<std::ptrdiff_t>(hit_count), 1);
    std::shuffle(is_hit.begin(), is_hit.end(), rng);

    std::uniform_int_distribution<std::size_t> rank_dist(0,
                                                         sorted_keys.size() - 1);
    std::vector<std::uint64_t> queries(count);
    for (std::size_t i = 0; i < count; ++i) {
        queries[i] = is_hit[i] ? sorted_keys[rank_dist(rng)]
                               : draw_verified_miss(sorted_keys, rng);
    }
    return queries;
}

}  // namespace pgmrepro
