#include "views_pipeline.hpp"

#include <doctest/doctest.h>

#include <map>
#include <string>
#include <vector>

namespace {
std::string text(const std::vector<int>& v) {
    std::string out;
    for (int n : v) out += (out.empty() ? "" : " ") + std::to_string(n);
    return out;
}
std::string text(const std::vector<std::string>& v) {
    std::string out;
    for (const auto& s : v) out += (out.empty() ? "" : " ") + s;
    return out;
}
}  // namespace

TEST_CASE("the first squares of wanted numbers") {
    CHECK(text(first_squares(3, [](int n) { return n % 2 == 0; })) == "4 16 36");
    CHECK(text(first_squares(4, [](int) { return true; })) == "1 4 9 16");
    CHECK(text(first_squares(0, [](int) { return true; })) == "");
}

TEST_CASE("it finds numbers that are far away") {
    CHECK(text(first_squares(2, [](int n) { return n % 10'000 == 0; })) == "100000000 400000000");
}

TEST_CASE("it stops asking soon after it has enough") {
    int asked = 0;
    const auto result = first_squares(5, [&](int) { return ++asked, true; });
    CAPTURE(asked);
    CHECK(result.size() == 5);
    CHECK_MESSAGE(asked <= 15, "five numbers were needed and all of them were fine. Why look at so many?");
}

TEST_CASE("products under the limit") {
    const std::map<std::string, int> prices{{"tea", 3}, {"cake", 5}, {"wine", 20}, {"bread", 4}};
    CHECK_MESSAGE(text(affordable(prices, 5)) == "bread cake tea", "a price equal to the limit is still fine");
    CHECK(text(affordable(prices, 2)) == "");
    CHECK(text(affordable({}, 100)) == "");
}

TEST_CASE("the newest messages come first") {
    const std::vector<std::string> log{"one", "two", "three", "four"};
    CHECK(text(newest(log, 2)) == "four three");
    CHECK_MESSAGE(text(newest(log, 10)) == "four three two one", "asking for more than there are is allowed");
    CHECK(text(newest(log, 0)) == "");
}

TEST_CASE("only the text between the marks") {
    CHECK(text(between_marks({"intro", "BEGIN", "a", "b", "END", "outro"})) == "a b");
    CHECK_MESSAGE(text(between_marks({"BEGIN", "a", "b"})) == "a b", "without END it goes on until the last line");
    CHECK_MESSAGE(text(between_marks({"a", "END", "b"})) == "", "there is no BEGIN");
    CHECK(text(between_marks({"BEGIN", "END", "x"})) == "");
    CHECK_MESSAGE(text(between_marks({"END", "BEGIN", "a", "END"})) == "a", "an END before BEGIN means nothing");
    CHECK(text(between_marks({"x", "BEGIN"})) == "");
    CHECK(text(between_marks({})) == "");
}
