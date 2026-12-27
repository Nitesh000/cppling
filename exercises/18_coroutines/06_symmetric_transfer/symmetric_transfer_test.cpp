#include "symmetric_transfer.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>

namespace {

// Roughly where the top of the stack is at the moment.
[[gnu::noinline]] std::uintptr_t stack_position() { return reinterpret_cast<std::uintptr_t>(__builtin_frame_address(0)); }

Task leaf(std::uintptr_t& position) {
    position = stack_position();
    co_return;
}

Task loop(int rounds, std::uintptr_t& first, std::uintptr_t& last, int& finished) {
    for (int i = 0; i < rounds; ++i) {
        co_await leaf(i == 0 ? first : last);
        ++finished;
    }
}

std::size_t distance(std::uintptr_t a, std::uintptr_t b) { return a > b ? a - b : b - a; }

Task append(std::string& log, char c) {
    log += c;
    co_return;
}

Task outer(std::string& log) {
    log += '(';
    co_await append(log, 'a');
    co_await append(log, 'b');
    log += ')';
}

}  // namespace

TEST_CASE("tasks run in the right order") {
    std::string log;
    auto t = outer(log);
    t.start();
    log += '.';
    CHECK(log == "(ab).");
    CHECK(t.done());
}

TEST_CASE("the stack doesn't grow with the number of rounds") {
    std::uintptr_t first = 0, last = 0;
    int finished = 0;
    auto small = loop(1000, first, last, finished);
    small.start();
    REQUIRE(small.done());
    CHECK(finished == 1000);
    const auto bytes = distance(first, last);
    CAPTURE(bytes);
    REQUIRE_MESSAGE(bytes < 1000, "after 1000 rounds the stack is that many bytes deeper than in the first one");

    // Safe now.
    finished = 0;
    auto big = loop(1'000'000, first, last, finished);
    big.start();
    CHECK(big.done());
    CHECK(finished == 1'000'000);
}
