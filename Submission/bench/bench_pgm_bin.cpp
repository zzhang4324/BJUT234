// PGM-BIN timing harness.
//
// Usage:
//   bench_pgm_bin <keys.bin> <epsilon_leaf> <query_count> <seed>
//
// Build, query generation, correctness verification and warm-up are kept out
// of the timed loop. Output is a single CSV-style row suitable for results.csv.

#include "pgm/keys_io.hpp"
#include "pgm/lower_bound.hpp"
#include "pgm/pgm_bin.hpp"
#include "pgm/pla.hpp"
#include "pgm/query_gen.hpp"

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
                          const std::vector<pgmrepro::Segment>& segments,
                          const std::vector<std::uint64_t>& queries,
                          std::uint32_t epsilon) {
    std::uint64_t checksum = 0;
    for (std::uint64_t query : queries) {
        checksum += static_cast<std::uint64_t>(
            pgmrepro::lower_bound_bin(keys, segments, query, epsilon));
    }
    return checksum;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 5 && argc != 6) {
        std::cerr << "usage: " << argv[0]
                  << " <keys.bin> <epsilon_leaf> <query_count> <seed>"
                     " [existing|mixed]\n";
        return 2;
    }

    try {
        const std::string path = argv[1];
        const std::uint32_t epsilon =
            static_cast<std::uint32_t>(std::stoul(argv[2]));
        const std::size_t query_count =
            static_cast<std::size_t>(std::stoull(argv[3]));
        const std::uint64_t seed = std::stoull(argv[4]);
        const std::string workload = argc == 6 ? argv[5] : "existing";

        if (epsilon == 0) {
            std::cerr << "error: epsilon must be at least 1\n";
            return 2;
        }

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

        const auto build_start = std::chrono::steady_clock::now();
        const std::vector<pgmrepro::Segment> segments =
            pgmrepro::build_leaf_segments(dataset.keys, epsilon);
        const auto build_stop = std::chrono::steady_clock::now();
        const double build_ms =
            std::chrono::duration<double, std::milli>(build_stop - build_start)
                .count();

        // Correctness first: no timed configuration may proceed with a mismatch.
        std::size_t mismatches = 0;
        for (std::uint64_t query : queries) {
            if (pgmrepro::lower_bound_bin(dataset.keys, segments, query,
                                          epsilon) !=
                pgmrepro::lower_bound_truth(dataset.keys, query)) {
                ++mismatches;
            }
        }
        if (mismatches != 0) {
            std::cerr << "error: " << mismatches << " mismatch(es)\n";
            return 1;
        }

        const std::uint64_t warm_checksum =
            run_queries(dataset.keys, segments, queries, epsilon);

        const auto query_start = std::chrono::steady_clock::now();
        const std::uint64_t checksum =
            run_queries(dataset.keys, segments, queries, epsilon);
        const auto query_stop = std::chrono::steady_clock::now();

        const double elapsed_ns =
            std::chrono::duration<double, std::nano>(query_stop - query_start)
                .count();
        const double mean_ns = elapsed_ns / static_cast<double>(queries.size());
        const std::size_t index_bytes =
            segments.size() * sizeof(pgmrepro::Segment);

        std::cout << "dataset=" << path
                  << ",n=" << dataset.keys.size()
                  << ",method=pgm_bin"
                  << ",epsilon_leaf=" << epsilon
                  << ",epsilon_inner=0"
                  << ",workload=" << workload_label
                  << ",seed=" << seed
                  << ",queries=" << queries.size()
                  << ",build_ms=" << build_ms
                  << ",index_bytes=" << index_bytes
                  << ",leaf_segments=" << segments.size()
                  << ",height=1"
                  << ",mean_ns_per_query=" << mean_ns
                  << ",mismatches=" << mismatches
                  << ",checksum=" << checksum
                  << ",warm_checksum=" << warm_checksum << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
}
