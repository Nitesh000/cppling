#pragma once

struct Circle {
    double x = 0, y = 0, radius = 1;
};

inline long touch_checks = 0;  // for the tests: how often `touches` was called

// The expensive part. In a real game this would compare complicated shapes.
inline bool touches(const Circle& a, const Circle& b) {
    ++touch_checks;
    const double dx = a.x - b.x;
    const double dy = a.y - b.y;
    const double r = a.radius + b.radius;
    return dx * dx + dy * dy <= r * r;
}
