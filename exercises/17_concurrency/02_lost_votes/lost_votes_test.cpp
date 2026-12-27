#include "lost_votes.hpp"

#include <doctest/doctest.h>

#include <atomic>
#include <functional>
#include <latch>
#include <string>
#include <thread>
#include <vector>

namespace {
// Runs f(0) ... f(n-1) in n threads that start together.
void together(int n, const std::function<void(int)>& f) {
    std::latch start(n);
    std::vector<std::jthread> threads;
    for (int i = 0; i < n; ++i)
        threads.emplace_back([&, i] {
            start.arrive_and_wait();
            f(i);
        });
}
}  // namespace

TEST_CASE("no vote gets lost") {
    BallotBox box;
    together(4, [&](int i) {
        for (int n = 0; n < 500; ++n) box.vote(i % 2 ? "Ada" : "Bjarne");
    });
    CHECK_MESSAGE(box.total() == 2000, "4 machines counted 500 votes each");
}

TEST_CASE("the total can be read while people vote") {
    BallotBox box;
    together(4, [&](int i) {
        for (int n = 0; n < 300; ++n) {
            if (i == 0)
                (void)box.total();
            else
                box.vote("candidate " + std::to_string(n % 20));
        }
    });
    CHECK(box.total() == 900);
}

TEST_CASE("results can be examined while people vote") {
    BallotBox box;
    std::atomic<int> seen = 0;
    together(3, [&](int i) {
        for (int n = 0; n < 200; ++n) {
            if (i == 0) {
                const auto& snapshot = box.results();
                for (const auto& [name, votes] : snapshot) seen += votes;
            } else {
                box.vote("candidate " + std::to_string(n % 20));
            }
        }
    });
    CHECK(box.results().size() == 20);
}

TEST_CASE("everybody has one vote, even with 4 machines at the same time") {
    constexpr int voters = 3000;
    BallotBox box;
    std::atomic<int> accepted = 0;
    together(4, [&](int) {
        for (int voter = 0; voter < voters; ++voter)
            if (box.vote_once(voter, "Ada")) ++accepted;
    });
    CHECK_MESSAGE(accepted == voters, "some voter was accepted twice: what can happen between the check and the vote?");
    CHECK(box.total() == voters);
    CHECK(box.has_voted(7));
    CHECK_FALSE(box.has_voted(voters));
}
