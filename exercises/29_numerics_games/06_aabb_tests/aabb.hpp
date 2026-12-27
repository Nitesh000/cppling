// Boxes for collisions. AABB means "axis-aligned bounding box": a box that is never
// rotated. y grows downwards, as on a screen.
#pragma once

#include <algorithm>
#include <cmath>
#include <optional>

struct Vec2 {
    double x = 0, y = 0;
    bool operator==(const Vec2&) const = default;
};

struct Box {
    double left = 0, top = 0, width = 0, height = 0;

    double right() const { return left + width; }
    double bottom() const { return top + height; }
};

// The left and top edges belong to the box, the right and bottom ones don't. So a
// point on the border between two tiles belongs to exactly one of them.
inline bool contains(const Box& b, Vec2 p) {
    return p.x >= b.left && p.x < b.right() && p.y >= b.top && p.y < b.bottom();
}

// Boxes that only touch don't overlap: you can stand on the floor.
inline bool overlaps(const Box& a, const Box& b) {
    return a.left < b.right() && b.left < a.right() && a.top < b.bottom() && b.top < a.bottom();
}

// The shortest way to move `a` so that it no longer overlaps `b`: only along x or
// only along y. On a tie: along x. nullopt if they don't overlap.
inline std::optional<Vec2> push_out(const Box& a, const Box& b) {
    if (!overlaps(a, b)) return std::nullopt;
    const double to_left = b.left - a.right();   // negative
    const double to_right = b.right() - a.left;  // positive
    const double to_top = b.top - a.bottom();    // negative
    const double to_bottom = b.bottom() - a.top; // positive
    const double x = -to_left < to_right ? to_left : to_right;
    const double y = -to_top < to_bottom ? to_top : to_bottom;
    if (std::abs(x) <= std::abs(y)) return Vec2{x, 0};
    return Vec2{0, y};
}
