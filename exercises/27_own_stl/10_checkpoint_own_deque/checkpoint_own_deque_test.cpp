#include "checkpoint_own_deque.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cstddef>
#include <deque>
#include <iterator>
#include <memory>
#include <numeric>
#include <queue>
#include <random>
#include <ranges>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "tracked.hpp"

namespace {
using Ints = std::vector<int>;

struct Checked {
    Checked() { Tracked::reset(); }
    ~Checked() {
        CHECK_MESSAGE(Tracked::alive == 0, "objects were created but never destroyed, or destroyed more often than created");
        CHECK_MESSAGE(Tracked::misuse == 0, "raw memory was used as if there were an object in it");
    }
};

Ints values(const Deque<int>& d) {
    Ints r;
    for (std::size_t i = 0; i < d.size(); ++i) r.push_back(d[i]);
    return r;
}
Ints values(const Deque<Tracked>& d) {
    Ints r;
    for (std::size_t i = 0; i < d.size(); ++i) r.push_back(d[i].value);
    return r;
}

// A deque whose elements run over the end of the block: 0, 1, ..., n-1.
template <class T>
Deque<T> wrapped(int n) {
    Deque<T> d;
    for (int i = n / 2; i < n; ++i) d.emplace_back(i);
    for (int i = n / 2 - 1; i >= 0; --i) d.emplace_front(i);
    return d;
}

// The tests of part 3 are templates, so that parts 1 and 2 can be tested while the iterator is unfinished.
template <class D>
constexpr bool finished = std::random_access_iterator<typename D::iterator> && std::random_access_iterator<typename D::const_iterator> &&
                          std::is_convertible_v<typename D::iterator, typename D::const_iterator>;

template <class D, class F>
void with_iterators(F test) {
    if constexpr (finished<D>)
        test(std::type_identity<D>{});
    else
        FAIL("the iterator isn't complete yet. Put static_assert(std::random_access_iterator<Deque<int>::iterator>); at the end of your file: the compiler then says what is missing");
}
}  // namespace

TEST_CASE("1: elements are added at both ends") {
    Deque<int> d;
    CHECK(d.empty());
    d.push_back(1);
    d.push_back(2);
    d.push_front(0);
    d.push_front(-1);
    CHECK(values(d) == Ints{-1, 0, 1, 2});
    CHECK(d.front() == -1);
    CHECK(d.back() == 2);
    d.pop_front();
    d.pop_back();
    CHECK(values(d) == Ints{0, 1});
}

TEST_CASE("1: a queue moves around the ring without growing") {
    Deque<int> d;
    for (int i = 0; i < 5; ++i) d.push_back(i);
    for (int i = 5; i < 10; ++i) {
        d.push_back(i);
        d.pop_front();
    }
    const auto capacity = d.capacity();
    for (int i = 10; i < 1000; ++i) {
        d.push_back(i);
        d.pop_front();
        REQUIRE(d.front() == i - 4);
    }
    CHECK_MESSAGE(d.capacity() == capacity, "freed slots at the front should be used again");
}

TEST_CASE("1: the block doubles") {
    Deque<int> d;
    int changes = 0;
    for (int i = 0; i < 5000; ++i) {
        const auto before = d.capacity();
        i % 2 ? d.push_back(i) : d.push_front(i);
        changes += d.capacity() != before;
    }
    CHECK_MESSAGE(changes <= 15, "5000 elements needed " << changes << " new blocks");
}

TEST_CASE("1: it agrees with std::deque over a long random life") {
    Deque<int> d;
    std::deque<int> model;
    std::mt19937 random(5);
    for (int step = 0; step < 20000; ++step) {
        switch (random() % 9) {
            case 0: case 1: case 2: d.push_back(step); model.push_back(step); break;
            case 3: case 4: d.push_front(step); model.push_front(step); break;
            case 5: case 6: if (!model.empty()) { d.pop_front(); model.pop_front(); } break;
            default: if (!model.empty()) { d.pop_back(); model.pop_back(); } break;
        }
        REQUIRE(d.size() == model.size());
        if (step % 100 == 0) REQUIRE(values(d) == Ints(model.begin(), model.end()));
        if (step % 5000 == 4999) {
            d.clear();
            model.clear();
        }
    }
}

TEST_CASE("1: objects exist only where elements are") {
    Checked c;
    auto d = wrapped<Tracked>(20);
    CHECK(Tracked::alive == 20);
    CHECK_MESSAGE(Tracked::copies == 0, "growing should move the elements");
    d.pop_back();
    d.pop_front();
    CHECK(Tracked::alive == 18);
    d.clear();
    CHECK(Tracked::alive == 0);
    d.emplace_front(1);
    CHECK(values(d) == Ints{1});
}

TEST_CASE("1: a failure changes nothing") {
    Checked c;
    for (int n : {0, 7, 8, 16}) {
        CAPTURE(n);
        auto d = wrapped<Tracked>(n);
        const auto before = values(d);
        const Tracked extra(99);
        for (int extra_room = 0; extra_room < 2; ++extra_room) {
            Tracked::copies_left = 0;
            CHECK_THROWS_AS(d.push_back(extra), std::runtime_error);
            CHECK_THROWS_AS(d.push_front(extra), std::runtime_error);
            Tracked::copies_left = -1;
            CHECK(values(d) == before);
            d.push_back(extra);  // makes room for the second round
            d.pop_back();
        }
    }
}

TEST_CASE("1: an element of the deque itself can be added") {
    Deque<std::string> d{"a text that is long enough to live on the heap"};
    for (int i = 0; i < 20; ++i) {
        d.push_back(d[0]);
        d.push_front(d[0]);
        REQUIRE(d.front() == d.back());
        REQUIRE(d.front().starts_with("a text"));
    }
}

TEST_CASE("2: copies are independent") {
    Checked c;
    auto a = wrapped<Tracked>(10);
    Deque<Tracked> b = a;
    CHECK(values(b) == values(a));
    b[0].value = 77;
    b.pop_back();
    CHECK(values(a) == Ints{0, 1, 2, 3, 4, 5, 6, 7, 8, 9});
    b = a;
    CHECK(values(b) == values(a));
    const auto& same = b;
    b = same;
    CHECK(values(b) == values(a));
}

TEST_CASE("2: a copy that fails leaks nothing, and assignment keeps the old value") {
    Checked c;
    const auto a = wrapped<Tracked>(10);
    auto b = wrapped<Tracked>(3);
    Tracked::copies_left = 4;
    CHECK_THROWS_AS(Deque<Tracked>{std::as_const(a)}, std::runtime_error);
    CHECK(Tracked::alive == 13);
    Tracked::copies_left = 4;
    CHECK_THROWS_AS(b = a, std::runtime_error);
    CHECK(values(b) == Ints{0, 1, 2});
}

TEST_CASE("2: moving touches no element") {
    CHECK(std::is_nothrow_move_constructible_v<Deque<Tracked>>);
    CHECK(std::is_nothrow_move_assignable_v<Deque<Tracked>>);
    Checked c;
    auto a = wrapped<Tracked>(10);
    auto target = wrapped<Tracked>(3);
    Tracked::moves = Tracked::copies = 0;
    auto b = std::move(a);
    CHECK(b.size() == 10);
    CHECK(a.size() == 0);
    target = std::move(b);
    CHECK(Tracked::moves + Tracked::copies == 0);
    CHECK(values(target) == Ints{0, 1, 2, 3, 4, 5, 6, 7, 8, 9});
    a.emplace_back(1);
    CHECK_MESSAGE(values(a) == Ints{1}, "a moved-from deque is empty, but still usable");
}

TEST_CASE("2: elements that can only be moved") {
    Deque<std::unique_ptr<int>> d;
    for (int i = 0; i < 20; ++i) d.push_front(std::make_unique<int>(i));
    REQUIRE(d.size() == 20);
    CHECK(*d.front() == 19);
    CHECK(*d.back() == 0);
}

TEST_CASE("3: iterators can walk and jump") {
    with_iterators<Deque<int>>([]<class D>(std::type_identity<D>) {
        D d = wrapped<int>(10);
        auto it = d.begin();
        CHECK(*it++ == 0);
        CHECK(*it == 1);
        CHECK(*++it == 2);
        CHECK(*it-- == 2);
        CHECK(*--it == 0);
        it += 7;
        CHECK(*it == 7);
        it -= 3;
        CHECK(*it == 4);
        CHECK(*(it + 2) == 6);
        CHECK(*(2 + it) == 6);
        CHECK(*(it - 4) == 0);
        CHECK(it[5] == 9);
        CHECK(it[-1] == 3);
        CHECK(d.end() - d.begin() == 10);
        CHECK(d.begin() - it == -4);
        CHECK(d.begin() < it);
        CHECK(it <= it);
        CHECK(d.end() > it);
        *it = 40;
        CHECK(d[4] == 40);
        typename D::const_iterator fixed = it;
        CHECK(*fixed == 40);
        CHECK(fixed == it);
        CHECK(std::is_same_v<decltype(*fixed), const int&>);
        CHECK_FALSE_MESSAGE((std::is_convertible_v<typename D::const_iterator, typename D::iterator>), "that would allow changing a const deque");
    });
}

TEST_CASE("3: operator-> reaches the members") {
    with_iterators<Deque<std::string>>([]<class D>(std::type_identity<D>) {
        D d{"one", "three"};
        auto it = d.begin();
        if constexpr (requires { it->size(); })
            CHECK((it + 1)->size() == 5);
        else
            FAIL("the iterator has no operator->");
    });
}

TEST_CASE("3: the standard algorithms work") {
    with_iterators<Deque<int>>([]<class D>(std::type_identity<D>) {
        D d = wrapped<int>(100);
        std::mt19937 random(3);
        std::ranges::shuffle(d, random);
        CHECK_FALSE(std::ranges::is_sorted(d));
        std::ranges::sort(d);
        CHECK(std::ranges::is_sorted(d));
        CHECK(d[42] == 42);
        std::sort(d.begin(), d.end(), std::greater<>{});
        CHECK(d.front() == 99);
        const D& view = d;
        CHECK(std::accumulate(view.begin(), view.end(), 0) == 4950);
        CHECK(std::ranges::find(view, 90) - view.begin() == 9);
        Ints even;
        for (int x : view | std::views::reverse | std::views::filter([](int x) { return x % 2 == 0; }) | std::views::take(3)) even.push_back(x);
        CHECK(even == Ints{0, 2, 4});
    });
}

TEST_CASE("4: equality looks at the elements") {
    Deque<int> plain;
    for (int i = 0; i < 10; ++i) plain.push_back(i);
    auto ring = wrapped<int>(10);
    CHECK((plain == ring));
    ring[9] = 0;
    CHECK_FALSE((plain == ring));
    ring.pop_back();
    CHECK_FALSE((plain == ring));
    CHECK((Deque<int>{} == Deque<int>{}));
}

TEST_CASE("4: std::queue accepts it as its container") {
    std::queue<int, Deque<int>> q;
    for (int i = 0; i < 10; ++i) q.push(i);
    q.pop();
    CHECK(q.front() == 1);
    CHECK(q.back() == 9);
    CHECK(q.size() == 9);
}
