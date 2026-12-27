#include "erase_remove_hunt.hpp"

#include <doctest/doctest.h>

#include <map>
#include <string>
#include <vector>

namespace {
std::string text(const std::vector<std::string>& v) {
    std::string out;
    for (const auto& s : v) out += "[" + s + "]";
    return out;
}
std::string text(const std::vector<int>& v) {
    std::string out;
    for (int n : v) out += "[" + std::to_string(n) + "]";
    return out;
}
}  // namespace

TEST_CASE("a guest who cancels is gone") {
    std::vector<std::string> guests{"Ada", "Ben", "Cleo", "Ben", "Dora"};
    cancel(guests, "Ben");
    CHECK_MESSAGE(guests.size() == 3, "two of the five guests are called Ben");
    CHECK(text(guests) == "[Ada][Cleo][Dora]");
}

TEST_CASE("cancelling somebody who isn't invited changes nothing") {
    std::vector<std::string> guests{"Ada", "Ben"};
    cancel(guests, "Zoe");
    CHECK(text(guests) == "[Ada][Ben]");
}

TEST_CASE("the last guest can cancel too") {
    std::vector<std::string> guests{"Ben", "Ben"};
    cancel(guests, "Ben");
    CHECK(text(guests) == "");
}

TEST_CASE("children are removed, even when two stand next to each other") {
    std::vector<int> ages{30, 5, 7, 18, 17, 60, 3, 2, 1};
    adults_only(ages);
    CHECK(text(ages) == "[30][18][60]");
}

TEST_CASE("every name gets one tag, wherever it stands on the list") {
    CHECK(text(name_tags({"Cleo", "Ada", "Cleo", "Ben", "Ada", "Ada"})) == "[Ada][Ben][Cleo]");
    CHECK(text(name_tags({})) == "");
}

TEST_CASE("guests without a dish leave the buffet plan") {
    std::map<std::string, int> dishes{{"Ada", 2}, {"Ben", 0}, {"Cleo", 0}, {"Dora", 1}, {"Emil", 0}};
    remove_empty_handed(dishes);
    CHECK(dishes == std::map<std::string, int>{{"Ada", 2}, {"Dora", 1}});
}
