// headers: solution

// Now the header may arrive in the same file as often as it likes: weather.hpp and the
// test both include it. You will also see the old way in many projects, the include guard:
//     #ifndef TEMPERATURE_HPP
//     #define TEMPERATURE_HPP
//     ...
//     #endif
#pragma once

// Constants can stay in a header. `inline` makes sure there is only one in the program.
inline constexpr double freezing_point{0.0};  // of water, in degrees Celsius

double to_fahrenheit(double celsius);
double to_celsius(double fahrenheit);

// Only the declaration. When the body in the .cpp file changes, just that one file has to
// be compiled again. In a big project that saves hours. `inline` with the body here would
// work as well, and is common for very small functions.
bool is_freezing(double celsius);
