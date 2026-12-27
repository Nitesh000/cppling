#include "budget_allocator.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <functional>
#include <limits>
#include <list>
#include <map>
#include <new>
#include <string>
#include <utility>
#include <vector>

namespace {
using Numbers = std::vector<int, BudgetAllocator<int>>;
}

TEST_CASE("the budget counts bytes, not elements") {
    Budget budget{.limit = 1000};
    BudgetAllocator<double> a(budget);
    double* p = a.allocate(10);
    CHECK(budget.used == 10 * sizeof(double));
    double* q = a.allocate(1);
    CHECK(budget.used == 11 * sizeof(double));
    a.deallocate(p, 10);
    CHECK(budget.used == sizeof(double));
    a.deallocate(q, 1);
    CHECK(budget.used == 0);
}

TEST_CASE("the whole budget can be used, and not one byte more") {
    Budget budget{.limit = 100};
    BudgetAllocator<char> a(budget);
    char* p = a.allocate(60);
    char* unexpected = nullptr;
    CHECK_THROWS_AS(unexpected = a.allocate(41), std::bad_alloc);
    if (unexpected) a.deallocate(unexpected, 41);
    CHECK(budget.used == 60);
    char* q = nullptr;
    CHECK_NOTHROW(q = a.allocate(40));
    CHECK(budget.used == 100);
    if (q) a.deallocate(q, 40);
    a.deallocate(p, 60);
}

TEST_CASE("a size that overflows is refused") {
    Budget budget{.limit = std::numeric_limits<std::size_t>::max(), .used = 0};
    BudgetAllocator<int> a(budget);
    const std::size_t n = std::numeric_limits<std::size_t>::max() / sizeof(int) + 2;  // n * sizeof(int) == 4 after the overflow
    CHECK_THROWS_AS(static_cast<void>(a.allocate(n)), std::bad_array_new_length);
    CHECK(budget.used == 0);
}

TEST_CASE("a vector works within its budget and survives when it is empty") {
    Budget budget{.limit = 4096};
    {
        Numbers v{BudgetAllocator<int>(budget)};
        v.reserve(100);
        CHECK(budget.used == 400);
        for (int i = 0; i < 100; ++i) v.push_back(i);
        bool refused = false;
        try {
            v.reserve(2000);
        } catch (const std::bad_alloc&) {
            refused = true;
        }
        CHECK_MESSAGE(refused, "8000 bytes don't fit in a budget of 4096");
        CHECK(v.size() == 100);
        CHECK(v[99] == 99);
    }
    CHECK_MESSAGE(budget.used == 0, "the vector is gone, so everything should have been given back");
}

TEST_CASE("containers with nodes convert the allocator, and still share the budget") {
    Budget budget{.limit = 100000};
    {
        std::list<int, BudgetAllocator<int>> l{BudgetAllocator<int>(budget)};
        l.push_back(1);
        l.push_back(2);
        const auto for_list = budget.used;
        CHECK_MESSAGE(for_list > 2 * sizeof(int), "a list node holds an int and two pointers");
        using Pair = std::pair<const int, double>;
        std::map<int, double, std::less<>, BudgetAllocator<Pair>> m{BudgetAllocator<Pair>(budget)};
        for (int i = 0; i < 10; ++i) m[i] = i;
        CHECK(budget.used >= for_list + 10 * sizeof(Pair));
        using Text = std::basic_string<char, std::char_traits<char>, BudgetAllocator<char>>;
        const auto before = budget.used;
        Text t(500, 'x', BudgetAllocator<char>(budget));
        CHECK(budget.used >= before + 500);
    }
    CHECK(budget.used == 0);
}

TEST_CASE("allocators are equal exactly if they share a budget") {
    Budget red, blue;
    BudgetAllocator<int> a(red), b(red), c(blue);
    CHECK(a == b);
    CHECK(a != c);
    CHECK(a == BudgetAllocator<char>(b));
    CHECK(BudgetAllocator<char>(c) != a);
}

TEST_CASE("moving between budgets keeps both correct") {
    Budget red{.limit = 1000}, blue{.limit = 1000};
    {
        Numbers target{BudgetAllocator<int>(blue)};
        {
            Numbers source({1, 2, 3, 4}, BudgetAllocator<int>(red));
            target = std::move(source);
        }
        CHECK(target == Numbers({1, 2, 3, 4}, BudgetAllocator<int>(blue)));
        CHECK_MESSAGE(red.used == 0, "the memory of the red vector was handed to the blue one");
        CHECK(blue.used == 16);
    }
    CHECK(red.used == 0);
    CHECK(blue.used == 0);
}
