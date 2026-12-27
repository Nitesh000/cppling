#include "use_generator.hpp"

#include <doctest/doctest.h>

#include <memory>
#include <sstream>
#include <string>
#include <utility>

namespace {

// The first values as text, such as "1 2 3". Stops after `limit` values.
std::string text(Generator<long> g, int limit = 50) {
    std::ostringstream out;
    for (long x : g) {
        out << (out.tellp() > 0 ? " " : "") << x;
        if (--limit == 0) break;
    }
    return out.str();
}

// 1, 2 ... last. Counts how often it was asked.
Generator<long> count_to(long last, int& asked) {
    for (long n = 1; n <= last; ++n) {
        ++asked;
        co_yield n;
    }
}

std::unique_ptr<Tree> node(long v, std::unique_ptr<Tree> l = nullptr, std::unique_ptr<Tree> r = nullptr) {
    return std::make_unique<Tree>(Tree{v, std::move(l), std::move(r)});
}

}  // namespace

TEST_CASE("fibonacci") {
    CHECK(text(fibonacci(), 10) == "0 1 1 2 3 5 8 13 21 34");
    CHECK(text(fibonacci(), 1) == "0");
    long last = 0;
    int n = 0;
    for (long x : fibonacci()) {
        last = x;
        if (++n == 80) break;
    }
    CHECK(last == 14472334024676221);
}

TEST_CASE("filter") {
    int asked = 0;
    CHECK(text(filter(count_to(10, asked), [](long n) { return n % 3 == 0; })) == "3 6 9");
    CHECK(text(filter(count_to(10, asked), [](long) { return false; })) == "");
    CHECK_MESSAGE(text(filter(fibonacci(), [](long n) { return n % 2 == 0; }), 5) == "0 2 8 34 144", "an endless source");
}

TEST_CASE("take") {
    int asked = 0;
    CHECK(text(take(count_to(100, asked), 3)) == "1 2 3");
    CHECK_MESSAGE(asked == 3, "for 3 numbers, take should ask the source exactly 3 times");
    asked = 0;
    CHECK(text(take(count_to(2, asked), 5)) == "1 2");
    asked = 0;
    CHECK(text(take(count_to(5, asked), 0)) == "");
    CHECK_MESSAGE(asked == 0, "for no numbers, don't ask at all");
}

TEST_CASE("generators plugged together") {
    CHECK(text(take(filter(fibonacci(), [](long n) { return n % 5 == 0; }), 4)) == "0 5 55 610");
}

TEST_CASE("a tree in order") {
    auto tree = node(50, node(20, node(10), node(30)), node(70, nullptr, node(80, node(75))));
    CHECK(text(in_order(tree.get())) == "10 20 30 50 70 75 80");
    CHECK(text(in_order(nullptr)) == "");
    CHECK(text(take(in_order(tree.get()), 2)) == "10 20");
}
