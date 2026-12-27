#include "hash_tuning.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cstddef>
#include <set>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "counting_new.hpp"

namespace {
std::vector<Cell> grid(int from, int to) {
    std::vector<Cell> cells;
    for (int x = from; x < to; ++x)
        for (int y = from; y < to; ++y) cells.push_back({x, y});
    return cells;
}

// The longest chain, if a table with 1024 buckets uses the lowest 10 bits of the hash.
int longest_chain(const std::vector<Cell>& cells) {
    std::vector<int> buckets(1024);
    for (const auto& c : cells) ++buckets[CellHash{}(c) % 1024];
    return *std::ranges::max_element(buckets);
}

std::vector<std::string> long_words(int n) {
    std::vector<std::string> words;
    for (int i = 0; i < n; ++i) words.push_back("a-word-that-needs-the-heap-" + std::to_string(i));
    return words;
}
}  // namespace

TEST_CASE("1: equal cells have equal hashes") {
    CHECK(CellHash{}({3, -4}) == CellHash{}({3, -4}));
    std::unordered_map<Cell, int, CellHash> map;
    map[{1, 2}] = 12;
    map[{2, 1}] = 21;
    CHECK(map.at({1, 2}) == 12);
    CHECK(map.at({2, 1}) == 21);
}

TEST_CASE("1: the cells of a grid get different hashes") {
    for (int from : {0, -50, 1000}) {
        CAPTURE(from);
        std::set<std::size_t> hashes;
        for (const auto& c : grid(from, from + 100)) hashes.insert(CellHash{}(c));
        CHECK_MESSAGE(hashes.size() >= 9990, "10000 cells have only " << hashes.size() << " different hashes");
    }
}

TEST_CASE("1: the low bits are spread as well") {
    // 10240 cells or fewer in 1024 buckets: about 10 per bucket would be perfect.
    CHECK_MESSAGE(longest_chain(grid(0, 100)) <= 40, "one bucket got " << longest_chain(grid(0, 100)) << " of 10000 cells");
    std::vector<Cell> steps;
    for (int x = 0; x < 100; ++x)
        for (int y = 0; y < 100; ++y) steps.push_back({x * 1024, y * 1024});
    CHECK_MESSAGE(longest_chain(steps) <= 40, "for cells that are 1024 apart, one bucket got " << longest_chain(steps) << " of 10000 cells");
}

TEST_CASE("2: words are counted") {
    WordCounter w(10);
    for (const char* word : {"to", "be", "or", "not", "to", "be"}) w.add(word);
    CHECK(w.count("to") == 2);
    CHECK(w.count("not") == 1);
    CHECK(w.count("question") == 0);
    CHECK(w.size() == 4);
}

TEST_CASE("2: the counter keeps its own copy of each word") {
    WordCounter w(1);
    std::string word = "a-word-that-needs-the-heap";
    w.add(word);
    word.assign(word.size(), 'x');
    CHECK(w.count("a-word-that-needs-the-heap") == 1);
}

TEST_CASE("2: searching doesn't use the heap") {
    const auto words = long_words(100);
    WordCounter w(100);
    for (const auto& word : words) w.add(word);
    int sum = 0;
    const auto use = heap_use_of([&] {
        for (const auto& word : words) sum += w.count(word);
        sum += w.count("a-long-word-that-is-not-in-the-map-at-all");
    });
    CHECK(sum == 100);
    CHECK_MESSAGE(use.allocations == 0, "101 searches used the heap " << use.allocations << " times");
}

TEST_CASE("2: adding a known word doesn't use the heap") {
    const auto words = long_words(100);
    WordCounter w(100);
    for (const auto& word : words) w.add(word);
    const auto use = heap_use_of([&] {
        for (const auto& word : words) w.add(word);
    });
    CHECK(w.count(words[7]) == 2);
    CHECK_MESSAGE(use.allocations == 0, "100 known words used the heap " << use.allocations << " times");
}

TEST_CASE("2: new words cost two allocations each, and the table never grows") {
    const auto words = long_words(5000);
    WordCounter w(5000);
    const auto use = heap_use_of([&] {
        for (const auto& word : words) w.add(word);
    });
    CHECK(w.size() == 5000);
    CHECK_MESSAGE(use.allocations <= 10000, "5000 new words used the heap " << use.allocations << " times, 10000 are enough");
}
