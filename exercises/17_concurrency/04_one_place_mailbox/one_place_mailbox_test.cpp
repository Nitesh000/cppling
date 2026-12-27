#include "one_place_mailbox.hpp"

#include <doctest/doctest.h>

#include <chrono>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "watchdog.hpp"

using namespace std::chrono_literals;

TEST_CASE("a letter that is already there") {
    Watchdog dog("take() with a letter in the box");
    Mailbox<std::string> box;
    box.put("hello");
    CHECK(box.take() == "hello");
    box.put("again");
    CHECK_MESSAGE(box.take() == "again", "after take() the box is empty and has room for the next letter");
}

TEST_CASE("take waits for the letter") {
    Watchdog dog("take(), while another thread puts a letter in");
    Mailbox<int> box;
    int got = 0;
    {
        std::jthread reader([&] { got = box.take(); });
        box.put(42);
    }
    CHECK(got == 42);
}

TEST_CASE("take_for gives up") {
    Watchdog dog("take_for() on an empty box");
    Mailbox<int> box;
    CHECK(box.take_for(20ms) == std::nullopt);
    box.put(1);
    CHECK_MESSAGE(box.take_for(20ms) == 1, "there was a letter");
    CHECK_MESSAGE(box.take_for(0ms) == std::nullopt, "the letter was taken already");
}

TEST_CASE("take_for returns as soon as there is a letter") {
    Watchdog dog("take_for(1h), while another thread puts a letter in");
    Mailbox<int> box;
    std::optional<int> got;
    {
        std::jthread reader([&] { got = box.take_for(1h); });
        box.put(7);
    }
    CHECK(got == 7);
}

TEST_CASE("put waits until there is room, so no letter is overwritten") {
    Watchdog dog("1000 letters from one thread to another");
    Mailbox<int> box;
    std::vector<int> got;
    {
        std::jthread writer([&] {
            for (int i = 0; i < 1000; ++i) box.put(i);
        });
        for (int i = 0; i < 1000; ++i) got.push_back(box.take());
    }
    int wrong = 0;
    for (int i = 0; i < 1000; ++i) wrong += got[i] != i;
    CHECK_MESSAGE(wrong == 0, "letters are missing, doubled or in the wrong order");
}

TEST_CASE("letters that can't be copied") {
    Mailbox<std::unique_ptr<int>> box;
    box.put(std::make_unique<int>(5));
    auto p = box.take();
    REQUIRE(p != nullptr);
    CHECK(*p == 5);
}

TEST_CASE("many writers and many readers") {
    Watchdog dog("3 threads put and 3 threads take. Was the right one woken up?");
    Mailbox<int> box;
    std::vector<long> sums(3);
    {
        std::vector<std::jthread> threads;
        for (int t = 0; t < 3; ++t) {
            threads.emplace_back([&] {
                for (int i = 1; i <= 1000; ++i) box.put(i);
            });
            threads.emplace_back([&, t] {
                for (int i = 1; i <= 1000; ++i) sums[t] += box.take();
            });
        }
    }
    CHECK(sums[0] + sums[1] + sums[2] == 3 * 500'500L);
}
