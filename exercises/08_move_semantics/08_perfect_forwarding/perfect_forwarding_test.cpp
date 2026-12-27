#include "perfect_forwarding.hpp"

#include <doctest/doctest.h>

#include <string>
#include <utility>

namespace {
struct Gift {
    Book book;
    std::string card;
    int* counter;
    Gift(Book b, std::string c, int& n) : book(std::move(b)), card(std::move(c)), counter(&n) { ++n; }
};

int first(const std::string& s) { return s.empty() ? 0 : s[0]; }
void bump(int& n) { ++n; }
int& same(int& n) { return n; }
std::string title_of(Book b) { return b.title; }

struct Reader {
    int calls = 0;
    int operator()(int pages) {
        ++calls;
        return pages;
    }
};
}  // namespace

TEST_CASE("add copies a variable once and leaves it alone") {
    Shelf shelf;
    Book mine("Dune");
    Book::copies = 0;
    shelf.add(mine);
    CHECK_MESSAGE(Book::copies == 1, "the shelf needs one copy, as I keep my book");
    CHECK_MESSAGE(mine.title == "Dune", "my own book was emptied, although I never said std::move");
    REQUIRE(shelf.books().size() == 1);
    CHECK(shelf.books()[0].title == "Dune");
}

TEST_CASE("add moves what may be moved") {
    Shelf shelf;
    Book mine("Dune");
    Book::copies = 0;
    shelf.add(std::move(mine));
    shelf.add(Book("Emma"));
    CHECK_MESSAGE(Book::copies == 0, "neither book is needed any more by the caller");
    REQUIRE(shelf.books().size() == 2);
    CHECK(shelf.books()[0].title == "Dune");
    CHECK(shelf.books()[1].title == "Emma");
}

TEST_CASE("build passes each argument on as it came") {
    int gifts = 0;
    Book kept("Dune");
    const std::string card = "Happy birthday";
    Book::copies = 0;
    auto a = build<Gift>(kept, card, gifts);
    CHECK_MESSAGE(Book::copies == 1, "`kept` is a variable: exactly one copy");
    CHECK_MESSAGE(kept.title == "Dune", "build emptied the caller's variable");
    CHECK_MESSAGE(gifts == 1, "the constructor takes int&, and it should get the caller's own number");
    CHECK(a->counter == &gifts);
    CHECK(a->card == "Happy birthday");

    Book::copies = 0;
    auto b = build<Gift>(Book("Emma"), "Bye", gifts);
    CHECK_MESSAGE(Book::copies == 0, "a temporary should be moved all the way");
    CHECK(b->book.title == "Emma");
    CHECK(gifts == 2);
}

TEST_CASE("traced calls functions of all kinds") {
    traced_calls = 0;
    CHECK(traced(first, "A") == 65);
    CHECK(traced([](int a, int b) { return a * b; }, 6, 7) == 42);
    CHECK(traced([] { return 1; }) == 1);
    CHECK(traced_calls == 3);
}

TEST_CASE("traced reaches the caller's variables") {
    int n = 1;
    traced(bump, n);
    CHECK_MESSAGE(n == 2, "bump takes int&, but it changed only a copy of n");
    Reader reader;
    CHECK(traced(reader, 5) == 5);
    CHECK_MESSAGE(reader.calls == 1, "the function object itself shouldn't be copied either");
}

TEST_CASE("traced returns references as references") {
    int n = 1;
    int& r = traced(same, n);
    const bool is_n = &r == &n;
    CHECK_MESSAGE(is_n, "same returns a reference to its argument, and that should be n itself");
}

TEST_CASE("traced moves temporaries") {
    Book mine("Dune");
    Book::copies = 0;
    CHECK(traced(title_of, Book("Emma")) == "Emma");
    CHECK(Book::copies == 0);
    CHECK(traced(title_of, mine) == "Dune");
    CHECK(Book::copies == 1);
    CHECK(mine.title == "Dune");
}
