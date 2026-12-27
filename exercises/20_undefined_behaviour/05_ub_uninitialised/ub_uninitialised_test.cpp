#include "ub_uninitialised.hpp"

#include <doctest/doctest.h>

#include <cstring>
#include <memory>
#include <new>
#include <utility>
#include <vector>

// Memory that was used before: every byte is rubbish.
template <class T>
struct UsedMemory {
    alignas(T) unsigned char bytes[sizeof(T)];
    UsedMemory() { std::memset(bytes, 0x5A, sizeof bytes); }
};

TEST_CASE("a new player, in memory that was used before") {
    UsedMemory<Player> memory;
    auto* player = ::new (memory.bytes) Player;
    CHECK(player->x == 0);
    CHECK(player->y == 0);
    CHECK(player->lives == 3);
    CHECK_MESSAGE(*reinterpret_cast<unsigned char*>(&player->visible) == 1, "visible is neither true nor false, but rubbish");
}

TEST_CASE("a new timer, in memory that was used before") {
    UsedMemory<Timer> memory;
    auto* timer = ::new (memory.bytes) Timer(3);
    CHECK(timer->left() == 3);
    timer->start();
    timer->tick();
    CHECK(timer->left() == 2);
    timer->reset();
    CHECK(timer->left() == 3);
}

TEST_CASE("a timer that nobody started stands still") {
    UsedMemory<Timer> memory;
    auto* timer = ::new (memory.bytes) Timer(3);
    timer->tick();
    timer->tick();
    CHECK(timer->left() == 3);
    CHECK_FALSE(timer->running());
}

TEST_CASE("dice statistics start with zeros") {
    UsedMemory<DiceStatistics> memory;
    auto* dice = ::new (memory.bytes) DiceStatistics;
    dice->add(6);
    dice->add(6);
    CHECK(dice->counts[0] == 0);
    CHECK(dice->counts[5] == 2);
}

TEST_CASE("counting letters") {
    std::vector<int> counts = count_letters("abba");
    REQUIRE(counts.size() == 26);
    CHECK(counts[0] == 2);
    CHECK(counts[1] == 2);
    CHECK(counts[25] == 0);
}
