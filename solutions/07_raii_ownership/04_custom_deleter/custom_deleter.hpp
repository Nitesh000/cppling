// custom_deleter: solution

#pragma once

#include <cstdlib>
#include <memory>
#include <stdexcept>
#include <string>

#include "sensor_api.hpp"

// A struct is better than a function pointer as the deleter type. With
// std::unique_ptr<sensor, void (*)(sensor*)> every pointer would carry the
// function's address along, twice the size, and you could pass a wrong one.
struct SensorCloser {
    // unique_ptr never calls this with nullptr, so no check is needed.
    void operator()(sensor* s) const { sensor_close(s); }
};
using SensorPtr = std::unique_ptr<sensor, SensorCloser>;

struct FreeDeleter {
    void operator()(char* text) const { std::free(text); }
};
using CString = std::unique_ptr<char, FreeDeleter>;

inline SensorPtr open_sensor(int port) {
    // Put the raw pointer into its owner in the very same statement, so there
    // is no gap in which it could get lost.
    SensorPtr s(sensor_open(port));
    if (!s) throw std::runtime_error("no sensor on port " + std::to_string(port));
    return s;
}

inline double average(int port, int count) {
    if (count < 1) throw std::invalid_argument("average needs at least one value");
    const auto s = open_sensor(port);
    double sum = 0;
    for (int i = 0; i < count; ++i) {
        const int value = sensor_read(s.get());
        // In C you would need a sensor_close before every early exit.
        if (value < 0) throw std::runtime_error("reading failed on port " + std::to_string(port));
        sum += value;
    }
    return sum / count;
}

inline std::string label(const sensor& s) {
    // If the std::string constructor throws (no memory), the C string is still
    // freed. With a plain char* and free() after it, it would leak.
    const CString text(sensor_label(&s));
    return text.get();
}

// Real projects have one small header with such aliases per C library, for
// example `using SslPtr = std::unique_ptr<SSL, SslFree>;`.
