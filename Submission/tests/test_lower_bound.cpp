// Validates the ground-truth lower_bound contract used by all index tests,
// plus boundary cases and the deterministic query generator.

#include "pgm/lower_bound.hpp"
#include "pgm/query_gen.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
#include <vector>

namespace {

int failures = 0;

void expect_size(std::size_t got, std::size_t want, int line) {
    if (got != want) {
        std::cerr << "FAIL line " << line << ": got " << got << ", want "
                  << want << '\n';
        ++failures;
    }
}

void expect_true(bool value, const char* what, int line) {
    if (!value) {
        std::cerr << "FAIL line " << line << ": " << what << '\n';
        ++failures;
    }
}

#define EXPECT_SIZE(got, want) expect_size((got), (want), __LINE__)
#define EXPECT_TRUE(cond) expect_true((cond), #cond, __LINE__)

void check_against_std(const std::vector<std::uint64_t>& keys,
                       std::uint64_t key) {
    const std::size_t want = static_cast<std::size_t>(
        std::lower_bound(keys.begin(), keys.end(), key) - keys.begin());
    EXPECT_SIZE(pgmrepro::lower_bound_truth(keys, key), want);
}

void boundary_cases() {
    const std::uint64_t umax = std::numeric_limits<std::uint64_t>::max();

    const std::vector<std::uint64_t> empty;
    for (std::uint64_t key : {0ull, 1ull, umax}) {
        EXPECT_SIZE(pgmrepro::lower_bound_truth(empty, key), 0);
    }

    const std::vector<std::uint64_t> single{42};
    EXPECT_SIZE(pgmrepro::lower_bound_truth(single, 0), 0);
    EXPECT_SIZE(pgmrepro::lower_bound_truth(single, 41), 0);
    EXPECT_SIZE(pgmrepro::lower_bound_truth(single, 42), 0);
    EXPECT_SIZE(pgmrepro::lower_bound_truth(single, 43), 1);
    EXPECT_SIZE(pgmrepro::lower_bound_truth(single, umax), 1);

    const std::vector<std::uint64_t> all_same{7, 7, 7, 7};
    EXPECT_SIZE(pgmrepro::lower_bound_truth(all_same, 6), 0);
    EXPECT_SIZE(pgmrepro::lower_bound_truth(all_same, 7), 0);
    EXPECT_SIZE(pgmrepro::lower_bound_truth(all_same, 8), 4);

    const std::vector<std::uint64_t> runs{1, 1, 2, 2, 2, 3, 5, 5};
    for (std::uint64_t key = 0; key <= 6; ++key) {
        check_against_std(runs, key);
    }

    const std::vector<std::uint64_t> gaps{10, 20, 30};
    for (std::uint64_t key : {0ull, 9ull, 10ull, 15ull, 20ull, 25ull, 30ull,
                              31ull, umax}) {
        check_against_std(gaps, key);
    }

    const std::vector<std::uint64_t> extremes{0, 1, umax};
    for (std::uint64_t key : {0ull, 1ull, 2ull, umax - 1, umax}) {
        check_against_std(extremes, key);
    }

    const std::vector<std::uint64_t> only_max{umax};
    EXPECT_SIZE(pgmrepro::lower_bound_truth(only_max, 0), 0);
    EXPECT_SIZE(pgmrepro::lower_bound_truth(only_max, umax - 1), 0);
    EXPECT_SIZE(pgmrepro::lower_bound_truth(only_max, umax), 0);
}

void random_arrays() {
    std::mt19937_64 rng(20261203);
    const std::vector<std::size_t> sizes{1, 2, 3, 17, 1024};

    for (std::size_t n : sizes) {
        for (int trial = 0; trial < 40; ++trial) {
            std::vector<std::uint64_t> keys(n);
            for (std::uint64_t& key : keys) {
                key = rng() % 1000;
            }
            std::sort(keys.begin(), keys.end());

            for (std::uint64_t query = 0; query <= 1000; ++query) {
                check_against_std(keys, query);
            }
            for (int query = 0; query < 200; ++query) {
                check_against_std(keys, rng());
            }
        }
    }
}

void query_generator() {
    const std::vector<std::uint64_t> keys{1, 1, 1, 2, 5, 5, 9, 9, 9, 9};
    const std::vector<std::uint64_t> first =
        pgmrepro::generate_existing_key_queries(keys, 5000, 42);
    const std::vector<std::uint64_t> second =
        pgmrepro::generate_existing_key_queries(keys, 5000, 42);

    EXPECT_SIZE(first.size(), 5000);
    EXPECT_TRUE(first == second);
    for (std::uint64_t query : first) {
        EXPECT_TRUE(std::binary_search(keys.begin(), keys.end(), query));
    }

    EXPECT_SIZE(pgmrepro::generate_existing_key_queries(keys, 0, 7).size(), 0);

    const std::vector<std::uint64_t> empty;
    bool threw = false;
    try {
        (void)pgmrepro::generate_existing_key_queries(empty, 10, 1);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    EXPECT_TRUE(threw);
}

void mixed_query_generator() {
    const std::vector<std::uint64_t> keys{1, 1, 1, 2, 5, 5, 9};

    const std::vector<std::uint64_t> queries =
        pgmrepro::generate_mixed_queries(keys, 10000, 42, 0.5);
    EXPECT_SIZE(queries.size(), 10000);

    std::size_t hits = 0;
    std::size_t misses = 0;
    for (std::uint64_t query : queries) {
        const std::size_t position = pgmrepro::lower_bound_truth(keys, query);
        const bool present =
            position < keys.size() && keys[position] == query;
        if (present) {
            ++hits;
        } else {
            ++misses;
        }
    }
    EXPECT_SIZE(hits, 5000);
    EXPECT_SIZE(misses, 5000);

    const std::vector<std::uint64_t> again =
        pgmrepro::generate_mixed_queries(keys, 10000, 42, 0.5);
    EXPECT_TRUE(queries == again);

    for (std::uint64_t query :
         pgmrepro::generate_mixed_queries(keys, 500, 7, 1.0)) {
        EXPECT_TRUE(std::binary_search(keys.begin(), keys.end(), query));
    }
    for (std::uint64_t query :
         pgmrepro::generate_mixed_queries(keys, 500, 7, 0.0)) {
        EXPECT_TRUE(!std::binary_search(keys.begin(), keys.end(), query));
        // The test array has in-range gaps, so misses should stay inside
        // [keys.front(), keys.back()] rather than landing above the maximum.
        EXPECT_TRUE(query >= keys.front() && query <= keys.back());
    }

    const std::vector<std::uint64_t> empty;
    bool threw_empty = false;
    bool threw_ratio = false;
    try {
        (void)pgmrepro::generate_mixed_queries(empty, 10, 1, 0.5);
    } catch (const std::invalid_argument&) {
        threw_empty = true;
    }
    try {
        (void)pgmrepro::generate_mixed_queries(keys, 10, 1, 1.5);
    } catch (const std::invalid_argument&) {
        threw_ratio = true;
    }
    EXPECT_TRUE(threw_empty);
    EXPECT_TRUE(threw_ratio);
}

}  // namespace

int main() {
    boundary_cases();
    random_arrays();
    query_generator();
    mixed_query_generator();

    if (failures != 0) {
        std::cerr << failures << " check(s) failed\n";
        return 1;
    }
    std::cout << "test_lower_bound: all checks passed\n";
    return 0;
}
