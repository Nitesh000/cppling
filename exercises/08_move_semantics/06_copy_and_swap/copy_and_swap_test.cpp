#include "copy_and_swap.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <fstream>
#include <iterator>
#include <regex>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {
std::vector<int> values(const Row& r) {
    std::vector<int> out;
    for (std::size_t i = 0; i < r.size(); ++i) out.push_back(r[i]);
    return out;
}
using V = std::vector<int>;
}  // namespace

TEST_CASE("copies and moves work") {
    Row a{1, 2, 3};
    Row b;
    b = a;
    CHECK(values(b) == V{1, 2, 3});
    CHECK(values(a) == V{1, 2, 3});
    Row c{9};
    c = std::move(a);
    CHECK(values(c) == V{1, 2, 3});
    c = Row{4, 5};
    CHECK(values(c) == V{4, 5});
    const Row& same = c;
    c = same;
    CHECK(values(c) == V{4, 5});
    Row d;
    c = d;
    CHECK(c.size() == 0);
}

TEST_CASE("an assignment that fails changes nothing") {
    const Row source{10, 20, 30, 40};
    for (int nth = 1; nth <= 4; ++nth) {
        CAPTURE(nth);
        Row target{1, 2};
        Cell::fail_at = nth;
        CHECK_THROWS_AS(target = source, std::runtime_error);
        Cell::fail_at = -1;
        CHECK_MESSAGE((values(target) == V{1, 2}), "the copy failed at cell " << nth << ", so the old content should still be there");
        CHECK(values(source) == V{10, 20, 30, 40});
    }
}

TEST_CASE("swap exchanges two rows and can't fail") {
    Row a{1, 2, 3}, b{7};
    using std::swap;
    Cell::fail_at = 1;
    swap(a, b);
    CHECK_MESSAGE(Cell::fail_at == 1, "swap copied a cell. It should exchange the pointers only");
    Cell::fail_at = -1;
    CHECK(values(a) == V{7});
    CHECK(values(b) == V{1, 2, 3});
    CHECK_MESSAGE(noexcept(swap(a, b)), "swap should be marked noexcept");
}

TEST_CASE("a temporary is moved, not copied") {
    Row a{1};
    Row b{5, 6, 7};
    Cell::fail_at = 1;
    CHECK_NOTHROW(a = std::move(b));
    Cell::fail_at = -1;
    CHECK(values(a) == V{5, 6, 7});
}

TEST_CASE("Row has its own swap and a single assignment operator") {
    std::ifstream in("copy_and_swap.hpp");
    std::string code;
    for (std::string line; std::getline(in, line);) code += line.substr(0, line.find("//")) + "\n";
    const std::regex assignment(R"(operator\s*=\s*\()");
    const auto n = std::distance(std::sregex_iterator(code.begin(), code.end(), assignment), std::sregex_iterator());
    CHECK_MESSAGE(n == 1, "one assignment operator, taking its parameter by value, does the work of both");
    CHECK_MESSAGE(std::regex_search(code, std::regex(R"(friend\s+(constexpr\s+)?void\s+swap\s*\(\s*Row\s*&)")),
                  "Row should have a friend function `void swap(Row& a, Row& b) noexcept`");
}
