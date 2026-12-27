#include "netstring.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <cstdio>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <string_view>
#include <vector>

namespace {
std::string readable(std::string_view s) {
    std::string out;
    for (unsigned char c : s) {
        char hex[8];
        std::snprintf(hex, sizeof hex, "\\x%02x", c);
        out += (c >= 32 && c < 127) ? std::string(1, static_cast<char>(c)) : std::string(hex);
    }
    return "\"" + out + "\"";
}

std::string current_input;  // printed when a sanitizer stops the program

// The input is copied into a block of exactly its size, so AddressSanitizer
// notices when somebody reads even one byte too far.
std::optional<std::vector<std::string>> decode_exact(const std::string& message) {
    auto block = std::make_unique<char[]>(message.size());
    message.copy(block.get(), message.size());
    current_input = readable(message);
    return decode(std::string_view(block.get(), message.size()));
}

std::vector<std::string> random_texts(std::mt19937& gen) {
    std::vector<std::string> texts(gen() % 4);
    for (auto& t : texts)
        for (std::size_t n = gen() % 14; n > 0; --n) t += "ab:10 \n"[gen() % 7];
    return texts;
}

std::string damage(std::string s, std::mt19937& gen) {
    static const std::string evil = "0123456789::-+ a\xff";
    for (std::size_t n = 1 + gen() % 3; n > 0; --n) {
        const std::size_t at = s.empty() ? 0 : gen() % s.size();
        const char c = evil[gen() % evil.size()];
        switch (gen() % 5) {
            case 0: s.insert(at, 1, c); break;
            case 1: if (!s.empty()) s.erase(at, 1); break;
            case 2: if (!s.empty()) s[at] = c; break;
            case 3: s.resize(at); break;
            default: s.insert(at, 9 + gen() % 14, '9'); break;
        }
    }
    return s;
}
}  // namespace

// The sanitizers call this function before they write their report.
extern "C" __attribute__((visibility("default"))) void __asan_on_error() {
    std::fprintf(stderr, "\nThe input that caused this: %s\n", current_input.c_str());
}

TEST_CASE("nice messages are read") {
    CHECK(decode_exact("5:hello3:abc0:") == std::vector<std::string>{"hello", "abc", ""});
    CHECK(decode_exact("") == std::vector<std::string>{});
    CHECK(decode_exact("12:hello:world!") == std::vector<std::string>{"hello:world!"});
}

TEST_CASE("messages with obvious mistakes are refused") {
    for (const std::string bad : {":", ":abc", "x", "3x:abc", "-1:a", "+1:a", " 1:a", "1 :a", "05:hello", "00:"}) {
        CAPTURE(bad);
        CHECK_FALSE(decode_exact(bad).has_value());
    }
}

TEST_CASE("messages that are cut off are refused") {
    for (const std::string bad : {"5", "5:", "5:hell", "3:abc4", "3:abc4:de"}) {
        CAPTURE(bad);
        CHECK_FALSE(decode_exact(bad).has_value());
    }
}

TEST_CASE("gigantic lengths are refused") {
    // The last two are 2^32 + 1 and 2^64 + 1: in a small number they look like 1.
    for (const std::string bad : {"2147483647:a", "99999999999:a", "4294967297:a", "18446744073709551617:a"}) {
        CAPTURE(bad);
        CHECK_FALSE(decode_exact(bad).has_value());
    }
}

TEST_CASE("the fuzzer: whatever comes in, the answer is right") {
    std::mt19937 gen(1234);
    for (int round = 0; round < 20'000; ++round) {
        const auto texts = random_texts(gen);
        const std::string valid = encode(texts);
        REQUIRE_MESSAGE(decode_exact(valid) == texts, "this message is valid: ", readable(valid));

        const std::string damaged = damage(valid, gen);
        const auto result = decode_exact(damaged);
        // Every list of texts has exactly one encoding. So if decode accepts the
        // message, encoding the result again must give the same message.
        if (result)
            REQUIRE_MESSAGE(encode(*result) == damaged, "accepted, but this isn't a valid message: ", readable(damaged));
    }
}
