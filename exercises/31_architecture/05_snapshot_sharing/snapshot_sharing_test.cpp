#include "snapshot_sharing.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

static Document book(int pages) {
    Document d;
    for (int i = 0; i < pages; ++i) d = d.with_new_page("page " + std::to_string(i));
    return d;
}

static std::string all(const Document& d) {
    std::string out;
    for (std::size_t i = 0; i < d.size(); ++i) out += d.page(i).text + "|";
    return out;
}

TEST_CASE("a new version doesn't touch the old one") {
    const Document v1 = book(3);
    const Document v2 = v1.with_page(1, "changed");
    const Document v3 = v2.without_page(0);
    const Document v4 = v3.with_new_page("end");
    CHECK(all(v1) == "page 0|page 1|page 2|");
    CHECK(all(v2) == "page 0|changed|page 2|");
    CHECK(all(v3) == "changed|page 2|");
    CHECK(all(v4) == "changed|page 2|end|");
}

TEST_CASE("a page that doesn't exist throws") {
    const Document d = book(2);
    CHECK_THROWS_AS((void)d.page(2), std::out_of_range);
    CHECK_THROWS_AS((void)d.with_page(2, "x"), std::out_of_range);
    CHECK_THROWS_AS((void)d.without_page(2), std::out_of_range);
    CHECK_THROWS_AS((void)Document().page(0), std::out_of_range);
}

TEST_CASE("a hundred versions of a book don't copy a single page") {
    Page::copies = 0;
    Document d = book(200);
    std::vector<Document> history{d};
    for (std::size_t i = 0; i < 100; ++i) {
        d = d.with_page(i, "edited");
        history.push_back(d);
    }
    d = d.without_page(5);
    CHECK_MESSAGE(Page::copies == 0, "pages that didn't change can be shared");
    CHECK(history.front().page(0).text == "page 0");
    CHECK(history.back().page(99).text == "edited");
    CHECK(d.size() == 199);
}

TEST_CASE("versions share the pages that are the same") {
    const Document v1 = book(3);
    const Document v2 = v1.with_page(1, "changed");
    CHECK_MESSAGE(&v1.page(0) == &v2.page(0), "page 0 is the same, so it should be in memory once");
    CHECK(&v1.page(2) == &v2.page(2));
    CHECK(&v1.page(1) != &v2.page(1));
    CHECK(&v1.without_page(0).page(0) == &v1.page(1));
}

TEST_CASE("shared pages live as long as somebody needs them") {
    Document v2;
    {
        const Document v1 = book(3);
        v2 = v1.with_page(0, "new");
    }
    CHECK(all(v2) == "new|page 1|page 2|");
}

TEST_CASE("nobody can change a page from the outside") {
    CHECK(std::is_same_v<decltype(std::declval<Document&>().page(0)), const Page&>);
    CHECK_MESSAGE(std::is_copy_assignable_v<Document>, "a Document is a normal value");
}
