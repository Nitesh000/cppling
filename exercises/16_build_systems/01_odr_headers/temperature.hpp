// odr_headers: Bug hunt: the function that existed twice
//
// Every .cpp file is compiled alone. `#include` pastes the text of a header
// into it, and at the end the linker joins the results into one program.
//
//     kitchen.cpp    + temperature.hpp --> kitchen.o    --+
//     greenhouse.cpp + temperature.hpp --> greenhouse.o --+--> program
//
// The One Definition Rule (ODR) says: a normal function or global variable has
// exactly ONE definition in the whole program. A header with a definition in
// it breaks this rule as soon as two .cpp files include it, and the linker
// complains. (Classes and templates may be repeated, if they are identical.)
//
// YOUR TASK: the linker refuses this program. Repair this header. Everything
// must stay in this file, and there must be ONE counter shared by everybody,
// not one for each .cpp file.
//
// Check it:  ./cppling check odr_headers
// Stuck?     ./cppling hint odr_headers
#pragma once

// How many conversions the whole program has done.
int conversions = 0;

double to_fahrenheit(double celsius) {
    ++conversions;
    return celsius * 9 / 5 + 32;
}

double to_celsius(double fahrenheit) {
    ++conversions;
    return (fahrenheit - 32) * 5 / 9;
}
