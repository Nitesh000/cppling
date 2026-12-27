// headers: Announce here, build there
//
// Larger programs consist of many .cpp files. Each one is compiled on its own, and in the
// end the linker joins the pieces. To call a function from another file, a file only has
// to know what it looks like. That is a declaration, and it goes into a header:
//
//     // greeting.hpp                          // greeting.cpp
//     #pragma once                             #include "greeting.hpp"
//     std::string greet(int hour);             std::string greet(int hour) { ... }
//         ^ declaration, ends with ;               ^ definition, has a body { }
//
// #include copies the header into the file. That leads to three rules:
//   1. A header starts with #pragma once. Without it, a header that arrives twice in the
//      same file declares everything twice.
//   2. A function may be defined only once in the whole program. A body in a header would
//      end up in each .cpp file that includes it: "multiple definition". (`inline` lifts
//      this rule. So far, all our functions were in headers, so they needed it.)
//   3. Declaration and definition must agree on the name and the types. Otherwise they are
//      two different functions, and the linker reports an "undefined reference".
//
// YOUR TASK: this small library breaks each of the rules once. Repair temperature.hpp and
// temperature.cpp. All temperatures are doubles. In the end, the header contains only the
// constant and declarations, no bodies, and there is no `inline` in front of a function.
//
// Check it:  ./cppling check headers
// Stuck?     ./cppling hint headers

inline constexpr double freezing_point{0.0};  // of water, in degrees Celsius

double to_fahrenheit(double celsius);
double to_celsius(double fahrenheit);

bool is_freezing(double celsius) {
    return celsius <= freezing_point;
}
