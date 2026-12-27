#include "false_sharing.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <thread>
#include <vector>

namespace {
std::uintptr_t line(const void* p) { return reinterpret_cast<std::uintptr_t>(p) / 64; }
}  // namespace

TEST_CASE("the counter adds up the work of all threads") {
    ShardedCounter counter(4);
    CHECK(counter.total() == 0);
    {
        std::vector<std::jthread> threads;
        for (std::size_t t = 0; t < 4; ++t)
            threads.emplace_back([&counter, t] {
                for (int i = 0; i < 5000; ++i) counter.add(t, long(t));
            });
    }
    CHECK(counter.total() == 5000 * (0 + 1 + 2 + 3));
}

TEST_CASE("the total can be read while threads are counting") {
    ShardedCounter counter(2);
    std::jthread worker([&] {
        for (int i = 0; i < 1000; ++i) counter.add(1, 1);
    });
    long last = 0;
    for (int i = 0; i < 100; ++i) {
        const long now = counter.total();
        CHECK(now >= last);
        last = now;
    }
    worker.join();
    CHECK(counter.total() == 1000);
}

TEST_CASE("every shard has a cache line of its own") {
    for (std::size_t n : {2, 3, 7, 16}) {
        const ShardedCounter counter(n);
        for (std::size_t i = 1; i < n; ++i) {
            CAPTURE(n);
            CAPTURE(i);
            CHECK_MESSAGE(line(counter.address(i)) != line(counter.address(i - 1)), "this shard and the one before it are in the same line");
        }
    }
}

TEST_CASE("producer and consumer stay out of each other's lines") {
    const auto q = std::make_unique<QueueState>();
    CHECK_MESSAGE(line(&q->tail) != line(&q->head), "both threads write to this line");
    CHECK_MESSAGE(line(&q->tail) != line(&q->cached_tail), "the producer writes tail, the consumer writes cached_tail");
    CHECK_MESSAGE(line(&q->head) != line(&q->cached_head), "the consumer writes head, the producer writes cached_head");
    CHECK_MESSAGE(line(&q->cached_head) != line(&q->cached_tail), "both threads write to this line");
}

TEST_CASE("what belongs to one thread stays together") {
    const auto q = std::make_unique<QueueState>();
    CHECK_MESSAGE(line(&q->tail) == line(&q->cached_head), "the producer uses both, so one line should bring both");
    CHECK_MESSAGE(line(&q->head) == line(&q->cached_tail), "the consumer uses both, so one line should bring both");
    CHECK_MESSAGE(sizeof(QueueState) == 128, "two lines are enough");
}

TEST_CASE("two queues in an array don't disturb each other either") {
    const std::vector<QueueState> queues(3);
    CHECK(line(&queues[0]) + 2 == line(&queues[1]));
    CHECK(line(&queues[0].head) != line(&queues[1].tail));
}
