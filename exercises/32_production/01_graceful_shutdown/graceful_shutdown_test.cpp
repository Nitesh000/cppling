#include "graceful_shutdown.hpp"

#include <doctest/doctest.h>

#include <atomic>
#include <cstddef>
#include <latch>
#include <mutex>
#include <set>
#include <thread>
#include <vector>

TEST_CASE("jobs run on other threads") {
    std::mutex m;
    std::set<std::thread::id> ids;
    {
        JobServer s(3);
        for (int i = 0; i < 30; ++i)
            CHECK(s.submit([&] { std::scoped_lock l(m); ids.insert(std::this_thread::get_id()); }));
    }
    CHECK_FALSE_MESSAGE(ids.contains(std::this_thread::get_id()), "submit must not run the job itself");
    CHECK(ids.size() >= 1);
    // Without workers in the background, the following tests would wait for ever.
}

TEST_CASE("drain finishes everything that was accepted, then refuses") {
    std::atomic<int> done = 0;
    JobServer s(2);
    for (int i = 0; i < 200; ++i) s.submit([&] { ++done; });
    s.drain();
    CHECK(done == 200);
    CHECK_FALSE(s.submit([&] { ++done; }));
    s.drain();
    CHECK_MESSAGE(done == 200, "a refused job must never run");
}

TEST_CASE("the destructor drains as well") {
    std::atomic<int> done = 0;
    {
        JobServer s(2);
        for (int i = 0; i < 100; ++i) s.submit([&] { ++done; });
    }
    CHECK(done == 100);
}

namespace {
// One worker that is busy with a job until `open` is called.
struct BusyServer {
    std::latch started{1}, release{1};
    std::atomic<int> done = 0;
    JobServer s{1};
    bool background = false;

    BusyServer() {
        const auto me = std::this_thread::get_id();
        s.submit([this, me] {
            if (std::this_thread::get_id() == me) return;  // a wrong submit must not hang the tests
            started.count_down();
            release.wait();
            ++done;
        });
        std::atomic<bool> other = false;
        {
            JobServer probe(1);
            probe.submit([&] { other = std::this_thread::get_id() != me; });
        }
        background = other;
        if (background) started.wait();
    }
    ~BusyServer() { if (!opened) release.count_down(); }
    void open() { opened = true; release.count_down(); }
    bool opened = false;
};
}  // namespace

TEST_CASE("abort drops what hasn't started, but waits for the running job") {
    BusyServer b;
    REQUIRE_MESSAGE(b.background, "jobs need a thread of their own");
    for (int i = 0; i < 4; ++i) b.s.submit([&] { ++b.done; });
    std::atomic<bool> returned = false;
    std::size_t dropped = 0;
    std::thread stopper([&] { dropped = b.s.abort(); returned = true; });
    std::size_t extra = 0;
    while (b.s.submit([&] { ++b.done; })) { ++extra; std::this_thread::yield(); }  // until the shutdown has begun
    CHECK_MESSAGE(!returned, "abort must wait for the job that is running");
    b.open();
    stopper.join();
    CHECK_MESSAGE(b.done == 1, "only the running job was finished");
    CHECK(dropped == 4 + extra);
    CHECK(b.s.abort() == 0);
}

TEST_CASE("abort shortens a drain that is already running") {
    BusyServer b;
    REQUIRE_MESSAGE(b.background, "jobs need a thread of their own");
    // The first queued job lets us stop in the middle of the drain.
    std::latch second(1), go(1);
    b.s.submit([&] { second.count_down(); go.wait(); });
    for (int i = 0; i < 10; ++i) b.s.submit([&] { ++b.done; });
    std::size_t extra = 0;
    std::thread drainer([&] { b.s.drain(); });
    while (b.s.submit([&] { ++b.done; })) { ++extra; std::this_thread::yield(); }
    b.open();
    second.wait();  // the drain is running, 10 jobs are left
    std::size_t dropped = 0;
    std::thread stopper([&] { dropped = b.s.abort(); });
    go.count_down();
    drainer.join();
    stopper.join();
    CHECK_MESSAGE(static_cast<std::size_t>(b.done) + dropped == 11 + extra, "every accepted job was either run or counted as dropped");
}

TEST_CASE("a job may submit another one, and drain waits for it if it was accepted") {
    std::atomic<int> accepted = 0, done = 0;
    for (int round = 0; round < 50; ++round) {
        JobServer s(2);
        for (int i = 0; i < 5; ++i)
            s.submit([&] {
                if (s.submit([&] { ++done; })) ++accepted;
            });
        s.drain();
    }
    CHECK(done == accepted);
}

TEST_CASE("two threads may shut down at the same time") {
    for (int round = 0; round < 50; ++round) {
        std::atomic<int> done = 0;
        JobServer s(3);
        for (int i = 0; i < 20; ++i) s.submit([&] { ++done; });
        std::thread a([&] { s.drain(); CHECK(done == 20); });
        std::thread b([&] { s.drain(); CHECK(done == 20); });
        a.join();
        b.join();
    }
}
