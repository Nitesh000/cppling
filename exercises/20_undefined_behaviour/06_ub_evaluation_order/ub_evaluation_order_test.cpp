#include "ub_evaluation_order.hpp"

#include <doctest/doctest.h>

#include <functional>
#include <map>
#include <string>
#include <vector>

TEST_CASE("the adult has the lower ticket") {
    TicketMachine machine;
    Booking first = book(machine);
    CHECK(first.adult == 1);
    CHECK(first.child == 2);
    CHECK(book(machine).adult == 3);
}

TEST_CASE("names are numbered from 1") {
    std::map<std::string, int> numbers;
    CHECK(number_of(numbers, "Kim") == 1);
    CHECK(number_of(numbers, "Ali") == 2);
    CHECK(number_of(numbers, "Kim") == 1);
    CHECK(number_of(numbers, "Zoe") == 3);
}

TEST_CASE("everything moves to the left") {
    std::vector<int> values{1, 2, 3, 4};
    shift_left(values);
    CHECK(values == std::vector<int>{2, 3, 4, 0});
    std::vector<int> one{7};
    shift_left(one);
    CHECK(one == std::vector<int>{0});
    std::vector<int> none;
    shift_left(none);
    CHECK(none.empty());
}

TEST_CASE("one failure doesn't stop the others from being saved") {
    int saved = 0;
    auto good = [&] { ++saved; return true; };
    auto bad = [] { return false; };
    CHECK(save_all({good, good}));
    CHECK(saved == 2);
    CHECK_FALSE(save_all({good, bad, good, good}));
    CHECK_MESSAGE(saved == 5, "three more documents could have been saved");
    CHECK(save_all({}));
}
