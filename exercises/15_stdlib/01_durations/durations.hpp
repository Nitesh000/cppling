// durations: Time has units
//
// `sleep(30)`: seconds or milliseconds? A Mars probe was lost because two teams
// used different units. In <chrono> the unit is part of the type:
//
//     using namespace std::chrono_literals;
//     std::chrono::seconds wait = 2min;            // 120 seconds. Exact, so automatic
//     auto all = 1h + 30min;                       // units can be mixed
//     wait.count()                                 // the bare number, 120
//
// If something would be lost, the compiler wants to hear from you what to do:
//
//     std::chrono::duration_cast<std::chrono::minutes>(119s)    // 1min, cuts off
//     std::chrono::floor / round / ceil<std::chrono::minutes>(119s)    // 1, 2, 2min
//
// A duration may also hold a double. `std::chrono::duration<double>` is seconds with
// a fraction, `std::chrono::duration<double, std::ratio<60>>` minutes with a fraction.
// Nothing is lost there, so no cast is needed.
//
// A duration is a length of time, a time_point is a moment. moment - moment = duration.
//
// YOUR TASK: write the five functions. Calculate with durations as long as you can,
// and call count() only at the very end.
//
// Check it:  ./cppling check durations
// Stuck?     ./cppling hint durations

#pragma once

#include <chrono>
#include <format>
#include <ratio>
#include <string>
#include <vector>

// All laps together.
inline std::chrono::milliseconds total(const std::vector<std::chrono::milliseconds>& laps) {
    return {};  // TODO
}

// 3725 seconds are "1:02:05", 59 seconds are "0:00:59". Never negative. More than
// a day is possible: "30:00:00".
inline std::string clock_text(std::chrono::seconds time) {
    return "";  // TODO
}

// Phone calls are billed by the minute, and a minute that has begun counts.
inline long long billed_minutes(std::chrono::milliseconds call) {
    return -1;  // TODO
}

// The average speed in kilometres per hour.
inline double kmh(double kilometres, std::chrono::seconds time) {
    return -1;  // TODO
}

// Has `limit` passed since `start`? Exactly at the limit: yes.
inline bool timed_out(std::chrono::steady_clock::time_point start, std::chrono::steady_clock::time_point now,
                      std::chrono::milliseconds limit) {
    return false;  // TODO
}
