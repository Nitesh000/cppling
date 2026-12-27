// charconv_speed: solution

#pragma once

#include <charconv>
#include <cstddef>
#include <limits>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <system_error>

inline std::optional<long long> sum_csv(std::string_view text) {
    if (text.empty()) return 0;
    const char* p = text.data();
    const char* const last = p + text.size();
    long long sum = 0;
    while (true) {
        int value = 0;
        const auto [end, error] = std::from_chars(p, last, value);
        // Covers "no number", "+5", " 1" and "too big". from_chars is strict: it accepts
        // a minus, but no plus and no spaces.
        if (error != std::errc{}) return std::nullopt;
        sum += value;
        if (end == last) return sum;
        // The number has to end exactly where the comma is. Without this check "12abc"
        // would be 12 again. Behind a comma another number must follow, so the next
        // round refuses "1,".
        if (*end != ',') return std::nullopt;
        p = end + 1;
    }
}

inline void append_csv(std::string& out, std::span<const int> numbers) {
    // digits10 is 9 for a 32-bit int: every number with 9 digits fits. One more digit
    // is possible, and a minus. So the buffer can never be too small, and we don't have
    // to look at the error.
    char buffer[std::numeric_limits<int>::digits10 + 2];
    bool first = true;
    for (int n : numbers) {
        if (!first) out += ',';
        first = false;
        const auto [end, error] = std::to_chars(buffer, buffer + sizeof buffer, n);
        out.append(buffer, end);
    }
    // std::format_to(std::back_inserter(out), "{}", n) is nearly as good, and nicer to
    // read. std::to_string(n) allocates nothing either for short numbers, because small
    // strings live inside the object, but you can't rely on that for long long.
}
