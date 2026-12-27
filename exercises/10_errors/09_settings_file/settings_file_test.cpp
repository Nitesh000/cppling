#include "settings_file.hpp"

#include <doctest/doctest.h>

#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

// "3: unknown setting: hots | 5: ..." or "" for a text without problems.
std::string problems(std::string_view text) {
    auto result = parse_settings(text);
    if (result) return "";
    std::string all;
    for (const Problem& p : result.error()) all += (all.empty() ? "" : " | ") + std::to_string(p.line) + ": " + p.text;
    return all;
}

Settings good(std::string_view text) {
    CAPTURE(text);
    CAPTURE(problems(text));
    auto result = parse_settings(text);
    REQUIRE_MESSAGE(result.has_value(), "this text has no problems");
    return *result;
}

}  // namespace

TEST_CASE("an empty text gives the default settings") {
    Settings s = good("");
    CHECK(s.host == "localhost");
    CHECK(s.port == 8080);
    CHECK_FALSE(s.log_file.has_value());
    CHECK_FALSE(s.verbose);
}

TEST_CASE("all settings are read") {
    Settings s = good("# the web server\nhost = example.org\nport = 9000\n\nlog_file = /var/log/web.log\nverbose = yes\n");
    CHECK(s.host == "example.org");
    CHECK(s.port == 9000);
    CHECK(s.log_file.value_or("nothing") == "/var/log/web.log");
    CHECK(s.verbose);
}

TEST_CASE("spaces, tabs and a missing newline at the end don't matter") {
    Settings s = good("  \t# note\n\thost=a.b  \n   port   =1\n \t \nverbose = no");
    CHECK(s.host == "a.b");
    CHECK(s.port == 1);
    CHECK_FALSE(s.verbose);
}

TEST_CASE("a value may contain = and spaces") {
    CHECK(good("log_file = /tmp/a=b c.log").log_file.value_or("nothing") == "/tmp/a=b c.log");
}

TEST_CASE("an empty log_file means none") {
    CHECK_FALSE(good("log_file =").log_file.has_value());
}

TEST_CASE("lines without = are reported") {
    CHECK(problems("host = a\nport 9000\n") == "2: expected key = value");
}

TEST_CASE("unknown and duplicate settings are reported") {
    CHECK(problems("hots = a") == "1: unknown setting: hots");
    CHECK(problems("= a") == "1: unknown setting: ");
    CHECK(problems("port = 1\n\nport = 2") == "3: duplicate setting: port");
    CHECK_MESSAGE(problems("port = x\nport = y") == "1: port must be 1 to 65535, not x | 2: duplicate setting: port",
                  "a bad first value still counts as the first time");
    CHECK_MESSAGE(problems("hots = 1\nhots = 2") == "1: unknown setting: hots | 2: unknown setting: hots",
                  "an unknown key stays unknown");
}

TEST_CASE("values are checked") {
    CHECK(problems("host =   ") == "1: host must not be empty");
    for (std::string port : {"0", "65536", "-1", "80x", "http", "", "99999999999"}) {
        CAPTURE(port);
        CHECK(problems("port = " + port) == "1: port must be 1 to 65535, not " + port);
    }
    CHECK(problems("port = 65535") == "");
    CHECK(problems("verbose = true") == "1: verbose must be yes or no, not true");
}

TEST_CASE("all problems are reported at once, in the order of the lines") {
    CHECK(problems("# x\nport = 0\nhost = a\nwhat\nhots = b\nverbose = 1") ==
          "2: port must be 1 to 65535, not 0 | 4: expected key = value | 5: unknown setting: hots | "
          "6: verbose must be yes or no, not 1");
}

TEST_CASE("load_settings returns good settings") {
    CHECK(load_settings("port = 7").port == 7);
}

TEST_CASE("load_settings throws an error with all the facts") {
    try {
        load_settings("\n\nhots = a\nport = 0");
        FAIL_CHECK("load_settings should throw a SettingsError");
    } catch (const SettingsError& e) {
        CHECK(std::string(e.what()) == "2 problems, first in line 3: unknown setting: hots");
        REQUIRE(e.problems().size() == 2);
        CHECK(e.problems()[1].line == 4);
    }
    CHECK_THROWS_WITH_AS(load_settings("x"), "1 problem, first in line 1: expected key = value", SettingsError);
}

TEST_CASE("run starts the server with the settings") {
    std::ostringstream err;
    int port = 0;
    CHECK(run("port = 81", [&](const Settings& s) { port = s.port; }, err) == 0);
    CHECK_MESSAGE(port == 81, "the server should have been called");
    CHECK(err.str() == "");
}

TEST_CASE("run prints every problem and does not start the server") {
    std::ostringstream err;
    bool started = false;
    CHECK(run("hots = a\nport = 0", [&](const Settings&) { started = true; }, err) == 1);
    CHECK_FALSE(started);
    CHECK(err.str() == "line 1: unknown setting: hots\nline 2: port must be 1 to 65535, not 0\n");
}

TEST_CASE("run survives a server that fails") {
    std::ostringstream err;
    CHECK(run("", [](const Settings&) { throw std::runtime_error("port is taken"); }, err) == 2);
    CHECK(run("", [](const Settings&) { throw 42; }, err) == 2);
    CHECK(err.str() == "fatal: port is taken\nfatal: unknown error\n");
}
