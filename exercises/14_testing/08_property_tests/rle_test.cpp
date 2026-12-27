// property_tests: Tests that invent their own examples
//
// With examples you find the bugs you thought of. For the others there is another
// way. Describe a *property*, something that is true for every input, and let the
// computer try hundreds of random inputs. You don't know the expected result of a
// random input, but you still know a lot about it:
//
//     sort      the result is ordered; it has the same elements; sorting twice = once
//     encode    decode(encode(x)) == x           the "round trip", the best of all
//     search    the fast version finds the same as a simple, slow one
//
// Three practical rules:
//
//   1. Use a fixed seed. A failure that you can't repeat is worth little.
//   2. Show the input that failed: CAPTURE(text).
//   3. Random isn't automatically interesting. In random text of all letters, two
//      equal neighbours are rare, and ten nearly impossible. Use a tiny alphabet, and
//      build the difficult situations on purpose.
//
// A round trip alone can be fooled. If encode and decode are wrong in the same way,
// the text still comes back. So also check what the encoded text looks like.
//
// YOUR TASK: improve random_text so that long runs appear, and add properties for
// everything that rle.hpp promises about encode, until all planted bugs are caught.
//
// Check it:  ./cppling check property_tests
// Stuck?     ./cppling hint property_tests

#include "rle.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <random>
#include <string>

namespace {
std::string random_text(std::mt19937& gen) {
    // TODO: what does this text look like? Print a few.
    std::string text;
    const std::size_t length = gen() % 10;
    for (std::size_t i = 0; i < length; ++i) text += static_cast<char>('a' + gen() % 26);
    return text;
}
}  // namespace

TEST_CASE("decoding gives the text back") {
    std::mt19937 gen(2024);
    for (int i = 0; i < 300; ++i) {
        const std::string text = random_text(gen);
        CAPTURE(text);
        REQUIRE(decode(encode(text)) == text);
    }
}

// TODO: more properties
