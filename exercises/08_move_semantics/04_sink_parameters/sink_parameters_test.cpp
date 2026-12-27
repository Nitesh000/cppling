#include "sink_parameters.hpp"

#include <doctest/doctest.h>

#include <utility>

namespace {
template <class F>
int copies_in(F f) {
    Text::copies = 0;
    f();
    return Text::copies;
}
}  // namespace

TEST_CASE("the address book works") {
    AddressBook book;
    CHECK(book.longest() == Text(""));
    CHECK(book.find("Ada") == nullptr);
    Contact ada("Ada", "ada@example.com");
    ada.add_tag("maths");
    book.add(ada);
    book.add(Contact("Grace Hopper", "grace@example.com"));
    book.add(Contact("Bob", "bob@example.com"));
    const Contact* found = book.find("Ada");
    REQUIRE(found != nullptr);
    CHECK(found->mail() == Text("ada@example.com"));
    CHECK(found->has_tag("maths"));
    CHECK_FALSE(found->has_tag("music"));
    CHECK(book.longest() == Text("Grace Hopper"));
    CHECK(ada.name() == Text("Ada"));
}

TEST_CASE("creating a contact") {
    Text name("Ada"), mail("ada@example.com");
    const int kept = copies_in([&] { Contact c(name, mail); });
    CHECK_MESSAGE(kept == 2, "the caller keeps both variables, so exactly one copy for each");
    CHECK(name == Text("Ada"));
    CHECK(mail == Text("ada@example.com"));

    const int temporaries = copies_in([] { Contact c("Ada", "ada@example.com"); });
    CHECK_MESSAGE(temporaries == 0, "temporaries can be moved into place");

    const int moved = copies_in([&] { Contact c(std::move(name), std::move(mail)); });
    CHECK_MESSAGE(moved == 0, "the caller gave both texts away");
}

TEST_CASE("adding a tag") {
    Contact c("Ada", "ada@example.com");
    Text tag("maths");
    CHECK_MESSAGE(copies_in([&] { c.add_tag(tag); }) == 1, "the caller keeps the variable: one copy");
    CHECK_MESSAGE(copies_in([&] { c.add_tag("music"); }) == 0, "a temporary needs no copy");
    CHECK_MESSAGE(copies_in([&] { c.add_tag(std::move(tag)); }) == 0, "a moved tag needs no copy");
    CHECK(c.has_tag("maths"));
    CHECK(c.has_tag("music"));
}

TEST_CASE("adding a contact to the book") {
    AddressBook book;
    Contact ada("Ada", "ada@example.com");
    CHECK_MESSAGE(copies_in([&] { book.add(ada); }) == 2, "one copy of the contact has two texts");
    CHECK_MESSAGE(copies_in([&] { book.add(std::move(ada)); }) == 0, "the contact was given away");
    CHECK(copies_in([&] { book.add(Contact("Bob", "bob@example.com")); }) == 0);
}

TEST_CASE("looking costs nothing") {
    AddressBook book;
    for (const char* n : {"Ada", "Grace Hopper", "Bob"}) {
        Contact c(n, "x@example.com");
        c.add_tag("a");
        c.add_tag("b");
        book.add(std::move(c));
    }
    const Text name("Bob"), tag("b");
    CHECK_MESSAGE(copies_in([&] { (void)book.find(name); }) == 0, "find only reads the names");
    CHECK_MESSAGE(copies_in([&] { (void)book.find("Bob")->has_tag(tag); }) == 0, "has_tag only reads the tags");
    CHECK_MESSAGE(copies_in([&] { (void)book.longest(); }) <= 1,
                  "longest may copy the winner for its result, but nothing else");
}
