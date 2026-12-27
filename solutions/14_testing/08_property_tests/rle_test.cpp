// property_tests: solution

#include "rle.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <random>
#include <string>

namespace {
// Text made of runs, not of characters. Run lengths from 1 to 30 pass the limit of
// 9 several times. The alphabet is small and nasty: upper and lower case of the same
// letter, digits (they could be mistaken for counts), and a space.
//
// gen() % n isn't perfectly fair, but it gives the same numbers with every standard
// library. std::uniform_int_distribution doesn't promise that.
std::string random_text(std::mt19937& gen) {
    static const std::string alphabet = "aAb19 ";
    std::string text;
    const std::size_t runs = gen() % 6;
    for (std::size_t i = 0; i < runs; ++i) text.append(1 + gen() % 30, alphabet[gen() % alphabet.size()]);
    return text;
}

// The loop is the same for every property, so write it once. Libraries such as
// RapidCheck do more: they also make a failing input smaller, until only the
// interesting part is left.
void for_random_texts(auto property) {
    std::mt19937 gen(2024);
    for (int i = 0; i < 300; ++i) {
        const std::string text = random_text(gen);
        CAPTURE(text);
        property(text);
    }
}
}  // namespace

TEST_CASE("decoding gives the text back") {
    // REQUIRE, because one failure is enough. Nobody wants to read 300.
    for_random_texts([](const std::string& text) { REQUIRE(decode(encode(text)) == text); });
}

TEST_CASE("every count is a digit from 1 to 9") {
    // This catches what the round trip can't: with a limit of 10, encode writes ':'
    // (the character after '9'), and decode happily reads it as ten.
    for_random_texts([](const std::string& text) {
        const std::string code = encode(text);
        CAPTURE(code);
        REQUIRE(code.size() % 2 == 0);
        for (std::size_t i = 0; i < code.size(); i += 2) {
            REQUIRE(code[i] >= '1');
            REQUIRE(code[i] <= '9');
        }
    });
}

TEST_CASE("the code is as short as possible") {
    // Two pairs with the same character may only follow each other when the first
    // one is full. That is what "shortest" means, said in a way that can be checked.
    for_random_texts([](const std::string& text) {
        const std::string code = encode(text);
        CAPTURE(code);
        for (std::size_t i = 2; i + 1 < code.size(); i += 2)
            if (code[i + 1] == code[i - 1]) REQUIRE(code[i - 2] == '9');
    });
}

TEST_CASE("the example from the documentation") {
    // Properties and examples are friends. An example shows the format at a glance.
    CHECK(encode("aaab") == "3a1b");
    CHECK(encode("xxxxxxxxxxxx") == "9x3x");
    CHECK(encode("") == "");
}
