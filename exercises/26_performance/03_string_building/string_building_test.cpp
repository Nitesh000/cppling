#include "string_building.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <string>
#include <vector>

#include "counting_new.hpp"

namespace {
// Runs the code, checks its use of the heap, and returns the text.
template <class F>
std::string economical(std::size_t allowed, F&& make) {
    std::string text;
    const auto use = heap_use_of([&] { text = make(); });
    CHECK_MESSAGE(use.allocations <= allowed, "that took " << use.allocations << " allocations for a text of " << text.size() << " bytes");
    CHECK_MESSAGE(use.bytes <= 4 * text.size() + 1000, "all allocations together took " << use.bytes << " bytes for a text of " << text.size() << " bytes");
    return text;
}
}  // namespace

TEST_CASE("to_csv writes a heading and one line per row") {
    CHECK(to_csv({}) == "name,year,stars\n");
    CHECK(to_csv({{"Ada", 1815, 5}, {"", -1, 0}}) == "name,year,stars\nAda,1815,5\n,-1,0\n");
}

TEST_CASE("to_csv is economical") {
    std::vector<Row> rows;
    std::string expected = "name,year,stars\n";
    for (int i = 0; i < 1000; ++i) {
        rows.push_back({"customer " + std::to_string(i), 1900 + i % 100, i % 6});
        expected.append(rows.back().name).append(",").append(std::to_string(1900 + i % 100)).append(",");
        expected.append(std::to_string(i % 6)).append("\n");
    }
    const auto csv = economical(3, [&] { return to_csv(rows); });
    CHECK_MESSAGE((csv == expected), "the text has changed");
}

TEST_CASE("join puts separators only between the parts") {
    CHECK(join({}, ", ") == "");
    CHECK(join({"one"}, ", ") == "one");
    CHECK(join({"a", "b", "c"}, ", ") == "a, b, c");
    CHECK(join({"", ""}, "-") == "-");
    CHECK(join({"a", "b"}, "") == "ab");
}

TEST_CASE("join knows the final size") {
    const std::vector<std::string> parts(500, "a part that is not very short");
    const auto text = economical(1, [&] { return join(parts, "; "); });
    CHECK(text.size() == 500 * 29 + 499 * 2);
}

TEST_CASE("replace_all replaces every occurrence") {
    CHECK(replace_all("a cat and a cat", "cat", "dog") == "a dog and a dog");
    CHECK(replace_all("aaaa", "aa", "b") == "bb");
    CHECK(replace_all("aaa", "aa", "b") == "ba");
    CHECK(replace_all("abc", "x", "y") == "abc");
    CHECK(replace_all("", "x", "y") == "");
    CHECK(replace_all("x", "x", "") == "");
    CHECK(replace_all("abc", "", "-") == "abc");
    CHECK_MESSAGE(replace_all("a", "a", "aa") == "aa", "inserted text must not be searched again");
}

TEST_CASE("replace_all is economical, whether the text shrinks or grows") {
    std::string text, longer, shorter;
    for (int i = 0; i < 400; ++i) {
        text += "Dear {name}, ";
        longer += "Dear Maximiliane Alexandra von und zu Hohenstein, ";
        shorter += "Dear M, ";
    }
    const auto grown = economical(2, [&] { return replace_all(text, "{name}", "Maximiliane Alexandra von und zu Hohenstein"); });
    CHECK_MESSAGE((grown == longer), "the text is wrong");
    const auto shrunk = economical(2, [&] { return replace_all(text, "{name}", "M"); });
    CHECK_MESSAGE((shrunk == shorter), "the text is wrong");
}
