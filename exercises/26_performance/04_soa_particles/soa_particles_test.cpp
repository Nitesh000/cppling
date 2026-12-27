#include "soa_particles.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <span>
#include <vector>

namespace {
Particle numbered(int i) {
    auto f = float(i);
    return {.x = f, .y = 10 * f, .vx = 1 + f, .vy = -f, .mass = 100 + f, .id = 1000 + i};
}

Particles some(int n) {
    Particles p;
    for (int i = 0; i < n; ++i) p.add(numbered(i));
    return p;
}

void check_same(const Particle& got, const Particle& want) {
    CHECK(got.x == want.x);
    CHECK(got.y == want.y);
    CHECK(got.vx == want.vx);
    CHECK(got.vy == want.vy);
    CHECK(got.mass == want.mass);
    CHECK(got.id == want.id);
}

// Every column has the right length and agrees with get().
void check_columns(const Particles& p) {
    REQUIRE(p.xs().size() == p.size());
    REQUIRE(p.ys().size() == p.size());
    REQUIRE(p.vxs().size() == p.size());
    REQUIRE(p.vys().size() == p.size());
    REQUIRE(p.masses().size() == p.size());
    REQUIRE(p.ids().size() == p.size());
    for (std::size_t i = 0; i < p.size(); ++i) {
        CAPTURE(i);
        check_same({p.xs()[i], p.ys()[i], p.vxs()[i], p.vys()[i], p.masses()[i], p.ids()[i]}, p.get(i));
    }
}
}  // namespace

TEST_CASE("what goes in comes out") {
    Particles p;
    CHECK(p.size() == 0);
    p = some(5);
    REQUIRE(p.size() == 5);
    for (int i = 0; i < 5; ++i) check_same(p.get(std::size_t(i)), numbered(i));
}

TEST_CASE("the columns show every particle") {
    check_columns(some(0));
    check_columns(some(100));
}

TEST_CASE("step moves the particles, and the columns know it") {
    auto p = some(20);
    p.step(0.5f);
    CHECK(p.get(3).x == 3 + 4 * 0.5f);
    CHECK(p.get(3).y == 30 - 3 * 0.5f);
    CHECK(p.get(3).vx == 4);
    check_columns(p);
}

TEST_CASE("the last particle takes the place of a removed one, in all columns") {
    auto p = some(5);
    p.remove(1);
    REQUIRE(p.size() == 4);
    check_same(p.get(0), numbered(0));
    check_same(p.get(1), numbered(4));
    check_same(p.get(3), numbered(3));
    check_columns(p);
    p.remove(3);
    CHECK(p.size() == 3);
    check_same(p.get(2), numbered(2));
    check_columns(p);
    for (int i = 0; i < 3; ++i) p.remove(0);
    CHECK(p.size() == 0);
    p.add(numbered(9));
    check_same(p.get(0), numbered(9));
    check_columns(p);
}

TEST_CASE("the spans are views, not copies") {
    auto p = some(10);
    const auto xs = p.xs();
    REQUIRE(xs.size() == 10);
    const float before = xs[2];
    p.step(1);
    CHECK_MESSAGE(xs[2] != before, "after step, a span from earlier should see the new position. Is there a second copy of the data?");
    CHECK(p.xs().data() == xs.data());
}
