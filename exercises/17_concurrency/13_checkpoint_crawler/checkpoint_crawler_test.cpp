#include "checkpoint_crawler.hpp"

#include <doctest/doctest.h>

#include <atomic>
#include <latch>
#include <map>
#include <mutex>
#include <set>
#include <stdexcept>
#include <stop_token>
#include <string>
#include <thread>
#include <vector>

#include "watchdog.hpp"

namespace {

// A pretend web that counts how often each page is fetched.
struct Web {
    std::map<std::string, std::vector<std::string>> pages;
    std::map<std::string, int> fetched{};
    std::mutex m{};

    Fetch fetch() {
        return [this](const std::string& url) {
            {
                std::lock_guard lock(m);
                ++fetched[url];
            }
            std::this_thread::yield();
            auto it = pages.find(url);
            if (it == pages.end()) throw std::runtime_error("404: " + url);
            return it->second;
        };
    }
};

}  // namespace

TEST_CASE("a single page") {
    Watchdog dog("a web with one page and 3 workers. Do the idle workers notice the end?");
    Web web{{{"home", {}}}};
    auto r = crawl("home", web.fetch(), 3);
    CHECK(r.pages == std::set<std::string>{"home"});
    CHECK(r.errors.empty());
}

TEST_CASE("pages in a circle") {
    Watchdog dog("pages that link to each other");
    const std::set<std::string> reachable{"home", "about", "news", "contact"};
    for (int workers : {1, 2, 4}) {
        CAPTURE(workers);
        Web web{{{"home", {"about", "news", "home"}},
                 {"about", {"contact", "news"}},
                 {"news", {"contact", "about"}},
                 {"contact", {"home"}},
                 {"island", {"home"}}}};
        auto r = crawl("home", web.fetch(), workers);
        CHECK_MESSAGE(r.pages == reachable, "every page that can be reached from the start, and no other");
        for (auto& [url, times] : web.fetched) {
            CAPTURE(url);
            CHECK_MESSAGE(times == 1, "no page may be fetched twice");
        }
    }
}

TEST_CASE("a broken link doesn't stop the crawl") {
    Watchdog dog("a web with a broken link");
    Web web{{{"home", {"missing", "news"}}, {"news", {"missing", "old"}}, {"old", {}}}};
    auto r = crawl("home", web.fetch(), 2);
    CHECK(r.pages == std::set<std::string>{"home", "news", "old"});
    CHECK(r.errors == std::map<std::string, std::string>{{"missing", "404: missing"}});
    CHECK(web.fetched["missing"] == 1);
}

TEST_CASE("the workers really work side by side") {
    Watchdog dog("4 pages which can only be read together, with 4 workers. Was somebody sent home too early?");
    std::latch together(4);
    auto r = crawl(
        "home",
        [&](const std::string& url) -> std::vector<std::string> {
            if (url == "home") return {"a", "b", "c", "d"};
            together.arrive_and_wait();
            return {};
        },
        4);
    CHECK(r.pages.size() == 5);
}

TEST_CASE("never more fetches at once than workers") {
    Watchdog dog("60 pages and 3 workers");
    std::atomic<int> active = 0, most = 0;
    auto r = crawl(
        "0",
        [&](const std::string& url) -> std::vector<std::string> {
            int now = ++active;
            for (int m = most; now > m && !most.compare_exchange_weak(m, now);) {
            }
            for (int i = 0; i < 20; ++i) std::this_thread::yield();
            --active;
            int n = std::stoi(url);
            if (n >= 20) return {};
            return {std::to_string(3 * n + 1), std::to_string(3 * n + 2), std::to_string(3 * n + 3)};
        },
        3);
    CHECK(r.pages.size() == 61);
    CHECK(most <= 3);
}

TEST_CASE("a big web") {
    Watchdog dog("a web with 1500 pages");
    Web web;
    for (int i = 0; i < 1500; ++i)
        web.pages[std::to_string(i)] = {std::to_string((i + 1) % 1500), std::to_string(i * 2 % 1500), std::to_string(i * 7 % 1500)};
    auto r = crawl("0", web.fetch(), 4);
    CHECK(r.pages.size() == 1500);
    int twice = 0;
    for (auto& [url, times] : web.fetched) twice += times > 1;
    CHECK_MESSAGE(twice == 0, "some pages were fetched twice");
}

TEST_CASE("a stop request ends an endless crawl") {
    Watchdog dog("every page links to two new ones. After 50 fetches a stop is requested");
    std::stop_source source;
    std::atomic<int> fetches = 0;
    auto r = crawl(
        "x",
        [&](const std::string& url) -> std::vector<std::string> {
            if (++fetches == 50) source.request_stop();
            return {url + "a", url + "b"};
        },
        3, source.get_token());
    CHECK(fetches >= 50);
    CHECK_MESSAGE(fetches <= 53, "after the stop request no new fetch may start");
    CHECK_MESSAGE(static_cast<int>(r.pages.size()) == fetches, "pages that were already fetched belong to the result");
}

TEST_CASE("a stop request wakes up workers that wait for links") {
    Watchdog dog("one worker is fetching, two are waiting, then a stop is requested");
    std::stop_source source;
    auto r = crawl(
        "home",
        [&](const std::string&) -> std::vector<std::string> {
            source.request_stop();
            return {"more"};
        },
        3, source.get_token());
    CHECK(r.pages == std::set<std::string>{"home"});
}
