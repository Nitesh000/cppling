#include "phone_book.hpp"

#include <doctest/doctest.h>

#include <map>
#include <string>
#include <vector>

namespace {

std::string show(const PhoneBook& book) {
    std::string text;
    for (const auto& [name, number] : book) text += name + "=" + number + " ";
    return text;
}

std::string show(const std::map<std::string, int>& counts) {
    std::string text;
    for (const auto& [word, count] : counts) text += word + "=" + std::to_string(count) + " ";
    return text;
}

std::string show(const std::map<std::string, std::vector<std::string>>& groups) {
    std::string text;
    for (const auto& [number, names] : groups) {
        text += number + "=";
        for (const std::string& name : names) text += name + ",";
        text += " ";
    }
    return text;
}

}  // namespace

TEST_CASE("look_up finds a number") {
    const PhoneBook book{{"Ada", "555-01"}, {"Bob", "555-02"}};
    CHECK(look_up(book, "Ada") == "555-01");
    CHECK(look_up(book, "Bob") == "555-02");
}

TEST_CASE("look_up says unknown for a missing person") {
    CHECK(look_up({{"Ada", "555-01"}}, "Eve") == "unknown");
    CHECK(look_up({}, "Ada") == "unknown");
}

TEST_CASE("an entry with an empty number is not a missing entry") {
    CHECK(look_up({{"Ada", ""}}, "Ada") == "");
}

TEST_CASE("rename_entry moves the number to the new name") {
    PhoneBook book{{"Ada", "555-01"}, {"Bob", "555-02"}};
    CHECK(rename_entry(book, "Ada", "Countess"));
    CHECK(show(book) == "Bob=555-02 Countess=555-01 ");
}

TEST_CASE("renaming somebody who isn't there changes nothing") {
    PhoneBook book{{"Ada", "555-01"}};
    CHECK_FALSE(rename_entry(book, "Eve", "Mallory"));
    CHECK(show(book) == "Ada=555-01 ");
}

TEST_CASE("renaming never overwrites another person") {
    PhoneBook book{{"Ada", "555-01"}, {"Bob", "555-02"}};
    CHECK_FALSE(rename_entry(book, "Ada", "Bob"));
    CHECK(show(book) == "Ada=555-01 Bob=555-02 ");
}

TEST_CASE("count_words counts every word") {
    CHECK(show(count_words({"tea", "milk", "tea", "tea"})) == "milk=1 tea=3 ");
    CHECK(show(count_words({})) == "");
}

TEST_CASE("by_number groups the names that share a number") {
    const PhoneBook book{{"Cat", "1"}, {"Ada", "1"}, {"Bob", "2"}};
    CHECK(show(by_number(book)) == "1=Ada,Cat, 2=Bob, ");
    CHECK(show(by_number({})) == "");
}
