#include "const_methods.hpp"

#include <doctest/doctest.h>

#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace {

template <typename T>
concept can_look = requires(const T& list) {
    list.name();
    list.size();
    list.contains("x");
    list.songs();
};

template <typename T>
concept can_add_to_const = requires(const T& list) { list.add("x"); };

template <typename T>
concept songs_can_be_changed_from_outside = requires(T& list) { list.songs().push_back("x"); };

}  // namespace

TEST_CASE("describe shows the name, the number and the songs") {
    Playlist list{"Morning"};
    CHECK(describe(list) == "Morning (0 songs)");
    list.add("Sunrise");
    list.add("Coffee");
    CHECK(describe(list) == "Morning (2 songs): Sunrise, Coffee");
}

TEST_CASE("a const playlist can be looked at") {
    const bool ok = can_look<Playlist>;
    CHECK_MESSAGE(ok, "name, size, contains and songs must all work on a const Playlist");
}

TEST_CASE("contains finds songs") {
    Playlist list{"Morning"};
    list.add("Sunrise");
    CHECK(list.contains("Sunrise"));
    CHECK_FALSE(list.contains("Sunset"));
}

TEST_CASE("nothing can be added to a const playlist") {
    const bool possible = can_add_to_const<Playlist>;
    CHECK_MESSAGE(!possible, "add changes the playlist, so it can't promise to be const");
}

TEST_CASE("nobody can change the songs through songs()") {
    const bool possible = songs_can_be_changed_from_outside<Playlist>;
    CHECK_MESSAGE(!possible, "list.songs().push_back(...) still compiles, so songs() is an open door");
}

TEST_CASE("songs() doesn't copy") {
    const bool is_reference = std::is_reference_v<decltype(std::declval<const Playlist&>().songs())>;
    CHECK_MESSAGE(is_reference, "songs() returns a copy of the whole list. Return a reference that can only be read.");
}
