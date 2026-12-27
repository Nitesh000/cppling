#include "stream_tools.hpp"

#include <doctest/doctest.h>

#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

namespace {
std::string numbers_in(const std::string& text) {
    std::istringstream in(text);
    std::string out;
    for (int n : read_numbers(in)) out += (out.empty() ? "" : " ") + std::to_string(n);
    return out;
}
std::string names_in(const std::string& text) {
    std::istringstream in(text);
    std::string out;
    for (const auto& n : read_names(in)) out += "[" + n + "]";
    return out;
}
}  // namespace

TEST_CASE("every number is read once") {
    CHECK(numbers_in("1 2 3") == "1 2 3");
    CHECK_MESSAGE(numbers_in("1 2 3\n") == "1 2 3", "most files end with a line break");
    CHECK(numbers_in("  7\n\n8  ") == "7 8");
}

TEST_CASE("without numbers there is nothing to read") {
    CHECK(numbers_in("") == "");
    CHECK(numbers_in("\n") == "");
}

TEST_CASE("reading stops at something that isn't a number") {
    CHECK(numbers_in("1 2 three 4") == "1 2");
}

TEST_CASE("names are read line by line") {
    CHECK(names_in("2\nAda Lovelace\nAlan Turing\n") == "[Ada Lovelace][Alan Turing]");
    CHECK(names_in("1\nAda\nnot a name\n") == "[Ada]");
    CHECK(names_in("0\n") == "");
}

TEST_CASE("an empty line is an empty name") {
    CHECK(names_in("3\n\nAda\n\n") == "[][Ada][]");
}

TEST_CASE("spaces behind the count don't matter, spaces in names do") {
    CHECK(names_in("2  \nAda\n  Alan\n") == "[Ada][  Alan]");
}

TEST_CASE("fewer names than promised") {
    CHECK(names_in("5\nAda\n") == "[Ada]");
    CHECK(names_in("") == "");
}

TEST_CASE("a colour has two digits for each part") {
    std::ostringstream out;
    write_color(out, 255, 10, 0);
    CHECK(out.str() == "#ff0a00");
}

TEST_CASE("the stream is as before after writing a colour") {
    std::ostringstream out;
    write_color(out, 1, 2, 3);
    out << ' ' << 255 << std::setw(5) << 42;
    CHECK(out.str() == "#010203 255   42");
}

TEST_CASE("the settings of the caller survive") {
    std::ostringstream out;
    out << std::setfill('*') << std::showpos;
    write_color(out, 1, 2, 3);
    out << std::setw(5) << 42;
    CHECK(out.str() == "#010203**+42");
}
