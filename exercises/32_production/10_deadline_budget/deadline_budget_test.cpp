#include "deadline_budget.hpp"

#include <doctest/doctest.h>

#include <atomic>
#include <chrono>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

using namespace std::chrono_literals;

namespace {
struct World {
    milliseconds t{100'000};
    std::map<std::string, milliseconds> takes{{"user", 100ms}, {"ads", 50ms}, {"stock", 100ms}};
    std::string log;  // "service:remaining time"
    std::string fails;
    Bulkhead ads{2};
    int free_during_ads = -1, free_during_stock = -1;

    Now now = [this] { return t; };
    std::string call(const std::string& s, const Deadline& d) {
        log += s + ":" + std::to_string(d.remaining().count()) + " ";
        if (s == "ads") free_during_ads = ads.free();
        if (s == "stock") free_during_stock = ads.free();
        if (s == fails) throw std::logic_error(s + " is broken");
        if (takes[s] > d.remaining()) {
            t += d.remaining();
            throw DeadlineExceeded();
        }
        t += takes[s];
        return s;
    }
    std::string page(milliseconds budget) {
        try {
            return load_page([this](const std::string& s, const Deadline& d) { return call(s, d); }, Deadline(now, budget), ads);
        } catch (const std::exception& e) {
            return e.what();
        }
    }
};
}  // namespace

TEST_CASE("a deadline only gets shorter") {
    World w;
    Deadline d(w.now, 1000ms);
    CHECK(d.remaining().count() == 1000);
    CHECK(d.at_most(300ms).remaining().count() == 300);
    CHECK_MESSAGE(d.at_most(5000ms).remaining().count() == 1000, "a part of a request can't have more time than the request");
    const Deadline inner = d.at_most(300ms);
    w.t += 200ms;
    CHECK(inner.remaining().count() == 100);
    CHECK(inner.at_most(300ms).remaining().count() == 100);
    CHECK_FALSE(d.expired());
    w.t += 800ms;
    CHECK_MESSAGE(d.expired(), "no time left means expired");
    w.t += 500ms;
    CHECK(d.remaining().count() == 0);
}

TEST_CASE("a bulkhead gives every slot back exactly once") {
    Bulkhead b(2);
    {
        auto one = b.enter();
        auto two = b.enter();
        CHECK(one.has_value());
        CHECK(two.has_value());
        CHECK_FALSE(b.enter().has_value());
        CHECK(b.free() == 0);
        std::vector<Bulkhead::Slot> v;
        v.push_back(std::move(*one));
        v.push_back(std::move(*two));
        CHECK(b.free() == 0);
        v[0] = std::move(v[1]);
        CHECK_MESSAGE(b.free() == 1, "the slot that was overwritten is free now");
    }
    CHECK(b.free() == 2);
}

TEST_CASE("many threads never get more slots than there are") {
    Bulkhead b(3);
    std::atomic<int> inside = 0, most = 0;
    std::vector<std::thread> threads;
    for (int i = 0; i < 4; ++i)
        threads.emplace_back([&] {
            for (int n = 0; n < 5000; ++n)
                if (auto s = b.enter()) {
                    int now = ++inside;
                    if (now > 3) most = now;
                    --inside;
                }
        });
    for (auto& t : threads) t.join();
    CHECK(most == 0);
    CHECK_MESSAGE(b.free() == 3, "check and decrease have to be one atomic step");
}

TEST_CASE("with enough time every call has its own limit") {
    World w;
    CHECK(w.page(10s) == "user, ads, stock");
    CHECK(w.log == "user:2000 ads:200 stock:2000 ");
    CHECK(w.free_during_ads == 1);
    CHECK_MESSAGE(w.free_during_stock == 2, "the slot for the ads is only needed while the ads are loaded");
}

TEST_CASE("the calls share one budget") {
    World w;
    w.takes["user"] = 900ms;
    CHECK(w.page(1700ms) == "user, ads, stock");
    CHECK(w.log == "user:1700 ads:200 stock:750 ");
}

TEST_CASE("slow or broken ads don't hurt the page") {
    World w;
    w.takes["ads"] = 5s;
    CHECK(w.page(1000ms) == "user, no ads, stock");
    CHECK(w.log == "user:1000 ads:200 stock:700 ");
    World v;
    v.fails = "ads";
    CHECK(v.page(1000ms) == "user, no ads, stock");
}

TEST_CASE("full bulkhead: the page doesn't wait") {
    World w;
    auto a = w.ads.enter(), b = w.ads.enter();
    CHECK(w.page(1000ms) == "user, no ads, stock");
    CHECK(w.log == "user:1000 stock:900 ");
}

TEST_CASE("time for the stock is reserved") {
    World w;
    w.takes["user"] = 400ms;
    w.takes["ads"] = 60ms;
    CHECK(w.page(1000ms) == "user, ads, stock");
    CHECK_MESSAGE(w.log == "user:1000 ads:100 stock:540 ", "600 ms are left, 500 of them belong to stock");
    World v;
    v.takes["user"] = 500ms;
    CHECK(v.page(1000ms) == "user, no ads, stock");
    CHECK_MESSAGE(v.log == "user:1000 stock:500 ", "nothing is left for the ads, so don't even ask");
}

TEST_CASE("without time nobody is called") {
    World w;
    CHECK(w.page(0ms) == "deadline exceeded");
    CHECK(w.log == "");
    World v;
    v.takes["user"] = 100ms;
    CHECK(v.page(100ms) == "deadline exceeded");
    CHECK(v.log == "user:100 ");
}

TEST_CASE("errors of the important services are not hidden") {
    World w;
    w.fails = "stock";
    CHECK(w.page(1000ms) == "stock is broken");
}
