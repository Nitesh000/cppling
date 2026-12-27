#include <doctest/doctest.h>

#include "exporters.hpp"

// This file has an Escaper too. It must not disturb anybody either.
namespace {
struct Escaper {
    std::string operator()(const std::string&) const { return "test"; }
};
}  // namespace

TEST_CASE("CSV cells are quoted") {
    CHECK(csv_line({"tea", "a \"fine\" pot"}) == R"("tea","a ""fine"" pot")");
    CHECK(csv_line({"a<b"}) == "\"a<b\"");
}

TEST_CASE("HTML cells can't contain tags") {
    CHECK(html_row({"tea", "<script>"}) == "<tr><td>tea</td><td>&lt;script&gt;</td></tr>");
    CHECK(html_row({"Tom & \"Jerry\""}) == "<tr><td>Tom &amp; \"Jerry\"</td></tr>");
}

TEST_CASE("this file still has its own Escaper") { CHECK(Escaper{}("x") == "test"); }
