#include "units.hpp"

#include <doctest/doctest.h>

#include <string>
#include <type_traits>

namespace {

// True if the compiler is able to calculate f(A(1), B(2)).
template <typename F, typename A, typename B>
constexpr bool at_compile_time = requires { typename std::bool_constant<(F{}(A(1), B(2)), true)>; };

// Calls f with the arguments if that compiles, and compares type and value.
// Otherwise it says what is missing.
template <typename Expected, typename F, typename... Args>
void check(const std::string& what, double value, F f, Args... args) {
    if constexpr (requires { f(args...); }) {
        using Got = decltype(f(args...));
        CAPTURE(what);
        if constexpr (std::is_same_v<Got, Expected>) {
            if constexpr (std::is_same_v<Got, double>)
                CHECK(f(args...) == doctest::Approx(value));
            else
                CHECK(f(args...).value() == doctest::Approx(value));
        } else {
            FAIL_CHECK("the result has the wrong type");
        }
    } else {
        FAIL_CHECK("this doesn't compile yet: " << what);
    }
}

// `-> decltype(...)` lets the compiler ask whether an operation exists.
constexpr auto add = [](auto a, auto b) -> decltype(a + b) { return a + b; };
constexpr auto sub = [](auto a, auto b) -> decltype(a - b) { return a - b; };
constexpr auto neg = [](auto a) -> decltype(-a) { return -a; };
constexpr auto mul = [](auto a, auto b) -> decltype(a * b) { return a * b; };
constexpr auto divide = [](auto a, auto b) -> decltype(a / b) { return a / b; };
constexpr auto less = [](auto a, auto b) -> decltype(a < b) { return a < b; };
constexpr auto in = [](auto a, auto unit) -> decltype(a.in(unit)) { return a.in(unit); };
constexpr auto square_root = [](auto a) -> decltype(root(a)) { return root(a); };

template <typename F, typename... Args>
constexpr bool compiles = requires(F f, Args... args) { f(args...); };

template <typename Q>
void check_order(Q small, Q large) {
    if constexpr (requires { small < large; small >= large; small == large; }) {
        CHECK(small < large);
        CHECK(large > small);
        CHECK(small <= small);
        CHECK(small == small);
        CHECK(small != large);
        CHECK_FALSE(small >= large);
    } else {
        FAIL_CHECK("quantities of the same kind can't be compared yet");
    }
}

template <typename A, typename B>
constexpr bool comparable = requires(A a, B b) { a == b; } || requires(A a, B b) { a < b; };

}  // namespace

TEST_CASE("literals create quantities") {
    CHECK((5_m).value() == 5);
    CHECK((2.5_m).value() == 2.5);
    CHECK((5_km).value() == 5000);
    CHECK((0.5_km).value() == 500);
    CHECK((3_s).value() == 3);
    CHECK((0.25_s).value() == 0.25);
    CHECK((2_h).value() == 7200);
    CHECK((1.5_h).value() == 5400);
    CHECK((70_kg).value() == 70);
    CHECK((0.5_kg).value() == 0.5);
}

TEST_CASE("quantities of the same kind can be added and subtracted") {
    check<Length>("length + length", 1500, add, Length(1000), Length(500));
    check<Time>("time - time", 7, sub, Time(10), Time(3));
    check<Speed>("-speed", -4, neg, Speed(4));
}

TEST_CASE("quantities of the same kind can be compared") {
    check_order(Length(1), Length(2));
    check_order(Force(1), Force(2));
}

TEST_CASE("multiplying and dividing creates new units") {
    check<Area>("length * length", 6, mul, Length(2), Length(3));
    check<Speed>("length / time", 25, divide, Length(100), Time(4));
    check<Acceleration>("speed / time", 5, divide, Speed(10), Time(2));
    check<Force>("mass * acceleration", 98.1, mul, Mass(10), Acceleration(9.81));
    check<Ratio>("length / length", 4, divide, Length(8), Length(2));
}

TEST_CASE("numbers scale a quantity") {
    check<Length>("length * 3", 6, mul, Length(2), 3);
    check<Length>("0.5 * length", 1, mul, 0.5, Length(2));
    check<Length>("length / 4", 0.5, divide, Length(2), 4);
}

TEST_CASE("nonsense doesn't compile") {
    CHECK_MESSAGE((!compiles<decltype(add), Length, Time>), "length + time");
    CHECK_MESSAGE((!compiles<decltype(sub), Speed, Length>), "speed - length");
    CHECK_MESSAGE((!compiles<decltype(add), Length, double>), "length + number");
    CHECK_MESSAGE((!comparable<Length, Time>), "length == time");
    CHECK_MESSAGE((!comparable<Length, double>), "length == number");
    CHECK_MESSAGE((!std::is_convertible_v<double, Length>), "a number must not become a length by itself");
}

TEST_CASE("in converts to any unit of the same kind") {
    check<double>("speed.in(m/s)", 25, in, Speed(25), Speed(1));
    check<double>("speed.in(km/h)", 90, in, Speed(25), Speed(1000.0 / 3600));
    check<double>("length.in(km)", 1.5, in, Length(1500), Length(1000));
    CHECK_FALSE((compiles<decltype(in), Speed, Length>));
}

TEST_CASE("AnyQuantity recognises quantities") {
    CHECK(AnyQuantity<Length>);
    CHECK(AnyQuantity<Quantity<7, -3, 2>>);
    CHECK(AnyQuantity<const Force>);
    CHECK(AnyQuantity<const Force&>);
    CHECK_FALSE(AnyQuantity<double>);
    CHECK_FALSE(AnyQuantity<std::string>);
    CHECK_FALSE(AnyQuantity<Length*>);
}

TEST_CASE("the root of an area is a length") {
    check<Length>("root(area)", 3, square_root, Area(9));
    check<Speed>("root(speed * speed)", 5, square_root, Quantity<2, -2, 0>(25));
    CHECK_MESSAGE((!compiles<decltype(square_root), Length>), "the root of a length makes no sense");
    CHECK_MESSAGE((!compiles<decltype(square_root), Quantity<2, -1, 0>>), "one odd exponent is enough to refuse");
}

TEST_CASE("units have names") {
    CHECK(unit_name(Length()) == "m");
    CHECK(unit_name(Speed()) == "m s^-1");
    CHECK(unit_name(Force()) == "m s^-2 kg");
    CHECK(unit_name(Area()) == "m^2");
    CHECK(unit_name(Mass()) == "kg");
    CHECK(unit_name(Quantity<0, -1, 3>()) == "s^-1 kg^3");
    CHECK(unit_name(Ratio()) == "");
}

TEST_CASE("it costs nothing at run time") {
    CHECK(sizeof(Force) == sizeof(double));
    constexpr bool adding = at_compile_time<decltype(add), Length, Length>;
    constexpr bool dividing = at_compile_time<decltype(divide), Length, Time>;
    constexpr bool comparing = at_compile_time<decltype(less), Length, Length>;
    constexpr bool converting = at_compile_time<decltype(in), Length, Length>;
    CHECK_MESSAGE(adding, "+ can't run at compile time");
    CHECK_MESSAGE(dividing, "/ can't run at compile time");
    CHECK_MESSAGE(comparing, "< can't run at compile time");
    CHECK_MESSAGE(converting, "in can't run at compile time");
}
