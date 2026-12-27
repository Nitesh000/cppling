// varint_tests: Tests for a wire format
//
// Most numbers are small, so many formats store them in fewer bytes. varint.hpp
// has such an encoding. Open it and read how it works.
//
// Encoders and decoders look easy to test: encode, decode, compare. That is a
// "round trip". It is a good test, but it has a blind spot: if both sides have
// the same mistake, the round trip still works, and only OTHER programs can't
// read your data. So professionals combine three things:
//
//     round trips     for many values, above all around the borders
//     known bytes     CHECK(encode_varint(5) == "\x05");
//     bad input       data that is cut off, or too long, or random
//
// YOUR TASK: write tests for `encode_varint` and `decode_varint`. They must pass
// for the real code. Then the checker plants a bug in varint.hpp, one after the
// other, and your tests must notice every one of them. Don't change varint.hpp.
//
// Check it:  ./cppling check varint_tests
// Stuck?     ./cppling hint varint_tests

#include "varint.hpp"

#include <doctest/doctest.h>

#include <cstdint>
#include <limits>
#include <string>

TEST_CASE("a small number fits into one byte") {
    CHECK(encode_varint(5) == "\x05");
}

// TODO: more tests
