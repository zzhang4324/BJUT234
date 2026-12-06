// Correctness tests for the leaf PLA and PGM-BIN routing.
//
// Every query is compared against std::lower_bound on the full array. Cases
// deliberately include duplicates, long duplicate runs, integer gaps, absent
// keys, large 64-bit keys, and the end of the key universe.

#include "pgm/lower_bound.hpp"
#include "pgm/pgm_bin.hpp"
#include "pgm/pla.hpp"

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

void expect_true(bool value, const char* what, int line) {
    if (!value) {
        std::cerr << "FAIL line " << line << ": " << what << '\n';
        ++failures;
    }
}

void expect_size(std::size_t got, std::size_t want, int line) {
    if (got != want) {
        std::cerr << "FAIL line " << line << ": got " << got << ", want "
                  << want << '\n';
        ++failures;
    }
}

#define EXPECT_TRUE(cond) expect_true((cond), #cond, __LINE__)
#define EXPECT_SIZE(got, want) expect_size((got), (want), __LINE__)

void check_segments_well_formed(const std::vector<std::uint64_t>& keys,
                                const std::vector<pgmrepro::Segment>& segments,
                                int line) {
    EXPECT_TRUE(!segments.empty());
    if (segments.empty()) {
        return;
    }
    expect_size(segments.front().key, keys.front(), line);
    for (std::size_t i = 1; i < segments.size(); ++i) {
        expect_true(segments[i - 1].key < segments[i].key,
                    "segment keys must be strictly increasing", line);
    }
}

std::size_t check_queries(const std::vector<std::uint64_t>& keys,
                          std::uint32_t epsilon,
                          const std::vector<std::uint64_t>& queries,
                          int line) {
    const std::vector<pgmrepro::Segment> segments =
        pgmrepro::build_leaf_segments(keys, epsilon);
    check_segments_well_formed(keys, segments, line);

    std::size_t mismatches = 0;
    for (std::uint64_t query : queries) {
        const std::size_t got =
            pgmrepro::lower_bound_bin(keys, segments, query, epsilon);
        const std::size_t want = pgmrepro::lower_bound_truth(keys, query);
        if (got != want) {
            if (mismatches < 5) {
                std::cerr << "FAIL line " << line << ": n=" << keys.size()
                          << " epsilon=" << epsilon << " query=" << query
                          << " got=" << got << " want=" << want << '\n';
            }
            ++mismatches;
        }
    }
    if (mismatches != 0) {
        std::cerr << "FAIL line " << line << ": " << mismatches
                  << " mismatch(es), epsilon=" << epsilon
                  << ", segments=" << segments.size() << '\n';
        ++failures;
    }
    return mismatches;
}

void empty_and_single() {
    const std::vector<std::uint64_t> empty;
    EXPECT_SIZE(pgmrepro::build_leaf_segments(empty, 1).size(), 0);

    const std::vector<std::uint64_t> single{42};
    for (std::uint32_t epsilon : {1u, 2u, 5u, 100u}) {
        check_queries(single, epsilon, {0, 41, 42, 43,
                                        std::numeric_limits<std::uint64_t>::max()},
                      __LINE__);
    }
}

void duplicate_heavy_exhaustive() {
    std::mt19937_64 rng(20261203);

    for (int trial = 0; trial < 300; ++trial) {
        const std::size_t n = 1 + (rng() % 50);
        std::vector<std::uint64_t> keys(n);
        for (std::uint64_t& key : keys) {
            key = rng() % 12;
        }
        std::sort(keys.begin(), keys.end());

        std::vector<std::uint64_t> queries;
        for (std::uint64_t query = 0; query <= 14; ++query) {
            queries.push_back(query);
        }

        for (std::uint32_t epsilon : {1u, 2u, 3u, 4u, 5u, 8u, 16u}) {
            check_queries(keys, epsilon, queries, __LINE__);
        }
    }
}

void long_duplicate_runs() {
    std::vector<std::uint64_t> keys;
    for (std::uint64_t run = 0; run < 20; ++run) {
        const std::uint64_t value = run * 1000;
        for (std::uint64_t copy = 0; copy < 37; ++copy) {
            keys.push_back(value);
        }
    }

    std::vector<std::uint64_t> queries;
    for (std::uint64_t query = 0; query <= 20000; ++query) {
        queries.push_back(query);
    }
    for (std::uint32_t epsilon : {1u, 2u, 7u, 64u, 1024u}) {
        check_queries(keys, epsilon, queries, __LINE__);
    }
}

void random_64bit_arrays() {
    std::mt19937_64 rng(987654321);

    for (int trial = 0; trial < 120; ++trial) {
        const std::size_t n = 1 + (rng() % 300);
        std::vector<std::uint64_t> keys(n);
        for (std::uint64_t& key : keys) {
            key = rng();
        }
        std::sort(keys.begin(), keys.end());

        std::vector<std::uint64_t> queries;
        for (std::uint64_t key : keys) {
            queries.push_back(key);
            if (key != 0) {
                queries.push_back(key - 1);
            }
            if (key != std::numeric_limits<std::uint64_t>::max()) {
                queries.push_back(key + 1);
            }
        }
        for (int extra = 0; extra < 500; ++extra) {
            queries.push_back(rng());
        }

        for (std::uint32_t epsilon : {1u, 4u, 16u, 128u, 2048u}) {
            check_queries(keys, epsilon, queries, __LINE__);
        }
    }
}

void extreme_keys() {
    const std::uint64_t maximum = std::numeric_limits<std::uint64_t>::max();
    const std::vector<std::vector<std::uint64_t>> cases{
        {maximum},
        {0, maximum},
        {0, 1, maximum - 1},
        {0, 0, 0, maximum, maximum},
        {1, 2, 3, 4, 5, maximum - 5, maximum - 4},
    };
    const std::vector<std::uint64_t> queries{
        0, 1, 2, 3, 4, 5, 6, maximum - 6, maximum - 5, maximum - 4,
        maximum - 1, maximum};

    for (const auto& keys : cases) {
        for (std::uint32_t epsilon : {1u, 2u, 9u, 1000u}) {
            check_queries(keys, epsilon, queries, __LINE__);
        }
    }
}

void segment_count_sanity() {
    std::mt19937_64 rng(555);
    const std::size_t n = 10000;
    std::vector<std::uint64_t> keys(n);
    for (std::uint64_t& key : keys) {
        key = rng();
    }
    std::sort(keys.begin(), keys.end());

    for (std::uint32_t epsilon : {1u, 8u, 64u, 256u, 2048u}) {
        const auto segments = pgmrepro::build_leaf_segments(keys, epsilon);
        const std::size_t bound =
            n / (2 * static_cast<std::size_t>(epsilon)) + 5;
        if (segments.size() > bound) {
            std::cerr << "FAIL: epsilon=" << epsilon << " produced "
                      << segments.size() << " segments, bound=" << bound
                      << '\n';
            ++failures;
        }
    }
}

void invalid_epsilon() {
    const std::vector<std::uint64_t> keys{1, 2, 3};
    bool threw = false;
    try {
        (void)pgmrepro::build_leaf_segments(keys, 0);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    EXPECT_TRUE(threw);
}

}  // namespace

int main() {
    empty_and_single();
    duplicate_heavy_exhaustive();
    long_duplicate_runs();
    random_64bit_arrays();
    extreme_keys();
    segment_count_sanity();
    invalid_epsilon();

    if (failures != 0) {
        std::cerr << failures << " check(s) failed\n";
        return 1;
    }
    std::cout << "test_pla: all checks passed\n";
    return 0;
}
