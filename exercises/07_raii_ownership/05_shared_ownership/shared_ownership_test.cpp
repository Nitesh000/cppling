#include "shared_ownership.hpp"

#include <doctest/doctest.h>

TEST_CASE("an unknown title gives an empty pointer") {
    Library lib;
    CHECK(lib.get("4'33\"") == nullptr);
    lib.remove("never added");
}

TEST_CASE("everybody gets the same track") {
    Library lib;
    lib.add("Help!", 138);
    auto a = lib.get("Help!");
    auto b = lib.get("Help!");
    REQUIRE(a != nullptr);
    CHECK(a == b);
    CHECK_MESSAGE(a.use_count() == 3, "the library, a and b own the track together. Owners counted: " << a.use_count());
}

TEST_CASE("the library deletes tracks nobody else wants") {
    REQUIRE(Track::alive == 0);
    {
        Library lib;
        lib.add("One", 100);
        lib.add("Two", 200);
        CHECK(Track::alive == 2);
        lib.remove("One");
        CHECK(Track::alive == 1);
    }
    CHECK_MESSAGE(Track::alive == 0, "tracks are left over after the library has gone");
}

TEST_CASE("a playlist survives changes in the library") {
    Playlist party;
    {
        Library lib;
        lib.add("One", 100);
        lib.add("Two", 200);
        party.tracks = {lib.get("One"), lib.get("Two"), lib.get("One")};
        CHECK(party.seconds() == 400);

        lib.remove("One");
        CHECK(lib.get("One") == nullptr);
        CHECK_MESSAGE(party.seconds() == 400, "the playlist still owns the removed track");

        lib.add("Two", 999);
        CHECK_MESSAGE(party.seconds() == 400, "replacing a track in the library doesn't change the old one");
        CHECK(lib.get("Two")->seconds == 999);
    }
    CHECK_MESSAGE(party.seconds() == 400, "the playlist also outlives the library");
    CHECK(Track::alive == 2);
    party.tracks.clear();
    CHECK(Track::alive == 0);
}

TEST_CASE("a copied library shares its tracks") {
    Library a;
    a.add("One", 100);
    Library b = a;
    a.remove("One");
    REQUIRE(b.get("One") != nullptr);
    CHECK(b.get("One")->seconds == 100);
}
