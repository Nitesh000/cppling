// legacy_characterization: solution

#include "legacy_fare.hpp"

#include <doctest/doctest.h>

#include <string>
#include <vector>

// A table keeps the noise low: one line for each fact. All values were read from
// the running code, not from a specification.
struct Row {
    std::string what;
    int age, zones, time;
    std::string card;
    int price;
};

static void check(const std::vector<Row>& rows) {
    for (auto& r : rows) {
        CAPTURE(r.what);
        CHECK(fare(r.age, r.zones, r.time, r.card) == r.price);
    }
}

constexpr int noon = 720, rush = 480;

TEST_CASE("zones") {
    check({
        {"one zone", 30, 1, noon, "", 200},
        {"two zones", 30, 2, noon, "", 290},
        {"four zones", 30, 4, noon, "", 470},
        {"five zones cost a flat price", 30, 5, noon, "", 500},
        {"nine zones cost the same", 30, 9, noon, "", 500},
    });
}

TEST_CASE("ages, on both sides of every border") {
    check({
        {"5 is free", 5, 3, noon, "", 0},
        {"5 is free at rush hour too", 5, 3, rush, "", 0},
        {"6 pays half", 6, 1, noon, "", 100},
        {"14 pays half", 14, 3, noon, "", 190},
        {"15 pays all", 15, 3, noon, "", 380},
        {"64 pays all", 64, 3, noon, "", 380},
        {"65 pays half", 65, 3, noon, "", 190},
    });
}

TEST_CASE("rush hour is from 7:00 to 8:59") {
    check({
        {"6:59", 30, 1, 419, "", 200},
        {"7:00", 30, 1, 420, "", 250},
        {"8:59", 30, 1, 539, "", 250},
        {"9:00", 30, 1, 540, "", 200},
        {"children don't pay more", 14, 1, rush, "", 100},
        {"pensioners do, and the 50 aren't halved", 65, 1, rush, "", 150},
    });
}

TEST_CASE("cards") {
    check({
        {"gold is a quarter off, after the extra for the rush hour", 30, 2, rush, "GOLD", 255},
        {"gold rounds down to 5 cents", 30, 2, noon, "GOLD", 215},
        {"gold never goes below 1.00", 10, 1, noon, "GOLD", 100},
        {"city makes one zone free", 30, 1, noon, "CITY", 0},
        // Probably a bug: the extra for the rush hour disappears too. But the
        // machines have worked like this since 2009. Ask before you "repair" it.
        {"city makes one zone free at rush hour too", 30, 1, rush, "CITY", 0},
        {"city takes 2.00 off", 30, 4, noon, "CITY", 270},
        {"city has the minimum as well", 30, 2, noon, "CITY", 100},
        // The strangest one: 145 - 200 is negative, so the machine PAYS you.
        {"a child with a city card gets money", 10, 2, noon, "CITY", -55},
        {"unknown cards do nothing", 30, 1, noon, "gold", 200},
    });
}

// The next steps in a real project: refactor in tiny steps with this net below
// you, then discuss the strange cases with the business, and only then change
// behaviour, in a commit of its own. For big outputs (reports, HTML) store the
// result in a file and compare it: "golden master" or "approval" tests.
