// Round-trip and rejection tests for the little-endian key file loader.

#include "pgm/keys_io.hpp"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

namespace fs = std::filesystem;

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

std::string unique_path(const std::string& tag) {
    const auto stamp =
        std::chrono::steady_clock::now().time_since_epoch().count();
    return (fs::temp_directory_path() /
            ("pgmrepro_" + tag + "_" + std::to_string(stamp) + ".bin"))
        .string();
}

void write_le_u64(std::ofstream& out, std::uint64_t value) {
    for (int i = 0; i < 8; ++i) {
        out.put(static_cast<char>((value >> (8 * i)) & 0xFFu));
    }
}

void write_dataset(const std::string& path,
                   const std::vector<std::uint64_t>& keys) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) {
        throw std::runtime_error("cannot create " + path);
    }
    write_le_u64(out, static_cast<std::uint64_t>(keys.size()));
    for (std::uint64_t key : keys) {
        write_le_u64(out, key);
    }
}

bool load_throws(const std::string& path) {
    try {
        (void)pgmrepro::load_u64_key_file(path);
    } catch (const std::runtime_error&) {
        return true;
    }
    return false;
}

void roundtrip() {
    const std::uint64_t umax = std::numeric_limits<std::uint64_t>::max();
    const std::string path = unique_path("roundtrip");
    const std::vector<std::uint64_t> keys{0, 1, 1, 5, 42, umax};

    write_dataset(path, keys);
    const pgmrepro::KeyDataset dataset = pgmrepro::load_u64_key_file(path);

    EXPECT_SIZE(dataset.keys.size(), keys.size());
    EXPECT_TRUE(dataset.keys == keys);
    EXPECT_TRUE(dataset.source == path);
    fs::remove(path);
}

void empty_dataset() {
    const std::string path = unique_path("empty");
    write_dataset(path, {});

    const pgmrepro::KeyDataset dataset = pgmrepro::load_u64_key_file(path);
    EXPECT_SIZE(dataset.keys.size(), 0);
    fs::remove(path);
}

void rejects_malformed_files() {
    const std::string truncated_header = unique_path("truncated_header");
    {
        std::ofstream out(truncated_header, std::ios::binary | std::ios::trunc);
        out.put('a');
        out.put('b');
    }
    EXPECT_TRUE(load_throws(truncated_header));
    fs::remove(truncated_header);

    const std::string wrong_size = unique_path("wrong_size");
    {
        std::ofstream out(wrong_size, std::ios::binary | std::ios::trunc);
        write_le_u64(out, 2);  // claims two records
        write_le_u64(out, 10); // but only one is present
    }
    EXPECT_TRUE(load_throws(wrong_size));
    fs::remove(wrong_size);

    const std::string unsorted = unique_path("unsorted");
    write_dataset(unsorted, {3, 2, 1});
    EXPECT_TRUE(load_throws(unsorted));
    fs::remove(unsorted);

    EXPECT_TRUE(load_throws(unique_path("does_not_exist")));
}

}  // namespace

int main() {
    roundtrip();
    empty_dataset();
    rejects_malformed_files();

    if (failures != 0) {
        std::cerr << failures << " check(s) failed\n";
        return 1;
    }
    std::cout << "test_keys_io: all checks passed\n";
    return 0;
}
