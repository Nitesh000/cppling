#include "move_members.hpp"

#include <doctest/doctest.h>

#include <type_traits>
#include <utility>

TEST_CASE("moving into a new clip hands the samples over") {
    SoundClip a(1000);
    a[7] = 0.5f;
    const float* samples = a.data();
    SoundClip::allocations = 0;
    SoundClip b = std::move(a);
    CHECK_MESSAGE(SoundClip::allocations == 0, "a move should take the existing memory, not request new memory");
    CHECK(b.size() == 1000);
    CHECK_MESSAGE(b.data() == samples, "b should have the very same samples a had");
    CHECK(b[7] == 0.5f);
    CHECK_MESSAGE(a.size() == 0, "the old clip should be empty");
    CHECK_MESSAGE(a.data() == nullptr, "the old clip must let go of the samples, or both will delete them");
}

TEST_CASE("move assignment hands the samples over") {
    SoundClip a(1000);
    a[7] = 0.5f;
    const float* samples = a.data();
    SoundClip b(10);
    SoundClip::allocations = 0;
    b = std::move(a);
    CHECK_MESSAGE(SoundClip::allocations == 0, "a move should take the existing memory, not request new memory");
    CHECK(b.size() == 1000);
    CHECK(b.data() == samples);
    CHECK_MESSAGE(a.data() != samples, "both clips point to the same samples now");
    CHECK_MESSAGE(a.size() == 0, "the task asks for an empty source");
}

TEST_CASE("a moved-from clip can be used again") {
    SoundClip a(5);
    SoundClip b = std::move(a);
    a = SoundClip(3);
    CHECK(a.size() == 3);
    a[2] = 1.0f;
    CHECK(a[2] == 1.0f);
    CHECK(b.size() == 5);
}

TEST_CASE("moving a clip to itself keeps the content") {
    SoundClip a(5);
    a[4] = 0.25f;
    SoundClip& same = a;
    a = std::move(same);
    REQUIRE_MESSAGE(a.size() == 5, "the clip lost its own content");
    CHECK(a[4] == 0.25f);
}

TEST_CASE("std::swap needs no allocation") {
    SoundClip a(1), b(2);
    SoundClip::allocations = 0;
    std::swap(a, b);
    CHECK(a.size() == 2);
    CHECK(b.size() == 1);
    CHECK_MESSAGE(SoundClip::allocations == 0, "std::swap is made of three moves");
}

TEST_CASE("copies are still real copies") {
    SoundClip a(3);
    a[0] = 1.0f;
    SoundClip b = a;
    b[0] = 2.0f;
    CHECK(a[0] == 1.0f);
    a = b;
    CHECK(a[0] == 2.0f);
    CHECK(a.data() != b.data());
}

TEST_CASE("the moves promise not to throw") {
    CHECK(std::is_nothrow_move_constructible_v<SoundClip>);
    CHECK(std::is_nothrow_move_assignable_v<SoundClip>);
}
