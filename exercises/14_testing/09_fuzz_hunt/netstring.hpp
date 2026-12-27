// fuzz_hunt: Bug hunt: Input from hell
//
// This decoder reads a list of texts from the network. Each text is sent with its
// length in front: length, colon, text.
//
//     5:hello3:abc0:     ->  "hello", "abc", ""
//
// All tests with nice input pass. But the internet isn't nice. A *fuzzer* throws
// damaged input at a program: it takes a valid message, changes, cuts and doubles
// some bytes, and does that many thousand times. Together with the sanitizers,
// which notice every step outside of the memory, this finds the bugs that attackers
// look for. The famous Heartbleed bug was exactly of this kind: a length that was
// believed without a check.
//
// The fuzzer in the test uses a fixed seed, so you see the same failure again. (Real
// projects use libFuzzer or AFL++, which watch the program and learn which changes
// reach new code.)
//
// YOUR TASK: make `decode` safe. For every input it returns either all texts, or
// std::nullopt if the message isn't perfect. It never throws and never reads
// outside. A length has only digits, and no needless zeros in front ("05" is wrong,
// "0" is fine). Read the failing input that the test shows you, find the reason,
// repair, and run again. There is more than one bug.
//
// Check it:  ./cppling check fuzz_hunt
// Stuck?     ./cppling hint fuzz_hunt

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
    const char* data = message.data();
    std::size_t pos = 0;
    while (pos < message.size()) {
        int length = 0;
        while (data[pos] != ':') {
            length = length * 10 + (data[pos] - '0');
            ++pos;
        }
        ++pos;
        std::string text;
        for (int i = 0; i < length; ++i) text += data[pos + i];
        texts.push_back(text);
        pos += length;
    }
    return texts;
}
