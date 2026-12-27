#include "logical_clocks.hpp"

#include <doctest/doctest.h>

#include <ostream>

std::ostream& operator<<(std::ostream& out, Order o) {
    switch (o) {
        case Order::equal: return out << "equal";
        case Order::before: return out << "before";
        case Order::after: return out << "after";
        case Order::concurrent: return out << "concurrent";
    }
    return out;
}

TEST_CASE("a Lamport clock counts local events") {
    LamportClock clock;
    CHECK(clock.time() == 0);
    CHECK(clock.tick() == 1);
    CHECK(clock.tick() == 2);
    CHECK(clock.time() == 2);
}

TEST_CASE("receiving a message moves a slow Lamport clock forward") {
    LamportClock a, b;
    a.tick();
    a.tick();
    const auto sent = a.tick();
    CHECK_MESSAGE(b.receive(sent) == 4, "the message was sent at time 3, so its arrival must be later than that");
    CHECK(b.time() == 4);
}

TEST_CASE("receiving an old message never moves a Lamport clock backwards") {
    LamportClock clock;
    for (int i = 0; i < 10; ++i) clock.tick();
    CHECK_MESSAGE(clock.receive(2) == 11, "the arrival is one more event on this computer");
    CHECK_MESSAGE(clock.receive(11) == 12, "the message has the same time as the clock");
}

TEST_CASE("a vector clock counts per computer") {
    VectorClock clock;
    clock.tick("a");
    clock.tick("a");
    clock.tick("b");
    CHECK(clock.get("a") == 2);
    CHECK(clock.get("b") == 1);
    CHECK(clock.get("nobody") == 0);
}

TEST_CASE("merging keeps the larger counter of each computer") {
    VectorClock x({{"a", 3}, {"b", 1}});
    x.merge(VectorClock({{"a", 2}, {"b", 5}, {"c", 1}}));
    CHECK(x.get("a") == 3);
    CHECK(x.get("b") == 5);
    CHECK(x.get("c") == 1);
}

TEST_CASE("comparing finds the order of cause and effect") {
    const VectorClock x({{"a", 2}, {"b", 1}});
    const VectorClock y({{"a", 2}, {"b", 3}});
    CHECK(compare(x, y) == Order::before);
    CHECK(compare(y, x) == Order::after);
    CHECK(compare(x, x) == Order::equal);
}

TEST_CASE("comparing finds events that knew nothing of each other") {
    const VectorClock x({{"a", 2}, {"b", 1}});
    const VectorClock y({{"a", 1}, {"b", 2}});
    CHECK(compare(x, y) == Order::concurrent);
    CHECK(compare(y, x) == Order::concurrent);
    CHECK_MESSAGE(compare(VectorClock({{"a", 1}}), VectorClock({{"b", 1}})) == Order::concurrent, "each side has a computer that the other never heard of");
}

TEST_CASE("a missing counter is the same as zero") {
    const VectorClock x({{"a", 1}});
    CHECK(compare(x, VectorClock({{"a", 1}, {"b", 0}})) == Order::equal);
    CHECK(compare(VectorClock({{"a", 1}, {"b", 0}}), x) == Order::equal);
    CHECK(compare(VectorClock(), x) == Order::before);
    CHECK_MESSAGE(compare(VectorClock({{"a", 1}, {"z", 1}}), x) == Order::after, "only the left side knows z");
    CHECK_MESSAGE(compare(x, VectorClock({{"a", 1}, {"z", 1}})) == Order::before, "only the right side knows z");
}

TEST_CASE("two edits of the same document are a conflict until somebody merges them") {
    VectorClock original;
    original.tick("server");
    VectorClock on_phone = original, on_laptop = original;
    on_phone.tick("phone");
    on_laptop.tick("laptop");
    CHECK(compare(original, on_phone) == Order::before);
    CHECK(compare(on_phone, on_laptop) == Order::concurrent);
    VectorClock resolved = on_phone;
    resolved.merge(on_laptop);
    resolved.tick("laptop");
    CHECK(compare(on_phone, resolved) == Order::before);
    CHECK(compare(on_laptop, resolved) == Order::before);
}
