#include "needless_copies.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace {
void reset() { Photo::copies = Photo::moves = 0; }

std::vector<std::string> names(int n) {
    std::vector<std::string> r;
    for (int i = 0; i < n; ++i) r.push_back("photo" + std::to_string(i));
    return r;
}

std::vector<Photo> album() {
    std::vector<Photo> p;
    p.reserve(4);
    p.emplace_back("tower", 100, 300);
    p.emplace_back("beach", 400, 200);
    p.emplace_back("square", 200, 200);
    p.emplace_back("river", 300, 100);
    return p;
}
}  // namespace

TEST_CASE("load creates each photo once, in its final place") {
    const auto n = names(100);
    reset();
    const auto photos = load(n);
    const int copies = Photo::copies, moves = Photo::moves;
    REQUIRE(photos.size() == 100);
    CHECK(photos[0].name == "photo0");
    CHECK(photos[0].width == 100);
    CHECK(photos[99].name == "photo99");
    CHECK(photos[99].width == 1090);
    CHECK_MESSAGE(copies == 0, "loading 100 photos made " << copies << " copies");
    CHECK_MESSAGE(moves <= 100, "loading 100 photos made " << moves << " moves. Does the vector move house again and again?");
}

TEST_CASE("total_pixels only looks") {
    const auto photos = album();
    reset();
    const long total = total_pixels(photos);
    const int copies = Photo::copies, moves = Photo::moves;
    CHECK(total == 30000 + 80000 + 40000 + 30000);
    CHECK_MESSAGE(copies == 0, "adding up 4 photos made " << copies << " copies");
    CHECK(moves == 0);
}

TEST_CASE("largest finds the photo without copying any") {
    const auto photos = album();
    reset();
    const Photo& big = largest(photos);
    const int copies = Photo::copies, moves = Photo::moves;
    CHECK(big.name == "beach");
    CHECK_MESSAGE(copies == 0, "searching 4 photos made " << copies << " copies");
    CHECK(moves == 0);
}

TEST_CASE("the first of several equally large photos wins") {
    std::vector<Photo> photos;
    photos.reserve(2);
    photos.emplace_back("one", 10, 10);
    photos.emplace_back("two", 10, 10);
    CHECK(largest(photos).name == "one");
}

TEST_CASE("only_wide reuses the photos it was given") {
    auto photos = album();
    reset();
    const auto wide = only_wide(std::move(photos));
    const int copies = Photo::copies;
    REQUIRE(wide.size() == 2);
    CHECK(wide[0].name == "beach");
    CHECK(wide[1].name == "river");
    CHECK_MESSAGE(copies == 0, "filtering 4 photos made " << copies << " copies, although the caller gave them away");
}

TEST_CASE("only_wide leaves the photos of the caller alone, unless they were given away") {
    const auto photos = album();
    CHECK(only_wide(photos).size() == 2);
    CHECK(photos.size() == 4);
    CHECK(photos[1].name == "beach");
}

TEST_CASE("append takes the photos over") {
    auto all = album();
    auto more = album();
    reset();
    append(all, std::move(more));
    const int copies = Photo::copies;
    REQUIRE(all.size() == 8);
    CHECK(all[3].name == "river");
    CHECK(all[4].name == "tower");
    CHECK(all[7].name == "river");
    CHECK_MESSAGE(copies == 0, "appending 4 photos made " << copies << " copies, although the caller gave them away");
}

TEST_CASE("append with photos the caller keeps") {
    auto all = album();
    const auto more = album();
    append(all, more);
    CHECK(all.size() == 8);
    CHECK(more[1].name == "beach");
}
