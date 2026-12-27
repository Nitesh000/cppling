// gtest_fixtures: solution

#include "thermometer.hpp"

#include <gtest/gtest.h>

#include <stdexcept>
#include <utility>

class ThermometerTest : public testing::Test {
protected:
    // Chosen with care: the highest is neither first nor last, all values are
    // different, two are negative, and the parts behind the point don't cancel out.
    // With 1, 2, 3 many bugs would look right.
    // Older code does this in a function SetUp(). A constructor is simpler.
    ThermometerTest() {
        for (double t : {-2.0, 10.0, 4.5, -8.25}) thermometer.add(t);
    }

    Thermometer thermometer;
    Thermometer empty;
};

TEST_F(ThermometerTest, CountsItsValues) {
    EXPECT_EQ(thermometer.count(), 4u);
    EXPECT_EQ(empty.count(), 0u);
}

TEST_F(ThermometerTest, CalculatesTheAverage) {
    EXPECT_DOUBLE_EQ(thermometer.average(), 1.0625);
}

TEST_F(ThermometerTest, KnowsTheExtremes) {
    EXPECT_DOUBLE_EQ(thermometer.highest(), 10.0);
    EXPECT_DOUBLE_EQ(thermometer.lowest(), -8.25);
}

TEST_F(ThermometerTest, FindsTheHighestOfNegativeValues) {
    // A classic bug starts the search for the maximum at 0.
    empty.add(-7.0);
    empty.add(-3.0);
    EXPECT_DOUBLE_EQ(empty.highest(), -3.0);
}

TEST_F(ThermometerTest, HasNoStatisticsWithoutValues) {
    EXPECT_THROW(empty.average(), std::logic_error);
    EXPECT_THROW(empty.highest(), std::logic_error);
    EXPECT_THROW(empty.lowest(), std::logic_error);
}

TEST_F(ThermometerTest, RefusesTheImpossible) {
    EXPECT_THROW(thermometer.add(-273.16), std::invalid_argument);
    EXPECT_EQ(thermometer.count(), 4u);
    EXPECT_NO_THROW(thermometer.add(-273.15));
    EXPECT_EQ(thermometer.count(), 5u);
}

TEST_F(ThermometerTest, ForgetsEverythingOnReset) {
    thermometer.reset();
    EXPECT_EQ(thermometer.count(), 0u);
    thermometer.add(3.0);
    EXPECT_DOUBLE_EQ(thermometer.average(), 3.0);
}

class FahrenheitTest : public testing::TestWithParam<std::pair<double, double>> {};

TEST_P(FahrenheitTest, ConvertsFromCelsius) {
    const auto [celsius, fahrenheit] = GetParam();
    // 37 * 9 / 5 + 32 isn't exactly 98.6 on a computer. EXPECT_DOUBLE_EQ accepts
    // results that are a few of the smallest possible steps apart.
    EXPECT_DOUBLE_EQ(to_fahrenheit(celsius), fahrenheit);
}

// A line needs two points, so two pairs are the minimum. 0 and 100 are values that
// every reader can check in their head. One with a fraction completes it.
INSTANTIATE_TEST_SUITE_P(KnownTemperatures, FahrenheitTest,
                         testing::Values(std::pair{-40.0, -40.0}, std::pair{0.0, 32.0}, std::pair{37.0, 98.6},
                                         std::pair{100.0, 212.0}));
