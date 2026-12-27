#include "noexcept_growth.hpp"

#include <doctest/doctest.h>

#include <string>
#include <type_traits>
#include <utility>
#include <vector>

TEST_CASE("a growing vector of photos copies no pixels") {
    std::vector<Photo> photos;
    Pixels::copies = 0;
    for (int i = 0; i < 100; ++i) photos.emplace_back("photo " + std::to_string(i), 10);
    CHECK_MESSAGE(Pixels::copies == 0, "each time the vector grew, it copied all photos it had. Copies: " << Pixels::copies);
    CHECK(photos[0].title() == "photo 0");
    CHECK(photos[99].size() == 10);
}

TEST_CASE("moving an album copies no pixels") {
    Album a("holidays");
    a.add(Photo("beach", 10));
    a.add(Photo("dinner", 20));
    Pixels::copies = 0;
    Album b = std::move(a);
    CHECK_MESSAGE(Pixels::copies == 0, "std::move(a) ended up in a copy. Copies: " << Pixels::copies);
    CHECK(b.name() == "holidays");
    CHECK(b.photos().size() == 2);
    Album c("other");
    c = std::move(b);
    CHECK(Pixels::copies == 0);
    CHECK(c.photos().size() == 2);
}

TEST_CASE("a growing vector of albums copies no pixels") {
    std::vector<Album> albums;
    Pixels::copies = 0;
    for (int i = 0; i < 20; ++i) {
        Album a("album " + std::to_string(i));
        a.add(Photo("one", 5));
        albums.push_back(std::move(a));
    }
    CHECK_MESSAGE(Pixels::copies == 0, "albums were copied on the way. Copies: " << Pixels::copies);
    CHECK(albums[0].photos().size() == 1);
}

TEST_CASE("the types promise it") {
    CHECK_MESSAGE(std::is_nothrow_move_constructible_v<Photo>, "vector asks exactly this question about Photo");
    CHECK(std::is_nothrow_move_assignable_v<Photo>);
    CHECK_MESSAGE(std::is_nothrow_move_constructible_v<Album>, "vector asks exactly this question about Album");
    CHECK(std::is_nothrow_move_assignable_v<Album>);
}

TEST_CASE("copies still work, and are independent") {
    REQUIRE_MESSAGE(std::is_copy_constructible_v<Album>, "copying albums must still be possible");
    REQUIRE_MESSAGE(std::is_copy_assignable_v<Album>, "assigning albums must still be possible");
    REQUIRE(std::is_copy_constructible_v<Photo>);
    REQUIRE(std::is_copy_assignable_v<Photo>);
    std::vector<Album> one;
    one.emplace_back("a");
    one[0].add(Photo("p", 3));
    if constexpr (std::is_copy_constructible_v<Album> && std::is_copy_constructible_v<Photo>) {
        std::vector<Album> two = one;
        two[0].add(Photo("q", 4));
        CHECK(one[0].photos().size() == 1);
        CHECK(two[0].photos().size() == 2);
    }
}

TEST_CASE("a destroyed album is counted") {
    closed_albums = 0;
    { Album a("short life"); }
    CHECK(closed_albums == 1);
}
