// headers: solution

// A .cpp file includes its own header first. That way the compiler notices many
// contradictions between the two.
#include "temperature.hpp"

double to_fahrenheit(double celsius) {
    return celsius * 9 / 5 + 32;
}

// With `int` this was an overload: a second function that nobody had announced, while the
// announced one was missing. The compiler can't know that this was a mistake. Only the
// linker sees the whole program, and it can only say what it didn't find.
double to_celsius(double fahrenheit) {
    return (fahrenheit - 32) * 5 / 9;
}

bool is_freezing(double celsius) {
    return celsius <= freezing_point;
}
