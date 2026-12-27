#include "feature_rollout.hpp"

#include <doctest/doctest.h>

#include <atomic>
#include <cstddef>
#include <set>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

static User user(int i) { return {"user-" + std::to_string(i), "DE"}; }

TEST_CASE("the hash is the real FNV-1a") {
    CHECK(fnv1a("") == 14695981039346656037ULL);
    CHECK(fnv1a("a") == 0xaf63dc4c8601ec8cULL);
    CHECK(fnv1a("foobar") == 0x85944171f73967e8ULL);
    CHECK_MESSAGE(fnv1a("\xff") == 0xaf64724c8602eb6eULL, "a byte is 0 to 255, never negative");
}

TEST_CASE("buckets are spread evenly and depend on the flag") {
    CHECK(bucket("new-cart", "ada") == static_cast<int>(fnv1a("new-cart/ada") % 100));
    int below = 0, both = 0;
    for (int i = 0; i < 10'000; ++i) {
        const int b = bucket("a", user(i).id);
        REQUIRE((b >= 0 && b < 100));
        below += b < 10;
        both += b < 10 && bucket("b", user(i).id) < 10;
    }
    CAPTURE(below);
    CHECK((below > 850 && below < 1150));
    CAPTURE(both);
    CHECK_MESSAGE(both < 200, "two flags should choose different users");
}

TEST_CASE("the percentage") {
    Flags f;
    f.update({{"none", {.percent = 0}}, {"all", {.percent = 100}}, {"some", {.percent = 30}}});
    int n = 0;
    for (int i = 0; i < 2000; ++i) {
        CHECK_FALSE(f.enabled("none", user(i)));
        CHECK(f.enabled("all", user(i)));
        CHECK(f.enabled("some", user(i)) == (bucket("some", user(i).id) < 30));
        n += f.enabled("some", user(i));
    }
    CHECK((n > 480 && n < 720));
    CHECK_FALSE_MESSAGE(f.enabled("unknown", user(1)), "an unknown flag is off");
}

TEST_CASE("nobody loses a feature when the percentage grows") {
    Flags f;
    std::vector<bool> had(1000);
    for (int percent : {1, 10, 50, 100}) {
        f.update({{"x", {.percent = percent}}});
        for (int i = 0; i < 1000; ++i) {
            const bool now = f.enabled("x", user(i));
            CHECK((now || !had[static_cast<std::size_t>(i)]));
            had[static_cast<std::size_t>(i)] = now;
        }
    }
}

TEST_CASE("the first rule that fits decides") {
    Flags f;
    f.update({{"x", {.percent = 0, .allow = {"ada", "bob"}, .deny = {"bob"}, .countries = {"FR"}}},
              {"eu", {.percent = 100, .deny = {"eve"}, .countries = {"DE", "FR"}}},
              {"dead", {.percent = 100, .killed = true, .allow = {"ada"}}}});
    CHECK_MESSAGE(f.enabled("x", {"ada", "US"}), "allow comes before the country and the percentage");
    CHECK_FALSE_MESSAGE(f.enabled("x", {"bob", "FR"}), "deny comes before allow");
    CHECK_FALSE(f.enabled("x", {"cat", "FR"}));
    CHECK(f.enabled("eu", {"cat", "DE"}));
    CHECK_FALSE(f.enabled("eu", {"cat", "US"}));
    CHECK_FALSE(f.enabled("eu", {"cat", ""}));
    CHECK_FALSE(f.enabled("eu", {"eve", "DE"}));
    CHECK_FALSE_MESSAGE(f.enabled("dead", {"ada", "DE"}), "the kill switch is stronger than everything");
}

TEST_CASE("a bad update changes nothing") {
    Flags f;
    f.update({{"x", {.percent = 100}}});
    CHECK_THROWS_AS(f.update({{"a", {.percent = 5}}, {"x", {.percent = 101}}}), std::invalid_argument);
    CHECK_THROWS_AS(f.update({{"x", {.percent = -1}}}), std::invalid_argument);
    CHECK(f.enabled("x", user(1)));
    f.update({});
    CHECK_FALSE_MESSAGE(f.enabled("x", user(1)), "an update replaces all flags");
}

TEST_CASE("updates while others are asking") {
    Flags f;
    std::atomic<bool> stop = false;
    std::atomic<int> wrong = 0;
    std::vector<std::thread> readers;
    f.update({{"x", {.percent = 100}}});
    for (int i = 0; i < 3; ++i)
        readers.emplace_back([&] {
            while (!stop)
                if (!f.enabled("x", {"ada", "DE"})) ++wrong;
        });
    for (int i = 0; i < 300; ++i)
        f.update({{"x", {.percent = i % 2 ? 100 : 0, .allow = i % 2 ? std::set<std::string>{} : std::set<std::string>{"ada"}}}});
    stop = true;
    for (auto& t : readers) t.join();
    CHECK_MESSAGE(wrong == 0, "in both states the flag is on for ada");
}
