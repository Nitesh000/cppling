#include "memory_order_quiz.hpp"

#include <doctest/doctest.h>

#include <atomic>
#include <thread>

#include "litmus.hpp"

namespace {

constexpr auto relaxed = std::memory_order_relaxed;
constexpr auto acquire = std::memory_order_acquire;
constexpr auto release = std::memory_order_release;
constexpr auto seq_cst = std::memory_order_seq_cst;

bool right(Answer a, bool possible) { return a == (possible ? Answer::Possible : Answer::Impossible); }

// Sees the flag, but not the data.
bool parcel(std::memory_order a, std::memory_order b, std::memory_order c) {
    enum { data, ready };
    return possible({store_1(data, a), store_1(ready, b)}, {load_to(0, ready, c), load_to(1, data, relaxed)}, {1, 0});
}

// Neither thread sees the store of the other.
bool crossed(std::memory_order s, std::memory_order l) {
    enum { x, y };
    return possible({store_1(x, s), load_to(0, y, l)}, {store_1(y, s), load_to(1, x, l)}, {0, 0});
}

}  // namespace

TEST_CASE("questions 1 to 3: a parcel and a flag") {
    CHECK_MESSAGE(right(question_1, parcel(relaxed, relaxed, relaxed)), "question 1: does anything keep the two stores in order?");
    CHECK_MESSAGE(right(question_2, parcel(relaxed, release, acquire)), "question 2: what does a release store promise to an acquire load that sees it?");
    CHECK_MESSAGE(right(question_3, parcel(relaxed, release, relaxed)), "question 3: may the reader load `data` before `ready`?");
}

TEST_CASE("questions 4 to 6: crossed stores and loads") {
    CHECK_MESSAGE(right(question_4, crossed(relaxed, relaxed)), "question 4: may a load overtake an earlier store to another variable?");
    CHECK_MESSAGE(right(question_5, crossed(release, acquire)),
                  "question 5: release looks at what comes before the store, acquire at what comes after the load. And here?");
    CHECK_MESSAGE(right(question_6, crossed(seq_cst, seq_cst)), "question 6: imagine all four operations in one common order. Which load comes last?");
}

TEST_CASE("question 7: relaxed counting") {
    std::atomic<int> n = 0;
    {
        auto count = [&] {
            for (int i = 0; i < 1000; ++i) n.fetch_add(1, std::memory_order_relaxed);
        };
        std::jthread a(count), b(count);
    }
    const bool ok = question_7 == n;
    CHECK_MESSAGE(ok, "question 7: wrong. Is a relaxed fetch_add still indivisible?");
}

TEST_CASE("question 8: compare_exchange") {
    std::atomic<int> v = 5;
    int expected = 4;
    bool exchanged = v.compare_exchange_strong(expected, 9);
    int answer = v * 10 + expected + (exchanged ? 100 : 0);
    const bool ok = question_8 == answer;
    CHECK_MESSAGE(ok, "question 8: wrong. What is in `expected` after a compare_exchange that failed?");
}
