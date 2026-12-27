// custom_deleter: Borrowed from C
//
// Many libraries are written in C: SQLite, OpenSSL, SDL, graphics drivers. They
// give you a pointer and a function to give it back. `delete` would be wrong,
// as only the library knows how to clean up its objects.
//
// You could write a whole class for each, like File in the exercise before. It
// is shorter with std::unique_ptr, whose second template argument says HOW to
// delete. It is a small struct that can be called like a function:
//
//     struct WindowCloser {
//         void operator()(Window* w) const { close_window(w); }
//     };
//     using WindowPtr = std::unique_ptr<Window, WindowCloser>;
//
//     WindowPtr w(open_window());    // close_window(w) runs by itself
//
// YOUR TASK: wrap the library in sensor_api.hpp (read it first).
//   1. SensorCloser returns a sensor with sensor_close, and FreeDeleter returns
//      memory with std::free.
//   2. open_sensor opens a port, and throws std::runtime_error if the library
//      returns nullptr.
//   3. average opens the port, reads `count` values and returns their mean. It
//      throws std::runtime_error when a read fails (a negative value), and
//      std::invalid_argument when count is below 1.
//   4. label returns the sensor's label as a std::string, without a leak.
// Call sensor_close and std::free only inside the two deleters.
//
// Check it:  ./cppling check custom_deleter
// Stuck?     ./cppling hint custom_deleter

#pragma once

#include <cstdlib>
#include <memory>
#include <stdexcept>
#include <string>

#include "sensor_api.hpp"

struct SensorCloser {
    void operator()(sensor* s) const {
        // TODO
        (void)s;
    }
};
using SensorPtr = std::unique_ptr<sensor, SensorCloser>;

struct FreeDeleter {
    void operator()(char* text) const {
        // TODO
        (void)text;
    }
};
using CString = std::unique_ptr<char, FreeDeleter>;

inline SensorPtr open_sensor(int port) {
    // TODO
    (void)port;
    return nullptr;
}

inline double average(int port, int count) {
    // TODO
    (void)port;
    (void)count;
    return 0;
}

inline std::string label(const sensor& s) {
    // TODO
    (void)s;
    return "";
}
