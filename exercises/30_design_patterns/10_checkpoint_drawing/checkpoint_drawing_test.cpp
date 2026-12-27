#include "checkpoint_drawing.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <map>
#include <random>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

static std::string text(int id, const Shape& s) {
    if (auto* c = std::get_if<Circle>(&s))
        return std::to_string(id) + ":c" + std::to_string(c->x) + "," + std::to_string(c->y) + "," + std::to_string(c->r);
    auto& r = std::get<Rect>(s);
    return std::to_string(id) + ":r" + std::to_string(r.x) + "," + std::to_string(r.y) + "," + std::to_string(r.w) + "," + std::to_string(r.h);
}

TEST_CASE("step 1: shapes are read from text") {
    CHECK((parse_shape("circle 1 -2 5") == Shape(Circle{1, -2, 5})));
    CHECK((parse_shape("rect 1 2 30 40") == Shape(Rect{1, 2, 30, 40})));
    CHECK((parse_shape("  rect  1 2   3 4  ") == Shape(Rect{1, 2, 3, 4})));
}

TEST_CASE("step 1: nonsense is refused") {
    for (const char* bad : {"", "circle", "circle 1 2", "circle 1 2 x", "circle 1 2 0", "circle 1 2 -3", "circle 1 2 3 4", "rect 1 2 3",
                            "rect 1 2 0 4", "rect 1 2 3 -4", "rect 1 2 3 4 px", "Circle 1 2 3", "star 1 2 3"}) {
        CAPTURE(bad);
        CHECK_THROWS_AS(parse_shape(bad), std::invalid_argument);
    }
}

TEST_CASE("step 2: area and moved") {
    CHECK(area(Circle{9, 9, 10}) == 300);
    CHECK(area(Rect{9, 9, 3, 4}) == 12);
    CHECK_MESSAGE(area(Rect{0, 0, 100'000, 100'000}) == 10'000'000'000L, "a big area doesn't fit into an int");
    CHECK((moved(Circle{1, 2, 3}, 10, -10) == Shape(Circle{11, -8, 3})));
    CHECK((moved(Rect{1, 2, 3, 4}, 10, -10) == Shape(Rect{11, -8, 3, 4})));
}

TEST_CASE("step 3: add, move and remove with undo and redo") {
    Drawing d;
    CHECK(d.add(Circle{0, 0, 1}) == 1);
    CHECK(d.add(Rect{0, 0, 2, 2}) == 2);
    CHECK(d.move(1, 5, 5));
    CHECK(d.remove(2));
    CHECK(d.render(text) == "1:c5,5,1\n");
    CHECK(d.undo());
    CHECK(d.render(text) == "1:c5,5,1\n2:r0,0,2,2\n");
    CHECK(d.undo());
    CHECK(d.render(text) == "1:c0,0,1\n2:r0,0,2,2\n");
    CHECK(d.undo());
    CHECK(d.undo());
    CHECK(d.shapes().empty());
    CHECK_FALSE(d.undo());
    while (d.redo()) {}
    CHECK(d.render(text) == "1:c5,5,1\n");
}

TEST_CASE("step 3: ids are never used again") {
    Drawing d;
    d.add(Circle{0, 0, 1});
    d.undo();
    CHECK_MESSAGE(d.add(Circle{0, 0, 2}) == 2, "id 1 existed once, somebody may still remember it");
    CHECK_FALSE_MESSAGE(d.redo(), "a new change clears the redo list");
    d.undo();
    d.redo();
    CHECK(d.render(text) == "2:c0,0,2\n");
}

TEST_CASE("step 3: unknown ids change nothing") {
    Drawing d;
    d.add(Circle{0, 0, 1});
    d.undo();
    CHECK_FALSE(d.remove(1));
    CHECK_FALSE(d.move(7, 1, 1));
    CHECK_MESSAGE(d.redo(), "refused changes must not clear the redo list");
    CHECK(d.undo());
    CHECK_FALSE_MESSAGE(d.undo(), "refused changes are not steps");
}

TEST_CASE("step 4: listeners hear about every change") {
    Drawing d;
    std::string log, second;
    d.on_change([&](const std::string& s) { log += s + ";"; });
    d.on_change([&](const std::string& s) { second += s + ";"; });
    d.add(Circle{0, 0, 1});
    d.move(1, 1, 1);
    d.remove(1);
    d.remove(1);
    CHECK(log == "added 1;moved 1;removed 1;");
    log.clear();
    d.undo();
    d.undo();
    d.undo();
    d.undo();
    CHECK(log == "added 1;moved 1;removed 1;");
    log.clear();
    d.redo();
    CHECK(log == "added 1;");
    CHECK(second == "added 1;moved 1;removed 1;added 1;moved 1;removed 1;added 1;");
}

TEST_CASE("step 4: a listener sees the new state and may use the drawing") {
    Drawing d;
    std::vector<std::size_t> sizes;
    d.on_change([&](const std::string&) {
        sizes.push_back(d.shapes().size());
        // Keeps the drawing small: never more than two shapes.
        if (d.shapes().size() > 2) d.remove(d.shapes().begin()->first);
    });
    for (int i = 1; i <= 4; ++i) d.add(Circle{0, 0, i});
    CHECK(d.render(text) == "3:c0,0,3\n4:c0,0,4\n");
    CHECK(sizes == std::vector<std::size_t>{1, 2, 3, 2, 3, 2});
    d.undo();
    CHECK_MESSAGE(d.shapes().size() == 2, "undo brought shape 2 back, and the listener removed it again");
}

TEST_CASE("step 5: the renderer decides how it looks") {
    Drawing d;
    d.add(Rect{0, 0, 2, 3});
    d.add(Circle{0, 0, 1});
    CHECK(d.render([](int, const Shape& s) { return std::to_string(area(s)); }) == "6\n3\n");
}

TEST_CASE("all together: 500 random changes, all the way back and forth") {
    std::mt19937 rng(3);
    Drawing d;
    for (int i = 0; i < 500; ++i) {
        const int id = 1 + static_cast<int>(rng() % 200);
        switch (rng() % 8) {
            case 0: d.remove(id); break;
            case 1: d.move(id, static_cast<int>(rng() % 9), 1); break;
            case 2: d.undo(); break;
            default: d.add(Circle{0, 0, i + 1});
        }
    }
    while (d.redo()) {}
    const std::string latest = d.render(text);
    int steps = 0;
    while (d.undo()) ++steps;
    CHECK(d.shapes().empty());
    while (d.redo()) --steps;
    CHECK(steps == 0);
    CHECK(d.render(text) == latest);
    CHECK(latest.size() > 100);
}
