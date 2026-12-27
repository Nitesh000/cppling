#include "order_pool.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <deque>
#include <new>
#include <optional>
#include <random>
#include <utility>
#include <vector>

namespace {
int allocations = 0;
}
void* operator new(std::size_t n) {
    ++allocations;
    if (void* p = std::malloc(n ? n : 1)) return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }

namespace {
std::uint64_t next_id(OrderQueue& q) {
    const auto order = q.pop();
    return order ? order->id : 0;
}
Handle add(OrderQueue& q, std::uint64_t id) {
    const auto h = q.push({id, 1});
    REQUIRE_MESSAGE(h.has_value(), "there is room for order ", id);
    return *h;
}
}  // namespace

TEST_CASE("orders come out in the order they came in") {
    OrderQueue q(4);
    CHECK_FALSE(q.pop().has_value());
    add(q, 1);
    add(q, 2);
    CHECK(q.size() == 2);
    const auto first = q.pop();
    REQUIRE(first.has_value());
    CHECK((*first == Order{1, 1}));
    CHECK(next_id(q) == 2);
    CHECK_FALSE(q.pop().has_value());
}

TEST_CASE("a full queue refuses until there is room again") {
    OrderQueue q(2);
    add(q, 1);
    add(q, 2);
    CHECK_FALSE(q.push({3, 1}).has_value());
    CHECK(next_id(q) == 1);
    add(q, 4);
    CHECK_FALSE(q.push({5, 1}).has_value());
    CHECK(next_id(q) == 2);
    CHECK(next_id(q) == 4);
    OrderQueue nothing(0);
    CHECK_FALSE(nothing.push({1, 1}).has_value());
}

TEST_CASE("orders can be cancelled at the front, in the middle and at the end") {
    OrderQueue q(8);
    std::vector<Handle> h;
    for (std::uint64_t id = 1; id <= 5; ++id) h.push_back(add(q, id));
    CHECK(q.cancel(h[2]));
    CHECK(q.cancel(h[0]));
    CHECK(q.cancel(h[4]));
    CHECK(q.size() == 2);
    add(q, 6);
    CHECK(next_id(q) == 2);
    CHECK(next_id(q) == 4);
    CHECK(next_id(q) == 6);
    CHECK(next_id(q) == 0);
}

TEST_CASE("cancelling the only order leaves a working queue") {
    OrderQueue q(1);
    for (std::uint64_t id = 1; id < 5; ++id) {
        CHECK(q.cancel(add(q, id)));
        CHECK(q.size() == 0);
    }
    add(q, 9);
    CHECK(next_id(q) == 9);
}

TEST_CASE("an old handle never hits somebody else's order") {
    OrderQueue q(1);
    const Handle old = add(q, 1);
    CHECK(next_id(q) == 1);
    CHECK_FALSE_MESSAGE(q.cancel(old), "order 1 is gone");
    const Handle fresh = add(q, 2);
    CHECK_FALSE_MESSAGE(q.cancel(old), "this handle belongs to order 1, not to order 2");
    CHECK(q.size() == 1);
    CHECK(q.cancel(fresh));
    CHECK_FALSE(q.cancel(fresh));
    CHECK_FALSE(q.cancel(Handle{12'345, 0}));
}

TEST_CASE("a long random day gives the same result as a simple model") {
    std::mt19937 rng(3);
    OrderQueue q(50);
    std::deque<std::uint64_t> model;
    std::vector<std::pair<std::uint64_t, Handle>> handles;
    for (std::uint64_t id = 1; id <= 20'000; ++id) {
        const auto action = rng() % 5;
        if (action < 3) {
            const auto h = q.push({id, 1});
            REQUIRE(h.has_value() == (model.size() < 50));
            if (h) {
                model.push_back(id);
                handles.emplace_back(id, *h);
            }
        } else if (action == 3) {
            const std::uint64_t expected = model.empty() ? 0 : model.front();
            if (!model.empty()) model.pop_front();
            REQUIRE(next_id(q) == expected);
        } else if (!handles.empty()) {
            const auto [victim, handle] = handles[handles.size() - 1 - rng() % std::min<std::size_t>(handles.size(), 80)];
            const auto it = std::find(model.begin(), model.end(), victim);
            REQUIRE(q.cancel(handle) == (it != model.end()));
            if (it != model.end()) model.erase(it);
        }
        REQUIRE(q.size() == model.size());
    }
}

TEST_CASE("after the constructor no memory is allocated") {
    OrderQueue q(100);
    const int before = allocations;
    for (std::uint64_t round = 0; round < 100; ++round) {
        const auto a = q.push({1, 1});
        q.push({2, 1});
        q.push({3, 1});
        if (a) q.cancel(*a);
        q.pop();
    }
    const int used = allocations - before;
    CHECK(q.size() == 100);
    CHECK_MESSAGE(used == 0, "the hot path allocated memory ", used, " times");
}
