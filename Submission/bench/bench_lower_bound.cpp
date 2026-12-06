// Baseline timing harness: full-array lower_bound.
//
// Usage:
//   bench_lower_bound <keys.bin> <query_count> <seed>
//
// This is deliberately simple and is meant to be cloned for PGM-BIN/PGM-REC.
// Data loading, query generation and correctness checks happen outside the
// timed loop. The checksum is printed so the compiler cannot elide lookups.

#include "pgm/keys_io.hpp"
#include "pgm/lower_bound.hpp"
#include "pgm/query_gen.hpp"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

std::uint64_t run_queries(const std::vector<std::uint64_t>& keys,
                          const std::vector<std::uint64_t>& queries) {
    std::uint64_t checksum = 0;
    for (std::uint64_t query : queries) {
        checksum += static_cast<std::uint64_t>(
            pgmrepro::lower_bound_truth(keys, query));
    }
    return checksum;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 4 && argc != 5) {
        std::cerr << "usage: " << argv[0]
                  << " <keys.bin> <query_count> <seed> [existing|mixed]\n";
        return 2;
    }

    try {
        const std::string path = argv[1];
        const std::size_t query_count =
            static_cast<std::size_t>(std::stoull(argv[2]));
        const std::uint64_t seed = std::stoull(argv[3]);
        const std::string workload = argc == 5 ? argv[4] : "existing";

        const pgmrepro::KeyDataset dataset = pgmrepro::load_u64_key_file(path);
        if (dataset.keys.empty()) {
            std::cerr << "error: dataset is empty\n";
            return 2;
        }

        std::vector<std::uint64_t> queries;
        std::string workload_label;
        if (workload == "existing") {
            queries = pgmrepro::generate_existing_key_queries(
                dataset.keys, query_count, seed);
            workload_label = "uniform_existing_rank";
        } else if (workload == "mixed") {
            queries = pgmrepro::generate_mixed_queries(
                dataset.keys, query_count, seed, 0.5);
            workload_label = "mixed_hits_and_verified_misses";
        } else {
            std::cerr << "error: workload must be 'existing' or 'mixed'\n";
            return 2;
        }

        // Correctness first: no timed configuration may proceed with a mismatch.
        std::size_t mismatches = 0;
        for (std::uint64_t query : queries) {
            const std::size_t expected =
                static_cast<std::size_t>(std::lower_bound(dataset.keys.begin(),
                                                          dataset.keys.end(),
                                                          query) -
                                         dataset.keys.begin());
            if (pgmrepro::lower_bound_truth(dataset.keys, query) != expected) {
                ++mismatches;
            }
        }
        if (mismatches != 0) {
            std::cerr << "error: " << mismatches << " mismatch(es)\n";
            return 1;
        }

        // Warm-up, then one timed batch.
        const std::uint64_t warm_checksum =
            run_queries(dataset.keys, queries);

        const auto start = std::chrono::steady_clock::now();
        const std::uint64_t checksum = run_queries(dataset.keys, queries);
        const auto stop = std::chrono::steady_clock::now();

        const double elapsed_ns =
            std::chrono::duration<double, std::nano>(stop - start).count();
        const double mean_ns = elapsed_ns / static_cast<double>(queries.size());

        std::cout << "method=array_lower_bound"
                  << ",dataset=" << path
                  << ",n=" << dataset.keys.size()
                  << ",queries=" << queries.size()
                  << ",workload=" << workload_label
                  << ",seed=" << seed
                  << ",mismatches=" << mismatches
                  << ",checksum=" << checksum
                  << ",warm_checksum=" << warm_checksum
                  << ",mean_ns_per_query=" << mean_ns << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
}
