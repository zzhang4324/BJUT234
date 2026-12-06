// PGM-REC timing harness.
//
// Usage:
//   bench_pgm_rec <keys.bin> <epsilon_leaf> <epsilon_rec> <query_count> <seed>

#include "pgm/keys_io.hpp"
#include "pgm/lower_bound.hpp"
#include "pgm/pgm_rec.hpp"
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
                          const pgmrepro::RecursiveIndex& index,
                          const std::vector<std::uint64_t>& queries) {
    std::uint64_t checksum = 0;
    for (std::uint64_t query : queries) {
        checksum += static_cast<std::uint64_t>(
            pgmrepro::lower_bound_rec(keys, index, query));
    }
    return checksum;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 6 && argc != 7) {
        std::cerr << "usage: " << argv[0]
                  << " <keys.bin> <epsilon_leaf> <epsilon_rec> <query_count>"
                     " <seed> [existing|mixed]\n";
        return 2;
    }

    try {
        const std::string path = argv[1];
        const std::uint32_t epsilon_leaf =
            static_cast<std::uint32_t>(std::stoul(argv[2]));
        const std::uint32_t epsilon_rec =
            static_cast<std::uint32_t>(std::stoul(argv[3]));
        const std::size_t query_count =
            static_cast<std::size_t>(std::stoull(argv[4]));
        const std::uint64_t seed = std::stoull(argv[5]);
        const std::string workload = argc == 7 ? argv[6] : "existing";

        if (epsilon_leaf == 0 || epsilon_rec == 0) {
            std::cerr << "error: epsilons must be at least 1\n";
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
        const pgmrepro::RecursiveIndex index = pgmrepro::build_recursive_index(
            dataset.keys, epsilon_leaf, epsilon_rec);
        const auto build_stop = std::chrono::steady_clock::now();
        const double build_ms =
            std::chrono::duration<double, std::milli>(build_stop - build_start)
                .count();

        std::size_t mismatches = 0;
        for (std::uint64_t query : queries) {
            if (pgmrepro::lower_bound_rec(dataset.keys, index, query) !=
                pgmrepro::lower_bound_truth(dataset.keys, query)) {
                ++mismatches;
            }
        }
        if (mismatches != 0) {
            std::cerr << "error: " << mismatches << " mismatch(es)\n";
            return 1;
        }

        const std::uint64_t warm_checksum =
            run_queries(dataset.keys, index, queries);

        const auto query_start = std::chrono::steady_clock::now();
        const std::uint64_t checksum =
            run_queries(dataset.keys, index, queries);
        const auto query_stop = std::chrono::steady_clock::now();

        const double elapsed_ns =
            std::chrono::duration<double, std::nano>(query_stop - query_start)
                .count();
        const double mean_ns = elapsed_ns / static_cast<double>(queries.size());

        std::cout << "dataset=" << path
                  << ",n=" << dataset.keys.size()
                  << ",method=pgm_rec"
                  << ",epsilon_leaf=" << epsilon_leaf
                  << ",epsilon_inner=" << epsilon_rec
                  << ",workload=" << workload_label
                  << ",seed=" << seed
                  << ",queries=" << queries.size()
                  << ",build_ms=" << build_ms
                  << ",index_bytes=" << index.index_bytes()
                  << ",leaf_segments=" << index.leaf_segments()
                  << ",height=" << index.height()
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
