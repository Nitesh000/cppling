#include "toml_config.hpp"

#include <doctest/doctest.h>

#include <string>

namespace {

// The message of the ConfigError, or a text that says there was none.
std::string error_of(std::string_view text) {
    try {
        load_config(text);
        return "(no error)";
    } catch (const ConfigError& e) {
        return e.what();
    }
}

void check_line(std::string_view text, int line) {
    CAPTURE(text);
    std::string message = error_of(text);
    CHECK_MESSAGE(message.starts_with("line " + std::to_string(line) + ": "),
                  "expected an error in line " << line << ", but got: " << message);
}

}  // namespace

TEST_CASE("an empty file means: only defaults") {
    Config c = load_config("# nothing here\n");
    CHECK(c.host == "127.0.0.1");
    CHECK(c.port == 8080);
    CHECK(c.routes.empty());
}

TEST_CASE("a complete file") {
    Config c = load_config(R"(
host = "0.0.0.0"
port = 9000        # for tests

[[route]]
path = "/api"
target = "http://backend:81"

[[route]]
path = "/"
target = "http://frontend:82"
)");
    CHECK(c.host == "0.0.0.0");
    CHECK(c.port == 9000);
    REQUIRE(c.routes.size() == 2);
    CHECK(c.routes[0].path == "/api");
    CHECK(c.routes[0].target == "http://backend:81");
    CHECK(c.routes[1].path == "/");
}

TEST_CASE("the limits of a port") {
    CHECK(load_config("port = 1").port == 1);
    CHECK(load_config("port = 65535").port == 65535);
    check_line("host = \"a\"\nport = 0", 2);
    check_line("port = 65536", 1);
    check_line("port = 4294975376", 1);  // 8080, if somebody only keeps 32 bits
}

TEST_CASE("wrong types are errors, not defaults") {
    check_line("\n\nport = \"9000\"", 3);
    check_line("port = 80.5", 1);
    check_line("host = 127", 1);
    check_line("host = \"a\"\nroute = 5", 2);
    check_line("route = [1]", 1);
}

TEST_CASE("broken TOML names its line") {
    check_line("host = \"a\"\nport = \n", 2);
    check_line("host = \"a\"\n\nport 5\n", 3);
}

TEST_CASE("routes must be complete") {
    check_line("port = 1\n[[route]]\npath = \"/a\"\n", 2);
    check_line("[[route]]\ntarget = \"x\"\n", 1);
    check_line("[[route]]\ntarget = \"x\"\npath = \"api\"\n", 3);
    check_line("[[route]]\npath = \"/a\"\ntarget = false\n", 3);
}
