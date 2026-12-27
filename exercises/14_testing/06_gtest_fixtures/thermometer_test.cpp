// gtest_fixtures: GoogleTest
//
// Many companies use GoogleTest. The ideas are the ones you know, the words differ:
//
//     TEST(Parser, RefusesEmptyInput) {            // group, name
//         EXPECT_EQ(parse("7"), 7);                // like CHECK
//         ASSERT_TRUE(ready());                    // like REQUIRE
//         EXPECT_THROW(parse(""), ParseError);
//         EXPECT_NEAR(root(2), 1.4142, 0.0001);    // for doubles: close enough
//     }
//
// Never compare calculated doubles with EXPECT_EQ: 0.1 + 0.2 isn't exactly 0.3.
// EXPECT_DOUBLE_EQ allows tiny rounding differences, EXPECT_NEAR takes a tolerance.
//
// Instead of subcases there are *fixtures*: a class with everything the tests need.
// TEST_F gives every test a new object of it, whose members it can use directly.
//
//     class ShopTest : public testing::Test { protected: Shop shop{"Berlin"}; };
//     TEST_F(ShopTest, OpensAtNine) { EXPECT_EQ(shop.opens(), 9); }
//
// And tables are written like this. Every value becomes a test of its own:
//
//     class EvenTest : public testing::TestWithParam<int> {};
//     TEST_P(EvenTest, IsEven) { EXPECT_EQ(GetParam() % 2, 0); }
//     INSTANTIATE_TEST_SUITE_P(SomeNumbers, EvenTest, testing::Values(0, 2, -4));
//
// YOUR TASK: test everything that thermometer.hpp promises. Use the fixture, and a
// TEST_P with pairs of temperatures for to_fahrenheit.
//
// Check it:  ./cppling check gtest_fixtures
// Stuck?     ./cppling hint gtest_fixtures

#include "thermometer.hpp"

#include <gtest/gtest.h>

#include <stdexcept>
#include <utility>

class ThermometerTest : public testing::Test {
protected:
    // TODO: some temperatures would help. The constructor of the fixture is a good
    // place to add them.
    Thermometer thermometer;
};

TEST_F(ThermometerTest, CountsItsValues) {
    thermometer.add(20.5);
    EXPECT_EQ(thermometer.count(), 1u);
}

// TODO: average, highest, lowest, reset, and everything that throws

class FahrenheitTest : public testing::TestWithParam<std::pair<double, double>> {};

TEST_P(FahrenheitTest, ConvertsFromCelsius) {
    const auto [celsius, fahrenheit] = GetParam();
    EXPECT_DOUBLE_EQ(to_fahrenheit(celsius), fahrenheit);
}

// TODO: is one pair enough? Which mistakes would survive with -40?
INSTANTIATE_TEST_SUITE_P(KnownTemperatures, FahrenheitTest, testing::Values(std::pair{-40.0, -40.0}));
