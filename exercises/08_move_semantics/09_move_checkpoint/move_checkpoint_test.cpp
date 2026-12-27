#include "move_checkpoint.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <optional>
#include <type_traits>
#include <utility>

namespace {
Frame numbered(int n, std::size_t size = 4) {
    Frame f(size);
    f[0] = n;
    return f;
}
}  // namespace

TEST_CASE("part 1: a frame can be moved but not copied") {
    CHECK_FALSE_MESSAGE(std::is_copy_constructible_v<Frame>, "copies should only be possible with clone()");
    CHECK_FALSE(std::is_copy_assignable_v<Frame>);
    CHECK(std::is_nothrow_move_constructible_v<Frame>);
    CHECK(std::is_nothrow_move_assignable_v<Frame>);
}

TEST_CASE("part 1: a moved-from frame is empty") {
    Frame a = numbered(7);
    const int* pixels = a.data();
    Frame b = std::move(a);
    CHECK(b.data() == pixels);
    CHECK(b.size() == 4);
    CHECK_MESSAGE(a.size() == 0, "a says it has pixels, but they are gone: reading them would crash");
    CHECK(a.data() == nullptr);

    Frame c(2);
    c = std::move(b);
    CHECK(c.data() == pixels);
    CHECK(c.size() == 4);
    CHECK_MESSAGE(b.size() == 0, "move assignment must empty the source as well");
    b = numbered(3, 9);
    CHECK_MESSAGE(b.size() == 9, "a moved-from frame can get a new value");
}

TEST_CASE("part 1: clone makes an independent copy") {
    const Frame a = numbered(7);
    Frame b = a.clone();
    REQUIRE(b.size() == 4);
    CHECK(b[0] == 7);
    b[0] = 8;
    CHECK(a[0] == 7);
}

TEST_CASE("part 2: a pipeline without stages returns the frame") {
    const Pipeline p;
    Frame f = p.run(numbered(5));
    REQUIRE(f.size() == 4);
    CHECK(f[0] == 5);
}

TEST_CASE("part 2: the stages run in order, without allocations") {
    Pipeline p;
    p.add([](Frame f) {
        f[0] += 1;
        return f;
    });
    p.add([](Frame f) {
        f[0] *= 10;
        return f;
    });
    Frame in = numbered(4);
    const int* pixels = in.data();
    Frame::allocations = 0;
    Frame out = p.run(std::move(in));
    CHECK_MESSAGE(out[0] == 50, "first add 1, then multiply by 10");
    CHECK_MESSAGE(out.data() == pixels, "it should be the same block of memory from the start to the end");
    CHECK(Frame::allocations == 0);
    CHECK_MESSAGE(p.run(numbered(0))[0] == 10, "a pipeline can be used many times");
}

TEST_CASE("part 2: a stage may return a different frame") {
    Pipeline p;
    p.add([](Frame f) { return numbered(f[0], f.size() / 2); });
    p.add([](Frame f) {
        f[1] = static_cast<int>(f.size());
        return f;
    });
    Frame out = p.run(numbered(6, 8));
    CHECK(out.size() == 4);
    CHECK(out[0] == 6);
    CHECK(out[1] == 4);
}

TEST_CASE("part 3: the pool reuses frames") {
    FramePool pool;
    Frame::allocations = 0;
    Frame a = pool.acquire(100);
    CHECK(Frame::allocations == 1);
    CHECK(a.size() == 100);
    const int* pixels = a.data();
    a[99] = 1;
    pool.recycle(std::move(a));
    Frame b = pool.acquire(100);
    CHECK_MESSAGE(Frame::allocations == 1, "a frame of this size was waiting in the pool");
    CHECK(b.data() == pixels);
    CHECK(b.size() == 100);
    CHECK_MESSAGE(b[99] == 0, "a recycled frame still shows the old picture");
    Frame c = pool.acquire(100);
    CHECK_MESSAGE(Frame::allocations == 2, "one frame can't be given to two people");
    CHECK(c.data() != b.data());
}

TEST_CASE("part 3: only a frame of the same size is reused") {
    FramePool pool;
    pool.recycle(Frame(10));
    pool.recycle(Frame(20));
    pool.recycle(Frame(30));
    Frame::allocations = 0;
    CHECK(pool.acquire(15).size() == 15);
    CHECK(Frame::allocations == 1);
    CHECK(pool.acquire(20).size() == 20);
    CHECK_MESSAGE(Frame::allocations == 1, "the frame of size 20 was in the pool, between two others");
    CHECK(pool.acquire(30).size() == 30);
    CHECK(pool.acquire(10).size() == 10);
    CHECK(Frame::allocations == 1);
}

TEST_CASE("part 3: empty frames are not worth keeping") {
    FramePool pool;
    Frame a(3);
    Frame b = std::move(a);
    pool.recycle(std::move(a));
    pool.recycle(std::move(b));
    Frame::allocations = 0;
    Frame c = pool.acquire(3);
    CHECK(c.size() == 3);
    CHECK(c[2] == 0);
    CHECK(Frame::allocations == 0);
    Frame none = pool.acquire(0);
    CHECK_MESSAGE(Frame::allocations == 1, "the moved-from frame should have been ignored by recycle");
    CHECK(none.size() == 0);
}

TEST_CASE("part 4: first in, first out") {
    FrameQueue q(3);
    CHECK_FALSE(q.pop().has_value());
    CHECK_FALSE(q.push(numbered(1)).has_value());
    CHECK_FALSE(q.push(numbered(2)).has_value());
    CHECK(q.size() == 2);
    auto a = q.pop();
    REQUIRE(a.has_value());
    CHECK((*a)[0] == 1);
    auto b = q.pop();
    REQUIRE(b.has_value());
    CHECK((*b)[0] == 2);
    CHECK(q.size() == 0);
    CHECK_FALSE(q.pop().has_value());
}

TEST_CASE("part 4: a full queue gives the oldest frame back") {
    FrameQueue q(2);
    q.push(numbered(1));
    q.push(numbered(2));
    auto dropped = q.push(numbered(3));
    REQUIRE_MESSAGE(dropped.has_value(), "the queue is full, so somebody has to go");
    CHECK((*dropped)[0] == 1);
    CHECK(q.size() == 2);
    auto next = q.pop();
    REQUIRE(next.has_value());
    CHECK((*next)[0] == 2);
}

TEST_CASE("all together: a long video needs only a handful of frames") {
    FramePool pool;
    Pipeline p;
    p.add([](Frame f) {
        f[1] = f[0] * 2;
        return f;
    });
    FrameQueue q(3);
    Frame::allocations = 0;
    for (int i = 0; i < 1000; ++i) {
        Frame f = pool.acquire(64);
        f[0] = i;
        if (auto old = q.push(p.run(std::move(f)))) pool.recycle(std::move(*old));
    }
    CHECK_MESSAGE(Frame::allocations == 4, "three in the queue and one in work, used again and again");
    auto f = q.pop();
    REQUIRE(f.has_value());
    CHECK((*f)[0] == 997);
    CHECK((*f)[1] == 1994);
}
