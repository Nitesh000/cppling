#include "job_system.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <ctime>
#include <latch>
#include <functional>
#include <memory>
#include <mutex>
#include <numeric>
#include <set>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "stages.hpp"

namespace {

std::string message(JobSystem& jobs, const JobSystem::Handle& handle) {
    try {
        jobs.wait(handle);
        return "no exception";
    } catch (const std::exception& e) {
        return e.what();
    }
}

}  // namespace

STAGE(1, "a queue with two ends") {
    std::vector<int> n(20);
    std::iota(n.begin(), n.end(), 0);
    auto show = [](int* p) { return p ? *p : -1; };
    StealQueue<int> q(4);
    CHECK(q.pop() == nullptr);
    CHECK(q.steal() == nullptr);
    for (int i = 1; i <= 4; ++i) CHECK(q.push(&n[static_cast<std::size_t>(i)]));
    CHECK_FALSE_MESSAGE(q.push(&n[5]), "the capacity is 4");
    CHECK_MESSAGE(show(q.pop()) == 4, "pop takes the newest");
    CHECK_MESSAGE(show(q.steal()) == 1, "steal takes the oldest");
    CHECK(show(q.steal()) == 2);
    CHECK(show(q.pop()) == 3);
    CHECK(q.pop() == nullptr);
    CHECK(q.steal() == nullptr);
    for (std::size_t i = 0; i < 18; ++i) {
        CAPTURE(i);
        CHECK(q.push(&n[i]));
        CHECK(q.push(&n[i + 1]));
        CHECK(show(q.steal()) == static_cast<int>(i));
        CHECK(show(i % 2 ? q.steal() : q.pop()) == static_cast<int>(i) + 1);
    }
    CHECK(q.pop() == nullptr);
}

STAGE(2, "every item is handed out exactly once") {
    constexpr int count = 20'000;
    std::vector<int> items(count);
    std::iota(items.begin(), items.end(), 0);
    std::vector<std::atomic<int>> taken(count);
    StealQueue<int> q(64);
    std::atomic<bool> finished = false;
    std::latch ready(4);
    std::vector<std::thread> thieves;
    for (int t = 0; t < 3; ++t)
        thieves.emplace_back([&] {
            ready.arrive_and_wait();
            while (!finished)
                if (int* p = q.steal()) ++taken[static_cast<std::size_t>(*p)];
        });
    ready.arrive_and_wait();
    for (int i = 0; i < count; ++i) {
        while (!q.push(&items[static_cast<std::size_t>(i)]))
            if (int* p = q.pop()) ++taken[static_cast<std::size_t>(*p)];
        if (i % 3 != 0)  // keeps the queue nearly empty, where the last item is fought for
            if (int* p = q.pop()) ++taken[static_cast<std::size_t>(*p)];
    }
    while (int* p = q.pop()) ++taken[static_cast<std::size_t>(*p)];
    finished = true;
    for (auto& t : thieves) t.join();
    int lost = 0, twice = 0;
    for (auto& t : taken) {
        lost += t == 0;
        twice += t > 1;
    }
    CHECK_MESSAGE(lost == 0, lost << " items got lost");
    CHECK_MESSAGE(twice == 0, twice << " items were handed out more than once");
}

STAGE(3, "jobs run, and wait waits") {
    JobSystem jobs(4);
    std::atomic<int> sum = 0;
    std::vector<JobSystem::Handle> handles;
    for (int i = 1; i <= 1000; ++i) handles.push_back(jobs.submit([&sum, i] { sum += i; }));
    REQUIRE_MESSAGE(handles[0] != nullptr, "submit should return a handle");
    for (const auto& h : handles) jobs.wait(h);
    CHECK(sum == 500'500);
    jobs.wait(handles[0]);
    CHECK_MESSAGE(sum == 500'500, "waiting for a finished job does nothing");
}

STAGE(3, "the destructor finishes all jobs, also those that come late") {
    std::atomic<int> count = 0;
    {
        JobSystem jobs(2);
        for (int i = 0; i < 50; ++i)
            jobs.submit([&] {
                ++count;
                for (int k = 0; k < 40; ++k)
                    jobs.submit([&] {
                        ++count;
                        jobs.submit([&] { ++count; });
                    });
            });
    }
    CHECK(count == 50 + 50 * 40 * 2);
}

STAGE(3, "one job can submit more than a queue holds") {
    std::atomic<int> count = 0;
    {
        JobSystem jobs(1);
        jobs.submit([&] {
            for (int i = 0; i < 5000; ++i) jobs.submit([&] { ++count; });
        });
    }
    CHECK(count == 5000);
}

STAGE(3, "jobs run at the same time") {
    JobSystem jobs(3);
    std::latch all_here(3);
    std::vector<JobSystem::Handle> handles;
    for (int i = 0; i < 3; ++i) handles.push_back(jobs.submit([&] { all_here.arrive_and_wait(); }));
    all_here.wait();  // hangs if fewer than 3 jobs can run side by side
    for (const auto& h : handles) jobs.wait(h);
    CHECK(all_here.try_wait());
}

STAGE(3, "workers without work sleep") {
    JobSystem jobs(4);
    jobs.wait(jobs.submit([] {}));
    const auto before = std::clock();
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    const double used = 1000.0 * static_cast<double>(std::clock() - before) / CLOCKS_PER_SEC;
    CHECK_MESSAGE(used < 150, "4 workers had nothing to do for 300 ms, but used " << used << " ms of processor time");
}

STAGE(4, "exceptions reach whoever waits") {
    JobSystem jobs(2);
    const auto bad = jobs.submit([] { throw std::runtime_error("disk full"); });
    const auto good = jobs.submit([] {});
    CHECK(message(jobs, bad) == "disk full");
    CHECK_MESSAGE(message(jobs, bad) == "disk full", "waiting for it a second time");
    CHECK(message(jobs, good) == "no exception");
    for (int i = 0; i < 20; ++i) jobs.submit([] { throw 1; });  // nobody waits for these
}

STAGE(4, "a finished job releases what it captured") {
    JobSystem jobs(2);
    auto data = std::make_shared<int>(1);
    const auto handle = jobs.submit([data] {});
    jobs.wait(handle);
    CHECK_MESSAGE(data.use_count() == 1, "the job is done, but its function (and all it captured) is still alive");
}

STAGE(5, "jobs wait for the jobs they depend on") {
    JobSystem jobs(4);
    for (int round = 0; round < 200; ++round) {
        //  a -> b, c -> d
        int a = 0, b = 0, c = 0, d = 0;
        const auto ja = jobs.submit([&] { a = 1; });
        const auto jb = jobs.submit([&] { b = a + 1; }, {ja});
        const auto jc = jobs.submit([&] { c = a + 2; }, {ja});
        const auto jd = jobs.submit([&] { d = b + c; }, {jb, jc});
        jobs.wait(jd);
        REQUIRE(d == 5);
        int e = 0;
        jobs.wait(jobs.submit([&] { e = d; }, {ja, jd, jd}));
        REQUIRE_MESSAGE(e == 5, "these dependencies were already done when the job was submitted");
    }
}

STAGE(5, "a long chain keeps its order") {
    std::vector<int> order;
    {
        JobSystem jobs(4);
        JobSystem::Handle last = jobs.submit([] {});
        for (int i = 0; i < 2000; ++i) last = jobs.submit([&order, i] { order.push_back(i); }, {last});
        jobs.wait(last);
    }
    REQUIRE(order.size() == 2000);
    CHECK(std::ranges::is_sorted(order));
}

STAGE(5, "if a dependency fails, the job doesn't run") {
    JobSystem jobs(3);
    std::atomic<bool> ran = false;
    std::latch go(1);
    const auto bad = jobs.submit([&] {
        go.wait();
        throw std::runtime_error("no network");
    });
    const auto fine = jobs.submit([] {});
    const auto next = jobs.submit([&] { ran = true; }, {fine, bad});
    const auto after_next = jobs.submit([&] { ran = true; }, {next});
    go.count_down();
    CHECK(message(jobs, after_next) == "no network");
    CHECK(message(jobs, next) == "no network");
    CHECK(message(jobs, jobs.submit([&] { ran = true; }, {bad})) == "no network");
    CHECK_FALSE(ran);
}

STAGE(6, "jobs may wait for jobs, even with a single worker") {
    JobSystem jobs(1);
    std::function<int(int)> fibonacci = [&](int n) {
        if (n < 2) return n;
        int a = 0;
        const auto handle = jobs.submit([&] { a = fibonacci(n - 1); });
        const int b = fibonacci(n - 2);
        jobs.wait(handle);  // the only worker is right here. Who runs the job?
        return a + b;
    };
    int result = 0;
    jobs.wait(jobs.submit([&] { result = fibonacci(14); }));
    CHECK(result == 377);
}

STAGE(6, "workers steal from a busy one") {
    JobSystem jobs(4);
    std::mutex m;
    std::set<std::thread::id> threads;
    std::latch children(3);
    jobs.wait(jobs.submit([&] {
        // These go to the queue of this worker. It is busy until all three run,
        // so other workers have to take them.
        for (int i = 0; i < 3; ++i)
            jobs.submit([&] {
                {
                    std::scoped_lock lock(m);
                    threads.insert(std::this_thread::get_id());
                }
                children.arrive_and_wait();
            });
        children.wait();
    }));
    std::scoped_lock lock(m);
    CHECK(threads.size() == 3);
}

STAGE(7, "parallel_for visits every index once") {
    JobSystem jobs(4);
    for (std::size_t grain : {std::size_t{1}, std::size_t{7}, std::size_t{100}, std::size_t{100'000}}) {
        CAPTURE(grain);
        std::vector<int> visits(1000);
        jobs.parallel_for(0, visits.size(), grain, [&](std::size_t i) { ++visits[i]; });
        CHECK(std::ranges::count(visits, 1) == 1000);
    }
    int calls = 0;
    jobs.parallel_for(5, 5, 10, [&](std::size_t) { ++calls; });
    CHECK(calls == 0);
    std::atomic<std::size_t> sum = 0;
    jobs.parallel_for(10, 13, SIZE_MAX, [&](std::size_t i) { sum += i; });
    CHECK(sum == 33);
}

STAGE(7, "parallel_for inside parallel_for") {
    JobSystem jobs(3);
    std::atomic<int> count = 0;
    jobs.parallel_for(0, 20, 1, [&](std::size_t) { jobs.parallel_for(0, 50, 5, [&](std::size_t) { ++count; }); });
    CHECK(count == 1000);
}

STAGE(7, "parallel_for reports an exception, but only when all is done") {
    JobSystem jobs(4);
    std::atomic<int> count = 0;
    CHECK_THROWS_AS(jobs.parallel_for(0, 100, 1,
                                      [&](std::size_t i) {
                                          if (i == 0) throw std::runtime_error("first");
                                          std::this_thread::yield();
                                          ++count;
                                      }),
                    std::runtime_error);
    CHECK_MESSAGE(count == 99, "the other jobs still use f, so parallel_for may not return before them");
}
