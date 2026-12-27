#include "thermostat.hpp"

// Did the vendor's header arrive here through thermostat.hpp?
#ifdef VENDOR_SENSOR_HPP
constexpr bool vendor_header_leaks = true;
#else
constexpr bool vendor_header_leaks = false;
#endif

#include <doctest/doctest.h>

#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

TEST_CASE("users of the class don't see the vendor's header") {
    CHECK_MESSAGE(!vendor_header_leaks, "thermostat.hpp still includes vendor_sensor.hpp");
}

TEST_CASE("the class holds one pointer and nothing else") {
    CHECK_MESSAGE(sizeof(Thermostat) == sizeof(std::unique_ptr<int>), "a Thermostat has " << sizeof(Thermostat) << " bytes");
}

TEST_CASE("a thermostat can be moved but not copied") {
    CHECK_FALSE(std::is_copy_constructible_v<Thermostat>);
    CHECK_FALSE(std::is_copy_assignable_v<Thermostat>);
    CHECK_MESSAGE(std::is_nothrow_move_constructible_v<Thermostat>, "the move constructor is missing, or not noexcept");
    CHECK_MESSAGE(std::is_nothrow_move_assignable_v<Thermostat>, "the move assignment is missing, or not noexcept");
}

TEST_CASE("it heats when the average is below the target") {
    Thermostat t("kitchen", 21);
    CHECK(t.room() == "kitchen");
    CHECK_FALSE(t.heating());
    t.measure(19.5);
    CHECK(t.heating());
    t.measure(24);
    CHECK_FALSE(t.heating());
    CHECK(t.measurements() == 2);
}

TEST_CASE("two thermostats are independent, and moving keeps the data") {
    Thermostat a("bath", 23);
    Thermostat b("attic", 10);
    a.measure(20);
    CHECK(b.measurements() == 0);

    Thermostat moved = std::move(a);
    CHECK(moved.room() == "bath");
    CHECK(moved.measurements() == 1);
    b = std::move(moved);
    CHECK(b.room() == "bath");
    CHECK(b.heating());
}
