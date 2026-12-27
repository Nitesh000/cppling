#include "hash_lookup.hpp"

#include <doctest/doctest.h>

#include <string>
#include <vector>

namespace {

std::string show(const std::vector<Isbn>& books) {
    std::string text;
    for (const Isbn& book : books) text += std::to_string(book.value) + " ";
    return text;
}

std::string show(const std::vector<int>& numbers) {
    std::string text;
    for (int n : numbers) text += std::to_string(n) + " ";
    return text;
}

}  // namespace

TEST_CASE("without_duplicates keeps the first of equal books, in order") {
    CHECK(show(without_duplicates({{30}, {10}, {30}, {20}, {10}})) == "30 10 20 ");
    CHECK(show(without_duplicates({{5}, {5}, {5}})) == "5 ");
    CHECK(show(without_duplicates({})) == "");
}

TEST_CASE("positions finds every wanted book, or -1") {
    CHECK(show(positions({{7}, {8}, {9}}, {{9}, {1}, {7}})) == "2 -1 0 ");
    CHECK(show(positions({}, {{1}})) == "-1 ");
    CHECK(show(positions({{1}}, {})) == "");
}

TEST_CASE("the first position counts when a book is there twice") {
    CHECK(show(positions({{4}, {6}, {6}, {4}}, {{6}, {4}})) == "1 0 ");
}

TEST_CASE("without_duplicates needs only a few comparisons per book") {
    std::vector<Isbn> books;
    for (int i = 0; i < 2000; ++i) books.push_back({i * 7919 % 1500});
    Isbn::comparisons = 0;
    const auto result = without_duplicates(books);
    const long used = Isbn::comparisons;
    CHECK(result.size() == 1500);
    CHECK_MESSAGE(used <= 20'000, "2000 books took ", used, " comparisons, at most 20000 are allowed. Is there still a loop inside the loop?");
}

TEST_CASE("positions needs only a few comparisons per book") {
    std::vector<Isbn> shelf;
    std::vector<Isbn> wanted;
    for (int i = 0; i < 2000; ++i) {
        shelf.push_back({i * 3});
        wanted.push_back({i * 2});
    }
    Isbn::comparisons = 0;
    const auto result = positions(shelf, wanted);
    const long used = Isbn::comparisons;
    REQUIRE(result.size() == 2000);
    CHECK(result[3] == 2);
    CHECK_MESSAGE(used <= 40'000, "2000 wanted books took ", used, " comparisons, at most 40000 are allowed. Prepare something once, before the loop.");
}
