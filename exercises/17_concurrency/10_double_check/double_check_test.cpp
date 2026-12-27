#include "double_check.hpp"

#include <doctest/doctest.h>

#include <atomic>
#include <functional>
#include <latch>
#include <string>
#include <thread>
#include <vector>

namespace {
void together(int n, const std::function<void(int)>& f) {
    std::latch start(n);
    std::vector<std::jthread> threads;
    for (int i = 0; i < n; ++i)
        threads.emplace_back([&, i] {
            start.arrive_and_wait();
            f(i);
        });
}

std::atomic<int> loads = 0;
Config load_config() {
    ++loads;
    std::this_thread::yield();
    return {"a server with a rather long name, so that the string lives on the heap", 8080};
}
}  // namespace

TEST_CASE("nothing is made before somebody asks") {
    int made = 0;
    Lazy<std::string> lazy([&] {
        ++made;
        return std::string("hello");
    });
    CHECK(made == 0);
    CHECK(lazy.get() == "hello");
    CHECK(lazy.get() == "hello");
    CHECK(made == 1);
}

TEST_CASE("four threads ask at the same time, and the value is made once") {
    for (int round = 0; round < 50; ++round) {
        std::atomic<int> made = 0;
        Lazy<std::string> lazy([&] {
            ++made;
            std::this_thread::yield();
            return std::string("a text that is too long for the small buffer inside std::string");
        });
        std::vector<const std::string*> seen(4);
        std::vector<std::size_t> sizes(4);
        together(4, [&](int i) {
            const auto& s = lazy.get();
            seen[i] = &s;
            sizes[i] = s.size();
        });
        CAPTURE(round);
        REQUIRE_MESSAGE(made == 1, "the value was made more than once: what did the waiting threads do when they got the lock?");
        for (int i = 0; i < 4; ++i) {
            REQUIRE(seen[i] == &lazy.get());
            REQUIRE(sizes[i] == lazy.get().size());
        }
    }
}

TEST_CASE("two Lazy objects are independent") {
    Lazy<int> a([] { return 1; }), b([] { return 2; });
    CHECK(a.get() == 1);
    CHECK(b.get() == 2);
}

TEST_CASE("the configuration is loaded once") {
    std::vector<const Config*> seen(4);
    std::vector<int> ports(4);
    together(4, [&](int i) {
        const Config& c = app_config(load_config);
        seen[i] = &c;
        ports[i] = c.port;
    });
    CHECK(loads == 1);
    for (int i = 0; i < 4; ++i) {
        CHECK_MESSAGE(seen[i] == &app_config(load_config), "everybody should get the same object");
        CHECK(ports[i] == 8080);
    }
}
