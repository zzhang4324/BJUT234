// Correctness tests for the recursive PGM-index (PGM-REC).
//
// As with PGM-BIN, every query is checked against std::lower_bound over the
// full array. The tests cover duplicate runs, gaps, absent keys, large 64-bit
// keys and the top of the uint64 universe.

#include "pgm/lower_bound.hpp"
#include "pgm/pgm_rec.hpp"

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

void check_query(std::size_t got, std::size_t want, std::uint64_t query,
                 std::uint32_t eps_leaf, std::uint32_t eps_rec, int line) {
    if (got != want) {
        std::cerr << "FAIL line " << line << ": query=" << query
                  << " eps_leaf=" << eps_leaf << " eps_rec=" << eps_rec
                  << " got=" << got << " want=" << want << '\n';
        ++failures;
    }
}

std::size_t check_index(const std::vector<std::uint64_t>& keys,
                        std::uint32_t eps_leaf,
                        std::uint32_t eps_rec,
                        const std::vector<std::uint64_t>& queries,
                        int line) {
    const pgmrepro::RecursiveIndex index =
        pgmrepro::build_recursive_index(keys, eps_leaf, eps_rec);

    EXPECT_TRUE(!index.levels.empty());
    if (index.levels.empty()) {
        return 0;
    }
    expect_size(index.levels.back().size(), 1, line);

    for (const auto& level : index.levels) {
        EXPECT_TRUE(!level.empty());
        for (std::size_t i = 1; i < level.size(); ++i) {
            expect_true(level[i - 1].key < level[i].key,
                        "segment keys must increase within a level", line);
        }
    }

    std::size_t mismatches = 0;
    for (std::uint64_t query : queries) {
        const std::size_t got = pgmrepro::lower_bound_rec(keys, index, query);
        const std::size_t want = pgmrepro::lower_bound_truth(keys, query);
        if (got != want) {
            if (mismatches < 5) {
                check_query(got, want, query, eps_leaf, eps_rec, line);
            } else {
                ++failures;
            }
            ++mismatches;
        }
    }
    if (mismatches != 0) {
        std::cerr << "FAIL line " << line << ": " << mismatches
                  << " mismatch(es), n=" << keys.size()
                  << " eps_leaf=" << eps_leaf << " eps_rec=" << eps_rec
                  << " height=" << index.height()
                  << " leaf_segments=" << index.leaf_segments() << '\n';
    }
    return mismatches;
}

void empty_and_single() {
    const std::vector<std::uint64_t> empty;
    const pgmrepro::RecursiveIndex empty_index =
        pgmrepro::build_recursive_index(empty, 4, 4);
    EXPECT_TRUE(empty_index.levels.empty());
    EXPECT_SIZE(pgmrepro::lower_bound_rec(empty, empty_index, 123), 0);

    const std::vector<std::uint64_t> single{42};
    for (std::uint32_t eps_leaf : {1u, 4u, 100u}) {
        for (std::uint32_t eps_rec : {1u, 4u}) {
            check_index(single, eps_leaf, eps_rec,
                        {0, 41, 42, 43,
                         std::numeric_limits<std::uint64_t>::max()},
                        __LINE__);
        }
    }
}

void duplicate_heavy_exhaustive() {
    std::mt19937_64 rng(20261203);

    for (int trial = 0; trial < 200; ++trial) {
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

        for (std::uint32_t eps_leaf : {1u, 2u, 4u, 8u}) {
            for (std::uint32_t eps_rec : {2u, 4u}) {
                check_index(keys, eps_leaf, eps_rec, queries, __LINE__);
            }
        }
    }
}

void long_duplicate_runs() {
    std::vector<std::uint64_t> keys;
    for (std::uint64_t run = 0; run < 20; ++run) {
        for (std::uint64_t copy = 0; copy < 37; ++copy) {
            keys.push_back(run * 1000);
        }
    }

    std::vector<std::uint64_t> queries;
    for (std::uint64_t query = 0; query <= 20000; ++query) {
        queries.push_back(query);
    }

    for (std::uint32_t eps_leaf : {1u, 2u, 64u}) {
        for (std::uint32_t eps_rec : {2u, 4u, 8u}) {
            check_index(keys, eps_leaf, eps_rec, queries, __LINE__);
        }
    }
}

void random_64bit_arrays() {
    std::mt19937_64 rng(987654321);

    for (int trial = 0; trial < 80; ++trial) {
        const std::size_t n = 1 + (rng() % 400);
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
        for (int extra = 0; extra < 300; ++extra) {
            queries.push_back(rng());
        }

        for (std::uint32_t eps_leaf : {1u, 4u, 16u, 128u}) {
            for (std::uint32_t eps_rec : {2u, 4u, 8u}) {
                check_index(keys, eps_leaf, eps_rec, queries, __LINE__);
            }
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
        for (std::uint32_t eps_leaf : {1u, 4u, 1000u}) {
            check_index(keys, eps_leaf, 4, queries, __LINE__);
        }
    }
}

void recursion_is_actually_exercised() {
    std::mt19937_64 rng(424242);
    const std::size_t n = 5000;
    std::vector<std::uint64_t> keys(n);
    for (std::uint64_t& key : keys) {
        key = rng();
    }
    std::sort(keys.begin(), keys.end());

    const pgmrepro::RecursiveIndex index =
        pgmrepro::build_recursive_index(keys, 1, 4);
    EXPECT_TRUE(index.height() >= 2);
    EXPECT_SIZE(index.levels.back().size(), 1);
    EXPECT_TRUE(index.leaf_segments() > 1);
    EXPECT_TRUE(index.index_bytes() > 0);
}

void invalid_epsilon() {
    const std::vector<std::uint64_t> keys{1, 2, 3};
    bool threw_leaf = false;
    bool threw_rec = false;
    try {
        (void)pgmrepro::build_recursive_index(keys, 0, 4);
    } catch (const std::invalid_argument&) {
        threw_leaf = true;
    }
    try {
        (void)pgmrepro::build_recursive_index(keys, 4, 0);
    } catch (const std::invalid_argument&) {
        threw_rec = true;
    }
    EXPECT_TRUE(threw_leaf);
    EXPECT_TRUE(threw_rec);
}

}  // namespace

int main() {
    empty_and_single();
    duplicate_heavy_exhaustive();
    long_duplicate_runs();
    random_64bit_arrays();
    extreme_keys();
    recursion_is_actually_exercised();
    invalid_epsilon();

    if (failures != 0) {
        std::cerr << failures << " check(s) failed\n";
        return 1;
    }
    std::cout << "test_pgm_rec: all checks passed\n";
    return 0;
}
