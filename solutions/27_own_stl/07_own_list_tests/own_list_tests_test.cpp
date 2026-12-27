// own_list_tests: solution

#include "own_list.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

namespace {
using Values = std::vector<int>;

// Everything that must be true for every list, in one place. The walks have a limit: with a wrong pointer, a ring may
// never reach end(), and a test that hangs is much harder to understand than one that fails.
void expect(List<int>& list, const Values& want) {
    CHECK(list.size() == want.size());
    CHECK(list.empty() == want.empty());

    const std::size_t limit = want.size() + 5;
    Values forwards;
    for (auto it = list.begin(); it != list.end() && forwards.size() < limit; ++it) forwards.push_back(*it);
    CHECK(forwards == want);

    Values backwards;
    for (auto it = list.end(); it != list.begin() && backwards.size() < limit;) backwards.push_back(*--it);
    CHECK(backwards == Values(want.rbegin(), want.rend()));
}
}  // namespace

TEST_CASE("elements are added at both ends") {
    List<int> list;
    expect(list, {});
    list.push_back(2);
    expect(list, {2});
    list.push_back(3);
    list.push_front(1);
    expect(list, {1, 2, 3});
}

TEST_CASE("insert puts the value in front of the position and returns its place") {
    List<int> list{1, 3};
    auto it = list.insert(std::next(list.begin()), 2);
    CHECK(*it == 2);
    expect(list, {1, 2, 3});
    CHECK(*list.insert(list.begin(), 0) == 0);
    CHECK(*list.insert(list.end(), 4) == 4);
    expect(list, {0, 1, 2, 3, 4});
}

TEST_CASE("erase returns the position behind the element") {
    List<int> list{1, 2, 3, 4};
    auto it = list.erase(std::next(list.begin()));  // in the middle
    CHECK(*it == 3);
    expect(list, {1, 3, 4});
    it = list.erase(list.begin());  // at the front
    CHECK(*it == 3);
    expect(list, {3, 4});
    it = list.erase(std::next(list.begin()));  // at the end
    CHECK(it == list.end());
    expect(list, {3});
    list.erase(list.begin());
    expect(list, {});
    list.push_back(9);  // is the empty list still healthy?
    expect(list, {9});
}

TEST_CASE("copies are independent") {
    List<int> a{1, 2, 3};
    List<int> b = a;
    expect(b, {1, 2, 3});
    b.push_back(4);
    *b.begin() = 100;
    expect(a, {1, 2, 3});
    expect(b, {100, 2, 3, 4});
}

TEST_CASE("assignment replaces the old values") {
    List<int> a{1, 2, 3}, b{9};
    b = a;
    expect(b, {1, 2, 3});
    expect(a, {1, 2, 3});
    b = List<int>{};
    expect(b, {});
}

TEST_CASE("a moved-from list is empty and usable") {
    List<int> a{1, 2, 3};
    List<int> b = std::move(a);
    expect(b, {1, 2, 3});
    expect(a, {});
    a.push_back(7);
    expect(a, {7});
    expect(b, {1, 2, 3});
}

TEST_CASE("splice moves all elements to every kind of position") {
    for (int position : {0, 1, 2}) {
        CAPTURE(position);
        List<int> list{1, 2}, other{7, 8, 9};
        list.splice(std::next(list.begin(), position), other);
        Values want{1, 2};
        want.insert(want.begin() + position, {7, 8, 9});
        expect(list, want);
        expect(other, {});
        other.push_back(5);
        expect(other, {5});
        expect(list, want);
    }
    List<int> list{1}, empty;
    list.splice(list.begin(), empty);
    expect(list, {1});
    empty.splice(empty.end(), list);
    expect(empty, {1});
    expect(list, {});
}

TEST_CASE("clear") {
    List<std::string> list{"a text that is long enough for the heap", "b"};
    list.clear();
    CHECK(list.empty());
    list.push_back("c");
    CHECK(*list.begin() == "c");
}

// Another strong technique for containers: do thousands of random operations on your list and on a std::list, and compare
// the two after each step. The simple, trusted version is called a "model" or an "oracle".
