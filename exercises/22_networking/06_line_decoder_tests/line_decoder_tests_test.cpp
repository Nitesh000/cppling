// line_decoder_tests: Test the line cutter
//
// Code that takes a stream apart is a favourite home of bugs: they show up only when
// the network cuts the bytes at an unlucky place. The good news: such code needs no
// socket. It gets bytes and returns lines, so you can try every unlucky cut in a
// test, in microseconds. Professionals keep protocol code free of input and output
// for exactly this reason ("sans I/O").
//
// This time you write the tests. `cppling` runs them on the correct code, where they
// must pass, and then on several versions with a planted bug. Your tests must catch
// every one of them.
//
//     Lines got = decoder.feed("one\ntwo\n");
//     CHECK(got == Lines{"one", "two"});
//     CHECK_THROWS_AS(decoder.feed("..."), std::length_error);
//
// YOUR TASK: read the comment in line_decoder.hpp, sentence by sentence, and write a
// check for each promise.
//
// Check it:  ./cppling check line_decoder_tests
// Stuck?     ./cppling hint line_decoder_tests
#include <doctest/doctest.h>

#include <stdexcept>
#include <string>
#include <vector>

#include "line_decoder.hpp"

using Lines = std::vector<std::string>;

TEST_CASE("one complete line") {
    LineDecoder decoder(100);
    CHECK(decoder.feed("hello\n") == Lines{"hello"});
}

// TODO: more tests
