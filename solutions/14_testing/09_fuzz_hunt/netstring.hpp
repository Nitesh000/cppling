// fuzz_hunt: solution

#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

inline std::string encode(const std::vector<std::string>& texts) {
    std::string out;
    for (const auto& t : texts) out += std::to_string(t.size()) + ":" + t;
    return out;
}

inline std::optional<std::vector<std::string>> decode(std::string_view message) {
    std::vector<std::string> texts;
    // `message` always holds what is still unread. We cut pieces off its front and
    // never touch a raw pointer, so there is no position that could go wrong.
    while (!message.empty()) {
        const std::size_t colon = message.find(':');
        if (colon == std::string_view::npos || colon == 0) return std::nullopt;
        const std::string_view digits = message.substr(0, colon);
        message.remove_prefix(colon + 1);

        if (digits.size() > 1 && digits[0] == '0') return std::nullopt;
        std::size_t length = 0;
        for (char c : digits) {
            if (c < '0' || c > '9') return std::nullopt;
            length = length * 10 + static_cast<std::size_t>(c - '0');
            // Compare in every round. The message is never gigantic, so length stays
            // small and the multiplication can't overflow. A check after the loop
            // would come too late: 2^64 + 1 has turned into 1 by then.
            if (length > message.size()) return std::nullopt;
        }

        // Never write `pos + length <= size` for such checks: the sum itself may
        // overflow. Compare the length with what is left.
        texts.emplace_back(message.substr(0, length));
        message.remove_prefix(length);
    }
    return texts;
}
