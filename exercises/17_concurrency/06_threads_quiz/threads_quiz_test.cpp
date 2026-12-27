#include "threads_quiz.hpp"

#include <doctest/doctest.h>

#include <atomic>
#include <functional>
#include <future>
#include <mutex>
#include <thread>

TEST_CASE("question 1: arguments of a thread") {
    int n = 1;
    auto add = [](int x) { x += 10; };
    { std::jthread t(add, n); }
    const bool right = question_1 == n;
    CHECK_MESSAGE(right, "question 1: wrong. Whose x does the thread change?");
}

TEST_CASE("question 2: std::ref") {
    int n = 1;
    auto add = [](int& x) { x += 10; };
    { std::jthread t(add, std::ref(n)); }
    const bool right = question_2 == n;
    CHECK_MESSAGE(right, "question 2: wrong. What does std::ref change, and when is the thread finished?");
}

TEST_CASE("question 3: launch policies") {
    std::atomic<int> calls = 0;
    {
        auto a = std::async(std::launch::deferred, [&] { ++calls; });
        auto b = std::async(std::launch::deferred, [&] { ++calls; });
        auto c = std::async(std::launch::async, [&] { ++calls; });
        b.get();
    }
    const bool right = question_3 == calls.load();
    CHECK_MESSAGE(right, "question 3: wrong. When does deferred work run? And what does the destructor of c do?");
}

TEST_CASE("question 4: exceptions") {
    int answer = 0;
    auto f = std::async(std::launch::async, []() -> int { throw 5; });
    answer += 1;
    try {
        answer += f.get();
        answer += 10;
    } catch (int n) {
        answer += n * 100;
    }
    const bool right = question_4 == answer;
    CHECK_MESSAGE(right, "question 4: wrong. Which line throws, and which lines are skipped?");
}

TEST_CASE("question 5: get") {
    std::promise<int> p;
    auto f = p.get_future();
    p.set_value(3);
    int answer = f.get();
    if (f.valid()) answer += 10;
    const bool right = question_5 == answer;
    CHECK_MESSAGE(right, "question 5: wrong. How often can you call get() on a std::future?");
}

TEST_CASE("question 6: try_to_lock") {
    std::mutex m;
    int answer = 0;
    {
        std::unique_lock first(m);
        std::jthread t([&] {
            std::unique_lock second(m, std::try_to_lock);
            if (second.owns_lock())
                answer += 1;
            else
                answer += 2;
        });
        t.join();
        first.unlock();
        std::unique_lock third(m, std::try_to_lock);
        if (third.owns_lock()) answer += 10;
    }
    const bool right = question_6 == answer;
    CHECK_MESSAGE(right, "question 6: wrong. Who holds the mutex at each of the two attempts?");
}
