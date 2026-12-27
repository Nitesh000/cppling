#include "projections.hpp"

#include <doctest/doctest.h>

#include <string>
#include <vector>

namespace {
std::vector<Song> library() {
    return {
        {"Rain", "Mira", 200, 5},  {"Sun", "Alto", 180, 9}, {"Fog", "Mira", 200, 50},
        {"Ice", "Alto", 300, 9},   {"Dew", "Mira", 200, 7}, {"Hail", "Zed", 60, 1000},
        {"Breeze", "Alto", 90, 12},
    };
}
std::string order_of(const std::vector<Song>& songs) {
    std::string out;
    for (const auto& s : songs) out += (out.empty() ? "" : " ") + s.title;
    return out;
}
std::string join(const std::vector<std::string>& words) {
    std::string out;
    for (const auto& w : words) out += (out.empty() ? "" : " ") + w;
    return out;
}
}  // namespace

TEST_CASE("the longest song comes first") {
    auto songs = library();
    longest_first(songs);
    REQUIRE(songs.size() == 7);
    CHECK(songs.front().title == "Ice");
    CHECK(songs.back().title == "Hail");
}

TEST_CASE("songs of equal length keep their order") {
    auto songs = library();
    longest_first(songs);
    CHECK_MESSAGE(order_of(songs) == "Ice Rain Fog Dew Sun Breeze Hail", "Rain, Fog and Dew all last 200 seconds");

    std::vector<Song> many;
    for (int i = 0; i < 200; ++i) many.push_back({std::to_string(1000 + i), "Robot", i % 2 ? 100 : 200, 0});
    longest_first(many);
    bool kept = true;
    for (std::size_t i = 1; i < many.size(); ++i)
        if (many[i - 1].seconds == many[i].seconds) kept = kept && many[i - 1].title < many[i].title;
    CHECK_MESSAGE(kept, "with 200 songs, some songs of equal length changed places");
}

TEST_CASE("artists are sorted, and their most played songs come first") {
    auto songs = library();
    by_artist_then_plays(songs);
    CHECK_MESSAGE(order_of(songs) == "Breeze Ice Sun Fog Dew Rain Hail",
                  "Alto: Breeze (12 plays), then Ice and Sun (9 each, so by title). Mira: Fog, Dew, Rain. Then Zed");
}

TEST_CASE("titles come out in the order of the songs") {
    CHECK(join(titles(library())) == "Rain Sun Fog Ice Dew Hail Breeze");
    CHECK(titles({}).empty());
}

TEST_CASE("titles can be looked up in a sorted library") {
    std::vector<Song> sorted{{"Dew", "a", 1, 1}, {"Fog", "b", 1, 1}, {"Ice", "c", 1, 1}};
    CHECK(has_title(sorted, "Dew"));
    CHECK(has_title(sorted, "Fog"));
    CHECK(has_title(sorted, "Ice"));
    CHECK_FALSE(has_title(sorted, "Eel"));
    CHECK_FALSE(has_title(sorted, "Zoo"));
    CHECK_FALSE(has_title({}, "Dew"));
}
