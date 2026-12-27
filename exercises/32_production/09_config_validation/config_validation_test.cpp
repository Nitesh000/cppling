#include "config_validation.hpp"

#include <doctest/doctest.h>

#include <chrono>
#include <string>

using namespace std::chrono_literals;

static std::string problems(Environment env, bool with_database = true) {
    if (with_database) env.emplace("DATABASE_URL", "postgres://db");
    try {
        (void)load_config(env);
    } catch (const ConfigError& e) {
        std::string out;
        for (auto& p : e.problems) out += p + "\n";
        return out;
    }
    return "";
}

TEST_CASE("defaults") {
    auto c = load_config({{"DATABASE_URL", "postgres://db"}, {"HOME", "/root"}});
    CHECK(c.name == "app");
    CHECK(c.port == 8080);
    CHECK(c.database_url == "postgres://db");
    CHECK((c.log_level == LogLevel::Info));
    CHECK((c.timeout == 30s));
}

TEST_CASE("all settings are read") {
    auto c = load_config({{"APP_NAME", "shop"}, {"PORT", "9000"}, {"DATABASE_URL", "x"}, {"LOG_LEVEL", "warn"}, {"TIMEOUT", "250ms"}});
    CHECK(c.name == "shop");
    CHECK(c.port == 9000);
    CHECK((c.log_level == LogLevel::Warn));
    CHECK((c.timeout == 250ms));
}

TEST_CASE("PORT") {
    CHECK(problems({{"PORT", "1"}}) == "");
    CHECK(problems({{"PORT", "65535"}}) == "");
    for (std::string bad : {"808O", "", " 80", "80 ", "+80", "-80", "8.5", "0x50"}) {
        CAPTURE(bad);
        CHECK(problems({{"PORT", bad}}) == "PORT: \"" + bad + "\" is not a number\n");
    }
    for (std::string bad : {"0", "65536", "70000", "99999999999999999999"}) {
        CAPTURE(bad);
        CHECK(problems({{"PORT", bad}}) == "PORT: " + bad + " is not between 1 and 65535\n");
    }
}

TEST_CASE("DATABASE_URL is required") {
    CHECK(problems({}, false) == "DATABASE_URL: is missing\n");
    CHECK(problems({{"DATABASE_URL", ""}}) == "DATABASE_URL: is missing\n");
}

TEST_CASE("LOG_LEVEL") {
    for (const char* good : {"debug", "info", "warn", "error"}) CHECK(problems({{"LOG_LEVEL", good}}) == "");
    CHECK(problems({{"LOG_LEVEL", "loud"}}) == "LOG_LEVEL: \"loud\" is not one of debug, info, warn, error\n");
    CHECK(problems({{"LOG_LEVEL", "INFO"}}) == "LOG_LEVEL: \"INFO\" is not one of debug, info, warn, error\n");
}

TEST_CASE("TIMEOUT") {
    CHECK((load_config({{"DATABASE_URL", "x"}, {"TIMEOUT", "5m"}}).timeout == 5min));
    CHECK((load_config({{"DATABASE_URL", "x"}, {"TIMEOUT", "1ms"}}).timeout == 1ms));
    CHECK((load_config({{"DATABASE_URL", "x"}, {"TIMEOUT", "300s"}}).timeout == 5min));
    for (std::string bad : {"30", "s", "", "30 s", "-1s", "1.5s", "30S", "2h", "2min", "ms"}) {
        CAPTURE(bad);
        CHECK(problems({{"TIMEOUT", bad}}) == "TIMEOUT: \"" + bad + "\" is not a duration such as 250ms, 30s or 2m\n");
    }
    // The last three would overflow if you multiply first.
    for (std::string bad : {"0s", "301s", "300001ms", "6m", "9223372036854775807s", "307445734561825861m", "99999999999999999999999ms"}) {
        CAPTURE(bad);
        CHECK(problems({{"TIMEOUT", bad}}) == "TIMEOUT: \"" + bad + "\" is not between 1ms and 5m\n");
    }
}

TEST_CASE("unknown APP_ settings are typing mistakes") {
    CHECK(problems({{"APP_PROT", "1"}, {"APP_LOG", "x"}, {"APP_NAME", "a"}, {"PATH", "/bin"}, {"MY_APP_X", "1"}}) ==
          "APP_LOG: is not a known setting\nAPP_PROT: is not a known setting\n");
}

TEST_CASE("all problems are reported together, in the order of the list") {
    CHECK(problems({{"APP_X", ""}, {"TIMEOUT", "1"}, {"LOG_LEVEL", "x"}, {"PORT", "a"}}, false) ==
          "PORT: \"a\" is not a number\n"
          "DATABASE_URL: is missing\n"
          "LOG_LEVEL: \"x\" is not one of debug, info, warn, error\n"
          "TIMEOUT: \"1\" is not a duration such as 250ms, 30s or 2m\n"
          "APP_X: is not a known setting\n");
}
