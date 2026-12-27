#include "checkpoint_resilient_client.hpp"

#include <doctest/doctest.h>

#include <chrono>
#include <deque>
#include <stdexcept>
#include <string>

using namespace std::chrono_literals;

namespace {
// The server answers from a script. When it's empty, the last step repeats.
struct Step {
    int status = 200;  // 0: no connection
    milliseconds takes{0};
    milliseconds retry_after{0};
};
struct World {
    milliseconds t{50'000};
    std::string log;
    std::deque<Step> script{Step{}};
    ClientOptions options;
    int served = 0;

    ResilientClient make() {
        return ResilientClient(options, {[this] { return t; }, [this](milliseconds d) { log += "wait" + std::to_string(d.count()) + " "; t += d; }},
                               [this](const std::string& key, milliseconds timeout) {
                                   Step s = script.front();
                                   if (script.size() > 1) script.pop_front();
                                   log += key + ":" + std::to_string(timeout.count()) + " ";
                                   if (s.takes > timeout) {
                                       t += timeout;
                                       throw std::runtime_error("timeout");
                                   }
                                   t += s.takes;
                                   if (s.status == 0) throw std::runtime_error("no connection");
                                   return Reply{s.status, key + std::to_string(++served), s.retry_after};
                               });
    }
};
std::string get(ResilientClient& c, const std::string& key) {
    try {
        auto a = c.get(key);
        return a.body + (a.stale ? " (stale)" : "");
    } catch (const BadRequest&) {
        return "bad request";
    } catch (const Unavailable&) {
        return "unavailable";
    }
}
std::string text(const Stats& s) {
    return "attempts " + std::to_string(s.attempts) + ", retries " + std::to_string(s.retries) + ", stale " + std::to_string(s.stale) + ", refused " +
           std::to_string(s.refused);
}
}  // namespace

TEST_CASE("the good case is one call") {
    World w;
    auto c = w.make();
    CHECK(get(c, "a") == "a1");
    CHECK(w.log == "a:500 ");
    CHECK(text(c.stats()) == "attempts 1, retries 0, stale 0, refused 0");
}

TEST_CASE("failures are tried again, with longer and longer waits") {
    World w;
    w.script = {{0}, {500}, {200}};
    auto c = w.make();
    CHECK(get(c, "a") == "a2");
    CHECK(w.log == "a:500 wait100 a:500 wait200 a:500 ");
    CHECK(text(c.stats()) == "attempts 3, retries 2, stale 0, refused 0");
}

TEST_CASE("after the last attempt it doesn't wait") {
    World w;
    w.script = {{0}};
    auto c = w.make();
    CHECK(get(c, "a") == "unavailable");
    CHECK(w.log == "a:500 wait100 a:500 wait200 a:500 ");
}

TEST_CASE("a wrong request is never repeated, and says nothing bad about the server") {
    World w;
    w.script = {{404}};
    auto c = w.make();
    for (int i = 0; i < 10; ++i) CHECK(get(c, "a") == "bad request");
    CHECK(text(c.stats()) == "attempts 10, retries 0, stale 0, refused 0");
    w.script = {{0}, {0}, {404}, {0}, {0}, {404}, {200}};
    CHECK(get(c, "a") == "bad request");
    CHECK(get(c, "a") == "bad request");
    CHECK_MESSAGE(get(c, "a") == "a13", "a 404 is a success for the breaker, so it starts to count again");
}

TEST_CASE("the server may ask for patience") {
    World w;
    w.script = {{429, 0ms, 700ms}, {503, 0ms, 50ms}, {200}};
    auto c = w.make();
    CHECK(get(c, "a") == "a3");
    CHECK(w.log == "a:500 wait700 a:500 wait200 a:500 ");
    World v;
    v.script = {{503, 0ms, 2000ms}, {200}};
    auto d = v.make();
    CHECK_MESSAGE(get(d, "a") == "unavailable", "after 2000 ms the budget is used up");
    CHECK(v.log == "a:500 ");
}

TEST_CASE("all attempts share the budget") {
    World w;
    w.options.budget = 1000ms;
    w.script = {{200, 10s}};
    auto c = w.make();
    CHECK(get(c, "a") == "unavailable");
    CHECK_MESSAGE(w.log == "a:500 wait100 a:400 ", "the second attempt has only 400 ms left, and then the time is over");
    CHECK(w.t == 51'000ms);
}

TEST_CASE("an old answer is better than none") {
    World w;
    w.script = {{200}, {200}, {0}};
    auto c = w.make();
    CHECK(get(c, "a") == "a1");
    CHECK(get(c, "a") == "a2");
    CHECK(get(c, "a") == "a2 (stale)");
    CHECK_MESSAGE(get(c, "b") == "unavailable", "never answer with the data of another key");
    CHECK(text(c.stats()) == "attempts 7, retries 3, stale 1, refused 1");
}

TEST_CASE("the breaker stops the attempts, and later lets a single one through") {
    World w;
    w.script = {{200}, {0}};
    auto c = w.make();
    get(c, "a");
    get(c, "a");
    w.log.clear();
    CHECK(get(c, "a") == "a1 (stale)");
    CHECK_MESSAGE(w.log == "a:500 wait100 a:500 ", "the fifth failure opens the breaker, so there is no third attempt and no wait");
    w.log.clear();
    CHECK(get(c, "a") == "a1 (stale)");
    CHECK(w.log == "");
    CHECK(c.stats().refused == 2);

    w.t += 9'999ms;
    CHECK(get(c, "a") == "a1 (stale)");
    CHECK(w.log == "");
    w.t += 1ms;
    CHECK(get(c, "a") == "a1 (stale)");
    CHECK_MESSAGE(w.log == "a:500 ", "one trial, and its failure opens the breaker again");
    CHECK(c.stats().refused == 4);

    w.t += 10s;
    w.script = {{200}, {0}, {0}, {200}};
    w.log.clear();
    CHECK(get(c, "a") == "a2");
    CHECK_MESSAGE(get(c, "a") == "a3", "a good trial closes the breaker, and it counts from zero");
}
