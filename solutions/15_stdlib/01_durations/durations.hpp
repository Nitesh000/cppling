// durations: solution

#pragma once

#include <chrono>
#include <format>
#include <ratio>
#include <string>
#include <vector>

inline std::chrono::milliseconds total(const std::vector<std::chrono::milliseconds>& laps) {
    // Durations start with an unknown value, like an int. {0} or {} sets them.
    // The standard makes milliseconds at least 45 bits wide, so there is room.
    std::chrono::milliseconds sum{0};
    for (auto lap : laps) sum += lap;
    return sum;
}

inline std::string clock_text(std::chrono::seconds time) {
    // hh_mm_ss does the dividing. By hand you would write time / 1h, then
    // time % 1h / 1min: durations know / and % as well.
    const std::chrono::hh_mm_ss parts(time);
    return std::format("{}:{:02}:{:02}", parts.hours().count(), parts.minutes().count(), parts.seconds().count());
}

inline long long billed_minutes(std::chrono::milliseconds call) {
    // No (ms + 59999) / 60000. The name says what happens to the rest.
    return std::chrono::ceil<std::chrono::minutes>(call).count();
}

inline double kmh(double kilometres, std::chrono::seconds time) {
    // Hours as a double: the conversion loses nothing, so it is automatic. With
    // duration_cast<std::chrono::hours>, two and a half hours would become two.
    const std::chrono::duration<double, std::ratio<3600>> hours = time;
    return kilometres / hours.count();
}

inline bool timed_out(std::chrono::steady_clock::time_point start, std::chrono::steady_clock::time_point now,
                      std::chrono::milliseconds limit) {
    // Comparing different units is safe: both sides are converted to the finer one.
    // Always measure with steady_clock. system_clock can jump, when the computer
    // corrects its time.
    return now - start >= limit;
}
