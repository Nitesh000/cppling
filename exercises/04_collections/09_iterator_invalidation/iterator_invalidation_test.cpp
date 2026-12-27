#include "iterator_invalidation.hpp"

#include <doctest/doctest.h>

#include <map>
#include <string>
#include <vector>

namespace {

std::string show(const std::vector<std::string>& guests) {
    std::string text;
    for (const std::string& g : guests) text += g + "; ";
    return text;
}

std::string show(const std::map<int, int>& rooms) {
    std::string text;
    for (const auto& [room, nights] : rooms) text += std::to_string(room) + ":" + std::to_string(nights) + " ";
    return text;
}

}  // namespace

TEST_CASE("a cancelled guest is removed, the others stay in order") {
    std::vector<std::string> guests{"Ada", "Bob", "Eve", "Dan"};
    remove_cancelled(guests, "Bob");
    CHECK(show(guests) == "Ada; Eve; Dan; ");
}

TEST_CASE("two cancellations next to each other are both removed") {
    std::vector<std::string> guests{"Ada", "Bob", "Bob", "Bob", "Eve"};
    remove_cancelled(guests, "Bob");
    CHECK(show(guests) == "Ada; Eve; ");
}

TEST_CASE("the last guest can cancel too") {
    std::vector<std::string> guests{"Ada", "Bob"};
    remove_cancelled(guests, "Bob");
    CHECK(show(guests) == "Ada; ");
}

TEST_CASE("everybody or nobody cancels") {
    std::vector<std::string> guests{"Bob", "Bob"};
    remove_cancelled(guests, "Eve");
    CHECK(show(guests) == "Bob; Bob; ");
    remove_cancelled(guests, "Bob");
    CHECK(show(guests) == "");
    remove_cancelled(guests, "Bob");
    CHECK(show(guests) == "");
}

TEST_CASE("the first guest brings friends") {
    std::vector<std::string> guests{"Ada Lovelace, Countess", "Bob"};
    add_friends(guests, 3);
    CHECK(show(guests) ==
          "Ada Lovelace, Countess; Bob; friend of Ada Lovelace, Countess; friend of Ada Lovelace, Countess; "
          "friend of Ada Lovelace, Countess; ");
}

TEST_CASE("bringing no friends changes nothing") {
    std::vector<std::string> guests{"Ada"};
    add_friends(guests, 0);
    CHECK(show(guests) == "Ada; ");
}

TEST_CASE("rooms without nights are checked out") {
    std::map<int, int> rooms{{101, 0}, {102, 3}, {103, 0}, {104, 0}, {105, 1}};
    CHECK(check_out(rooms) == 3);
    CHECK(show(rooms) == "102:3 105:1 ");
}

TEST_CASE("all rooms, or no rooms, can be checked out") {
    std::map<int, int> rooms{{1, 0}, {2, 0}};
    CHECK(check_out(rooms) == 2);
    CHECK(rooms.empty());
    CHECK(check_out(rooms) == 0);
}
