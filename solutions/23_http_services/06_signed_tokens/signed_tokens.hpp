// signed_tokens: solution
#pragma once

#include <charconv>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

#include "hmac.hpp"

template <class Bytes>
bool constant_time_equal(const Bytes& a, const Bytes& b) {
    // The length of a signature is no secret, so this may return early. Without the check,
    // the empty signature was "equal" to everything: the worst hole of all.
    if (a.size() != b.size()) return false;
    // XOR gives 0 for equal bytes. OR collects every difference and never loses one. No
    // `if` inside the loop, so the time doesn't depend on the content.
    unsigned char difference = 0;
    for (std::size_t i = 0; i < a.size(); ++i)
        difference = static_cast<unsigned char>(difference | (static_cast<unsigned char>(a[i]) ^ static_cast<unsigned char>(b[i])));
    return difference == 0;
    // A clever compiler could still find a shortcut. Libraries have tested functions for
    // this: CRYPTO_memcmp in OpenSSL, sodium_memcmp in libsodium. Prefer them at work.
}

inline std::string sign(const std::string& key, const std::string& user, long expires) {
    if (user.empty() || user.find('.') != std::string::npos) throw std::invalid_argument("a user name must not be empty or contain a '.'");
    // The signature covers *everything* the server will believe later.
    std::string content = user + "." + std::to_string(expires);
    return content + "." + crypto::hmac(key, content);
}

inline std::optional<std::string> verify(const std::string& key, const std::string& token, long now) {
    // The signature first. Until it is right, the rest is just text from a stranger, and
    // the less code touches it, the better.
    auto last = token.rfind('.');
    if (last == std::string::npos) return std::nullopt;
    std::string content = token.substr(0, last);
    if (!constant_time_equal(token.substr(last + 1), crypto::hmac(key, content))) return std::nullopt;

    auto dot = content.find('.');
    if (dot == std::string::npos || dot == 0) return std::nullopt;
    std::string_view number = std::string_view(content).substr(dot + 1);
    long expires = 0;
    // atol says 0 for "x" and has undefined behaviour for numbers that are too big.
    auto [end, error] = std::from_chars(number.data(), number.data() + number.size(), expires);
    if (error != std::errc{} || end != number.data() + number.size()) return std::nullopt;
    if (now >= expires) return std::nullopt;
    return content.substr(0, dot);
}

// One thing such a token cannot do: be taken back before it expires. So make it valid for
// minutes, not months, or keep a list of tokens that were withdrawn.
