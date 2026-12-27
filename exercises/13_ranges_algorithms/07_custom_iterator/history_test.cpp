#include "history.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <iterator>
#include <ranges>
#include <string>

namespace {
template <class H>
std::string visit(const H& history) {
    std::string out;
    int steps = 0;
    for (const auto& x : history) {
        if (++steps > 100) return out + " ... (this loop never ends)";
        out += x;
    }
    return out;
}
template <std::size_t N>
History<std::string, N> filled(const std::string& letters) {
    History<std::string, N> h;
    for (char c : letters) h.push(std::string(1, c));
    return h;
}
}  // namespace

TEST_CASE("an empty history has nothing to visit") {
    CHECK(visit(History<std::string, 4>{}) == "");
}

TEST_CASE("a history that isn't full yet is visited in order") {
    CHECK(visit(filled<4>("ABC")) == "ABC");
}

TEST_CASE("a full history is visited completely") {
    CHECK_MESSAGE(visit(filled<4>("ABCD")) == "ABCD", "begin and end must differ, although they point to the same slot");
}

TEST_CASE("the loop goes around the corner of the ring") {
    CHECK(visit(filled<4>("ABCDEF")) == "CDEF");
    CHECK(visit(filled<4>("ABCDEFGHI")) == "FGHI");
    CHECK(visit(filled<1>("ABC")) == "C");
}

TEST_CASE("the arrow reaches members") {
    const auto h = filled<3>("XYZ");
    REQUIRE(h.begin() != h.end());
    auto it = h.begin();
    ++it;
    CHECK(*it == "Y");
    CHECK(it->size() == 1);
    CHECK(it->front() == 'Y');
}

TEST_CASE("it++ returns the old position, ++it the new one") {
    const auto h = filled<3>("XYZ");
    REQUIRE(h.begin() != h.end());
    auto it = h.begin();
    CHECK_MESSAGE(*it++ == "X", "it++ must return a copy from before the step");
    CHECK(*it == "Y");
    CHECK(*++it == "Z");
}

TEST_CASE("equal positions are equal, others aren't") {
    const auto h = filled<3>("XYZ");
    CHECK(h.begin() == h.begin());
    CHECK(h.begin() != h.end());
    auto it = h.begin();
    ++it;
    CHECK(it != h.begin());
    ++it, ++it;
    CHECK(it == h.end());
}

TEST_CASE("iterators of two histories are different") {
    const auto a = filled<3>("XYZ");
    const auto b = filled<3>("XYZ");
    CHECK_MESSAGE(a.begin() != b.begin(), "the same position, but in another history");
}

TEST_CASE("it is a real forward iterator, so algorithms and views work") {
    using H = History<std::string, 4>;
    CHECK(std::forward_iterator<H::Iterator>);
    CHECK(std::ranges::forward_range<const H>);
    const auto h = filled<4>("ABCDEF");
    REQUIRE(h.begin() != h.end());
    CHECK(std::ranges::distance(h) == 4);
    CHECK(std::ranges::find(h, "E") != h.end());
    CHECK(std::ranges::find(h, "A") == h.end());
    std::string backwards;
    for (const auto& s : h | std::views::transform([](const std::string& s) { return s + s; })) backwards = s + backwards;
    CHECK(backwards == "FFEEDDCC");
}
