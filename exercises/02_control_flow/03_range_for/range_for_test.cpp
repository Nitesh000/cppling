#include "range_for.hpp"

#include <doctest/doctest.h>

#include <vector>

TEST_CASE("raise_all changes every price in the caller's list") {
    std::vector<int> prices{10, 20, 30};
    raise_all(prices, 5);
    CHECK_MESSAGE(prices[0] == 15, "10 raised by 5 is 15");
    CHECK_MESSAGE(prices[1] == 25, "20 raised by 5 is 25");
    CHECK_MESSAGE(prices[2] == 35, "30 raised by 5 is 35");
}

TEST_CASE("raise_all has nothing to do for an empty list") {
    std::vector<int> prices;
    raise_all(prices, 5);
    CHECK(prices.empty());
}

TEST_CASE("count_vowels looks at the whole text") {
    CHECK_MESSAGE(count_vowels("banana") == 3, "banana has 3 vowels");
    CHECK_MESSAGE(count_vowels("education") == 5, "education has 5 vowels");
    CHECK_MESSAGE(count_vowels("a") == 1, "a is a vowel");
    CHECK_MESSAGE(count_vowels("rhythm") == 0, "rhythm has none");
    CHECK_MESSAGE(count_vowels("") == 0, "an empty text has none");
}

TEST_CASE("total adds up all prices and nothing else") {
    CHECK_MESSAGE(total({10, 20, 30}) == 60, "10 + 20 + 30 is 60");
    CHECK_MESSAGE(total({7}) == 7, "a single price is the total");
}

TEST_CASE("the total of an empty list is 0") { CHECK(total({}) == 0); }
