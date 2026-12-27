#include "polymorphism_checkpoint.hpp"

#include <doctest/doctest.h>

#include <memory>
#include <string>
#include <utility>
#include <variant>

TEST_CASE("part 1: a lamp reacts to motion in its room at night") {
    Lamp lamp("kitchen");
    CHECK(lamp.status() == "lamp kitchen: off");
    lamp.handle(Motion{"kitchen"});
    CHECK_MESSAGE(lamp.status() == "lamp kitchen: off", "before the first Tick it is 12 o'clock");
    lamp.handle(Tick{20});
    CHECK_MESSAGE(lamp.status() == "lamp kitchen: off", "the night alone doesn't switch the lamp on");
    lamp.handle(Motion{"bath"});
    CHECK_MESSAGE(lamp.status() == "lamp kitchen: off", "the motion was in another room");
    lamp.handle(Motion{"kitchen"});
    CHECK(lamp.status() == "lamp kitchen: on");
    CHECK(lamp.count_on() == 1);
    lamp.handle(Temperature{"kitchen", 5});
    CHECK(lamp.status() == "lamp kitchen: on");
}

TEST_CASE("part 1: the borders of the night") {
    for (int hour : {0, 5, 6, 12, 19, 20, 23}) {
        CAPTURE(hour);
        Lamp lamp("hall");
        lamp.handle(Tick{hour});
        lamp.handle(Motion{"hall"});
        const bool night = hour == 0 || hour == 5 || hour == 20 || hour == 23;
        CHECK(lamp.count_on() == (night ? 1 : 0));
    }
}

TEST_CASE("part 1: the morning switches the lamp off") {
    Lamp lamp("hall");
    lamp.handle(Tick{23});
    lamp.handle(Motion{"hall"});
    lamp.handle(Tick{2});
    CHECK_MESSAGE(lamp.count_on() == 1, "it is still night");
    lamp.handle(Tick{6});
    CHECK(lamp.status() == "lamp hall: off");
}

TEST_CASE("part 2: a heater keeps its room warm") {
    Heater h("bath", 22);
    CHECK(h.status() == "heater bath: off");
    h.handle(Temperature{"kitchen", 5});
    CHECK_MESSAGE(h.count_on() == 0, "the kitchen is cold, not the bath");
    h.handle(Temperature{"bath", 21.9});
    CHECK(h.status() == "heater bath: on");
    CHECK(h.count_on() == 1);
    h.handle(Tick{12});
    h.handle(Motion{"bath"});
    CHECK(h.count_on() == 1);
    h.handle(Temperature{"bath", 22});
    CHECK_MESSAGE(h.status() == "heater bath: off", "exactly the target is warm enough");
}

TEST_CASE("part 3: a group passes events on") {
    Group empty("nothing");
    CHECK(empty.status() == "nothing []");
    CHECK(empty.count_on() == 0);

    Group g("upstairs");
    g.with(std::make_unique<Lamp>("bed")).with(std::make_unique<Heater>("bed", 18));
    CHECK(g.status() == "upstairs [lamp bed: off, heater bed: off]");
    g.handle(Tick{22});
    g.handle(Motion{"bed"});
    CHECK(g.status() == "upstairs [lamp bed: on, heater bed: off]");
    g.handle(Temperature{"bed", 10});
    CHECK(g.count_on() == 2);
}

TEST_CASE("part 4: the home owns its devices") {
    static int alive;
    alive = 0;
    struct Robot : Device {
        int seen = 0;
        Robot() { ++alive; }
        ~Robot() override { --alive; }
        void handle(const Event&) override { ++seen; }
        std::string status() const override { return "robot: " + std::to_string(seen); }
        int count_on() const override { return 3; }
    };
    {
        Home home;
        CHECK(home.report() == "");
        CHECK(home.count_on() == 0);
        Robot& first = home.add<Robot>();
        for (int i = 0; i < 20; ++i) home.add<Robot>();
        home.send(Tick{1});
        CHECK_MESSAGE(first.seen == 1, "the reference should still show the robot inside the home");
        CHECK_MESSAGE(home.count_on() == 63, "count_on should ask each device, also kinds it doesn't know");
        CHECK(alive == 21);
    }
    CHECK_MESSAGE(alive == 0, "the devices should be gone together with their home");
}

TEST_CASE("all together: an evening at home") {
    Home home;
    home.add<Lamp>("kitchen");
    home.add<Heater>("kitchen", 20.0);
    Group& up = home.add<Group>("upstairs");
    up.with(std::make_unique<Lamp>("bath"));
    auto inner = std::make_unique<Group>("closet");
    inner->with(std::make_unique<Lamp>("closet"));
    up.with(std::move(inner));

    home.send(Tick{21});
    home.send(Motion{"kitchen"});
    home.send(Motion{"closet"});
    home.send(Temperature{"kitchen", 17.5});
    CHECK(home.report() ==
          "lamp kitchen: on\n"
          "heater kitchen: on\n"
          "upstairs [lamp bath: off, closet [lamp closet: on]]\n");
    CHECK(home.count_on() == 3);
    home.send(Tick{7});
    CHECK_MESSAGE(home.count_on() == 1, "in the morning only the heater is still on");
}
