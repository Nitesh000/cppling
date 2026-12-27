#include "type_erasure.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

// These types have no common base class.
namespace zoo {
struct Smiley {};
std::string draw_to_text(const Smiley&) { return ":-)"; }

struct Line {
    int length;
};
std::string draw_to_text(const Line& l) { return std::string(static_cast<std::size_t>(l.length), '-'); }

struct Counting {
    int id = 0;
    static inline int copies = 0;
    static inline int alive = 0;
    explicit Counting(int i) : id(i) { ++alive; }
    Counting(const Counting& o) : id(o.id) {
        ++copies;
        ++alive;
    }
    Counting(Counting&& o) noexcept : id(o.id) {
        o.id = -1;
        ++alive;
    }
    Counting& operator=(const Counting&) = default;
    ~Counting() { --alive; }
};
std::string draw_to_text(const Counting& c) { return "#" + std::to_string(c.id); }
}  // namespace zoo

TEST_CASE("different types in one vector") {
    std::vector<Drawable> picture;
    picture.push_back(zoo::Smiley{});
    picture.push_back(zoo::Line{4});
    picture.push_back(zoo::Counting{7});
    CHECK_MESSAGE(draw_all(picture) == ":-)\n----\n#7\n", "each object should be drawn by its own draw_to_text");
}

TEST_CASE("a copy is independent of the original") {
    Drawable a = zoo::Line{3};
    Drawable b = a;
    CHECK(b.draw() == "---");
    a = Drawable(zoo::Smiley{});
    CHECK(a.draw() == ":-)");
    CHECK_MESSAGE(b.draw() == "---", "b has its own object, whatever happens to a");
    a = b;
    CHECK(a.draw() == "---");
    CHECK(b.draw() == "---");
    const Drawable& same = a;
    a = same;
    CHECK_MESSAGE(a.draw() == "---", "assigning a Drawable to itself should change nothing");
}

TEST_CASE("the object is moved in, and copied only when the Drawable is copied") {
    zoo::Counting::copies = 0;
    Drawable a = zoo::Counting{1};
    CHECK(a.draw() == "#1");
    CHECK_MESSAGE(zoo::Counting::copies == 0, "a temporary needs no copy on its way into the Model");
    Drawable b = std::move(a);
    CHECK(b.draw() == "#1");
    CHECK_MESSAGE(zoo::Counting::copies == 0, "moving a Drawable only hands the pointer over");
    Drawable c = b;
    CHECK(c.draw() == "#1");
    CHECK_MESSAGE(zoo::Counting::copies == 1, "a copy of the Drawable is one copy of the object");
}

TEST_CASE("everything is cleaned up") {
    zoo::Counting::alive = 0;
    {
        std::vector<Drawable> v;
        for (int i = 0; i < 5; ++i) v.push_back(zoo::Counting{i});
        auto w = v;
        CHECK_MESSAGE(zoo::Counting::alive == 10, "five objects in each of the two vectors");
        v[0] = w[1];
        CHECK(v[0].draw() == "#1");
    }
    CHECK(zoo::Counting::alive == 0);
}
