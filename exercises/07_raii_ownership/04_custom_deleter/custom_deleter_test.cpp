#include "custom_deleter.hpp"

#include <doctest/doctest.h>

#include <stdexcept>
#include <string>
#include <utility>

TEST_CASE("an opened sensor is closed at the end of the block") {
    REQUIRE(sensors_open_now() == 0);
    {
        auto s = open_sensor(3);
        REQUIRE_MESSAGE(s != nullptr, "port 3 has a sensor, so open_sensor must return it");
        CHECK(sensors_open_now() == 1);
        CHECK(sensor_read(s.get()) == 30);
    }
    CHECK_MESSAGE(sensors_open_now() == 0, "the sensor is still open after its owner has gone");
}

TEST_CASE("moving the owner does not close the sensor twice") {
    {
        auto a = open_sensor(1);
        auto b = std::move(a);
        CHECK(sensors_open_now() == 1);
    }
    CHECK(sensors_open_now() == 0);
    CHECK(sensors_wrongly_closed() == 0);
}

TEST_CASE("a port without a sensor throws") {
    CHECK_THROWS_AS(open_sensor(42), std::runtime_error);
    CHECK_THROWS_AS(average(0, 5), std::runtime_error);
    CHECK_MESSAGE(sensors_wrongly_closed() == 0, "the library was asked to close a sensor that was never open");
}

TEST_CASE("average reads the mean of several values") {
    CHECK(average(2, 1) == doctest::Approx(20));
    CHECK_MESSAGE(average(2, 4) == doctest::Approx(21.5), "(20 + 21 + 22 + 23) / 4 is 21.5, and not a whole number");
    CHECK(sensors_open_now() == 0);
}

TEST_CASE("average needs at least one value") {
    CHECK_THROWS_AS(average(2, 0), std::invalid_argument);
    CHECK_THROWS_AS(average(2, -3), std::invalid_argument);
}

TEST_CASE("the sensor is closed when a read fails") {
    sensor_fail_after(2);
    CHECK_THROWS_AS(average(5, 10), std::runtime_error);
    sensor_fail_after(-1);
    CHECK_MESSAGE(sensors_open_now() == 0, "the exception left the sensor open");
}

TEST_CASE("the label arrives as a std::string") {
    auto s = open_sensor(7);
    REQUIRE(s != nullptr);
    CHECK(label(*s) == "sensor on port 7");
}

TEST_CASE("the safety costs nothing") {
    CHECK_MESSAGE(sizeof(SensorPtr) == sizeof(sensor*), "a deleter without members needs no space");
}
