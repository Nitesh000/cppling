#include "dependent_names.hpp"

#include <doctest/doctest.h>

#include <list>
#include <string>
#include <type_traits>
#include <vector>

namespace {

struct Memory {
    std::vector<std::string> lines;
    void write(const std::string& line) { lines.push_back(line); }
};

struct FixedSource {
    int number;
    template <typename T>
    T read(const std::string& name) const {
        return name == "port" ? static_cast<T>(number) : T{};
    }
};

}  // namespace

TEST_CASE("join works with every container of strings") {
    CHECK(join(std::vector<std::string>{"a", "b", "c"}) == "a, b, c");
    CHECK(join(std::list<std::string>{"x"}) == "x");
    CHECK(join(std::vector<std::string>{}) == "");
}

TEST_CASE("read_port reads the port, or uses 80") {
    CHECK(read_port(FixedSource{8080}) == 8080);
    CHECK(read_port(FixedSource{0}) == 80);
}

TEST_CASE("a downloader writes to its own log") {
    program_log.clear();
    Downloader<Memory> d;
    d.download("example.org/a");
    d.download("example.org/b");
    CHECK_MESSAGE(d.sink().lines == std::vector<std::string>{"download 1: example.org/a", "download 2: example.org/b"},
                  "the messages should be in the downloader's own sink, which now has " << d.sink().lines.size()
                                                                                       << " lines");
    CHECK_MESSAGE(program_log.empty(), "the log of the whole program received " << program_log.size() << " messages");
}

TEST_CASE("the program log still works") {
    program_log.clear();
    log("hello");
    CHECK(program_log == std::vector<std::string>{"hello"});
}
