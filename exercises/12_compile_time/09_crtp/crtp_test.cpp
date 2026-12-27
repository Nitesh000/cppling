#include "crtp.hpp"

#include <doctest/doctest.h>

#include <type_traits>
#include <vector>

TEST_CASE("sensors report their value and unit") {
    Thermometer t(21);
    CHECK(t.report() == "21 C (from 1 reading)");
    CHECK(t.report() == "21 C (from 2 readings)");
    Barometer b(1013);
    CHECK(b.report() == "1013 hPa (from 1 reading)");
}

TEST_CASE("each kind of sensor is counted separately") {
    CHECK(Thermometer::alive() == 0);
    Thermometer a(1), b(2);
    {
        Barometer c(3);
        CHECK_MESSAGE(Thermometer::alive() == 2, "a new Barometer must not be counted as a Thermometer");
        CHECK(Barometer::alive() == 1);
    }
    CHECK(Barometer::alive() == 0);
    CHECK(Thermometer::alive() == 2);
}

TEST_CASE("copies and temporary objects are counted correctly") {
    {
        std::vector<Barometer> many(5, Barometer(1000));
        CHECK(Barometer::alive() == 5);
        many.pop_back();
        CHECK(Barometer::alive() == 4);
        many.reserve(100);
        CHECK(Barometer::alive() == 4);
    }
    CHECK(Barometer::alive() == 0);
}

TEST_CASE("a copy remembers the number of readings") {
    Thermometer t(5);
    t.report();
    Thermometer copy = t;
    CHECK(copy.report() == "5 C (from 2 readings)");
}

TEST_CASE("nothing is virtual any more") {
    CHECK_MESSAGE(!std::is_polymorphic_v<Thermometer>, "Thermometer still has a virtual function");
    CHECK_MESSAGE(!std::is_polymorphic_v<Barometer>, "Barometer still has a virtual function");
    CHECK_MESSAGE(sizeof(Thermometer) == 2 * sizeof(int),
                  "a value and a number of readings need " << 2 * sizeof(int) << " bytes, not " << sizeof(Thermometer));
}
