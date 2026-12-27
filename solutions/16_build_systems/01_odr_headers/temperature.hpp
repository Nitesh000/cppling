// odr_headers: solution
#pragma once

// `inline` has little to do with speed today. It means: "this definition may
// appear in many .cpp files. They are all the same, keep one of them."
//
// Inline variables exist since C++17. Before that, people wrote
// `extern int conversions;` here and the definition in exactly one .cpp file.
// That still works, and is the better choice for code that changes often:
// a change in a .cpp file recompiles one file, a change in a header many.
//
// `static` would silence the linker too, but gives every .cpp file its own
// private copy: three counters that all count wrong.
inline int conversions = 0;

inline double to_fahrenheit(double celsius) {
    ++conversions;
    return celsius * 9 / 5 + 32;
}

inline double to_celsius(double fahrenheit) {
    ++conversions;
    return (fahrenheit - 32) * 5 / 9;
}
