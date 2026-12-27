#include "variant_visit.hpp"

#include <doctest/doctest.h>

#include <vector>

TEST_CASE("each event has its own description") {
    CHECK(describe(KeyPress{'a'}) == "key a");
    CHECK(describe(Click{3, 4}) == "click at 3,4");
    CHECK(describe(Resize{800, 600}) == "resize to 800x600");
    CHECK(describe(Quit{}) == "quit");
}

TEST_CASE("keys write text, and < deletes") {
    State s;
    apply(s, KeyPress{'<'});
    CHECK_MESSAGE(s.text == "", "there was nothing to delete, and that is fine");
    for (char c : {'h', 'i', 'x', '<', '!'}) apply(s, KeyPress{c});
    CHECK(s.text == "hi!");
}

TEST_CASE("only clicks inside the window count") {
    State s;
    s.width = 10;
    s.height = 5;
    for (Click c : {Click{0, 0}, Click{9, 4}, Click{10, 4}, Click{9, 5}, Click{-1, 0}, Click{0, -1}}) apply(s, c);
    REQUIRE_MESSAGE(s.clicks.size() == 2, "a window of width 10 has the columns 0 to 9");
    CHECK(s.clicks[0] == Click{0, 0});
    CHECK(s.clicks[1] == Click{9, 4});
}

TEST_CASE("resizing forgets the clicks that are outside now") {
    State s;
    for (Click c : {Click{1, 1}, Click{100, 1}, Click{1, 100}, Click{49, 49}, Click{50, 1}}) apply(s, c);
    apply(s, Resize{50, 50});
    CHECK(s.width == 50);
    CHECK(s.height == 50);
    REQUIRE(s.clicks.size() == 2);
    CHECK(s.clicks[0] == Click{1, 1});
    CHECK(s.clicks[1] == Click{49, 49});
    apply(s, Click{60, 1});
    CHECK_MESSAGE(s.clicks.size() == 2, "new clicks must respect the new size");
}

TEST_CASE("after quit nothing happens any more") {
    State s;
    apply(s, KeyPress{'a'});
    apply(s, Quit{});
    CHECK_FALSE(s.running);
    apply(s, KeyPress{'b'});
    apply(s, Click{1, 1});
    apply(s, Resize{1, 1});
    CHECK(s.text == "a");
    CHECK(s.clicks.empty());
    CHECK(s.width == 640);
}

TEST_CASE("count_clicks counts only clicks") {
    CHECK(count_clicks({}) == 0);
    CHECK(count_clicks({Click{1, 1}, Quit{}, Click{-5, 0}, KeyPress{'c'}, Resize{1, 1}}) == 2);
}
