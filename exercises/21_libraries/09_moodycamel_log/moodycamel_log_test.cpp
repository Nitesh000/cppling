#include "moodycamel_log.hpp"

#include <doctest/doctest.h>

#include <chrono>
#include <future>
#include <map>
#include <set>
#include <string>
#include <thread>
#include <vector>

TEST_CASE("the destructor writes everything, in order") {
    std::vector<std::string> written;
    {
        AsyncLog log([&](const std::vector<std::string>& lines) { written.insert(written.end(), lines.begin(), lines.end()); });
        for (int i = 0; i < 1000; ++i) log.log(std::to_string(i));
    }
    REQUIRE(written.size() == 1000);
    for (std::size_t i = 0; i < written.size(); ++i) REQUIRE(written[i] == std::to_string(i));
}

TEST_CASE("a log without any lines") {
    int calls = 0;
    { AsyncLog log([&](const std::vector<std::string>&) { ++calls; }); }
    CHECK_MESSAGE(calls == 0, "there was nothing to write");
}

TEST_CASE("log() doesn't wait for a slow disk, and waiting lines are written together") {
    std::promise<void> disk_ready;
    std::shared_future<void> ready = disk_ready.get_future().share();
    std::vector<std::size_t> batches;
    bool waited = false;
    {
        AsyncLog log([&](const std::vector<std::string>& lines) {
            // The disk needs its time: until the test says so, or 2 seconds.
            if (!waited && ready.wait_for(std::chrono::seconds(2)) != std::future_status::ready) waited = true;
            batches.push_back(lines.size());
        });
        for (int i = 0; i < 1000; ++i) log.log("line");
        disk_ready.set_value();
    }
    CHECK_MESSAGE(!waited, "log() only came back after write had finished");
    std::size_t total = 0;
    for (std::size_t n : batches) {
        total += n;
        CHECK(n >= 1);
        CHECK(n <= 256);
    }
    CHECK(total == 1000);
    CHECK_MESSAGE(batches.size() <= 50, "1000 waiting lines were written in " << batches.size() << " separate calls");
}

TEST_CASE("many threads at once: nothing is lost, and only one thread writes") {
    constexpr int threads = 4, lines_each = 2000;
    std::map<std::string, int> next;  // the next line we expect from each thread
    std::set<std::thread::id> writers;
    bool in_order = true;
    int total = 0;
    {
        AsyncLog log([&](const std::vector<std::string>& lines) {
            writers.insert(std::this_thread::get_id());
            for (const std::string& line : lines) {
                auto colon = line.find(':');
                int number = std::stoi(line.substr(colon + 1));
                in_order &= next[line.substr(0, colon)]++ == number;
                ++total;
            }
        });
        std::vector<std::jthread> pool;
        for (int t = 0; t < threads; ++t)
            pool.emplace_back([&log, t] {
                for (int i = 0; i < lines_each; ++i) log.log("t" + std::to_string(t) + ":" + std::to_string(i));
            });
    }
    CHECK(total == threads * lines_each);
    CHECK_MESSAGE(in_order, "the lines of one thread changed their order");
    CHECK_MESSAGE(writers.size() == 1, writers.size() << " different threads called write");
}
