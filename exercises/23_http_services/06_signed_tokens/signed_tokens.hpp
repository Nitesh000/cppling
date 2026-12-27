// signed_tokens: Bug hunt: the forged badge
//
// After the login, the server gives the client a *token*, a kind of badge: "this is ada,
// valid until second 5000". The client sends it with each request. What stops ada from
// writing "admin" on it? A signature that only the server can compute, because it needs a
// secret key:
//
//     ada.5000.3f9a...            user . expiry . HMAC(key, everything before)
//
// HMAC is a fingerprint of a text and a key. Change one letter and it is completely
// different. JSON Web Tokens (JWT) work like this.
//
// There is also an attack with a stopwatch. `==` stops at the first difference. So a wrong
// signature with a right first letter takes a few nanoseconds longer, and an attacker who
// measures often enough finds the signature letter by letter. Hence secrets are compared in
// *constant time*: look at every byte, always, and collect the differences.
//
// YOUR TASK: this code works for honest people. Close all the holes:
//
// * A badge is valid only with exactly our signature for exactly this user and expiry.
// * The expiry is a number with digits only. From that second on, the token is invalid.
// * `sign` refuses names that would make a token ambiguous: a std::invalid_argument for
//   an empty name or one with a '.'.
// * `constant_time_equal` reads every byte of both ranges, unless the lengths differ, and
//   `verify` uses it for the signature.
//
// Check it:  ./cppling check signed_tokens
// Stuck?     ./cppling hint signed_tokens
#pragma once

#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

#include "hmac.hpp"  // crypto::hmac(key, message)

// Works with strings, but also with other containers of bytes (such as those in the tests).
template <class Bytes>
bool constant_time_equal(const Bytes& a, const Bytes& b) {
    for (std::size_t i = 0; i < a.size() && i < b.size(); ++i) {
        if (static_cast<unsigned char>(a[i]) != static_cast<unsigned char>(b[i])) return false;
    }
    return true;
}

inline std::string sign(const std::string& key, const std::string& user, long expires) {
    return user + "." + std::to_string(expires) + "." + crypto::hmac(key, user);
}

// The user of a valid token, otherwise std::nullopt. `now` is in seconds, as `expires` is.
inline std::optional<std::string> verify(const std::string& key, const std::string& token, long now) {
    auto first = token.find('.');
    auto last = token.rfind('.');
    if (first == std::string::npos || first == last) return std::nullopt;
    std::string user = token.substr(0, first);
    long expires = std::atol(token.substr(first + 1, last - first - 1).c_str());
    std::string signature = token.substr(last + 1);
    if (expires < now) return std::nullopt;
    if (!constant_time_equal(signature, crypto::hmac(key, user))) return std::nullopt;
    return user;
}
