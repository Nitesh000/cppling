// ray_sphere: Where does the ray hit?
//
// Games, films and physics simulations ask the same question all the time: I look
// (or shoot) from here in that direction, what do I hit?
//
// A vector is three numbers: a position or a direction. The DOT PRODUCT
// a.x*b.x + a.y*b.y + a.z*b.z is the most useful tool:
//     dot(a, a)      the length of a, squared
//     dot(a, b)      0 if they are at a right angle, > 0 if they point roughly the
//                    same way, < 0 if they point against each other
//
// A ray is all points  origin + t * direction  for t > 0. A sphere is all points
// with distance r from its centre. Put the first into the second, and you get a
// quadratic equation for t. With `oc = origin - centre`:
//
//     a = dot(direction, direction)
//     h = dot(oc, direction)
//     c = dot(oc, oc) - r*r
//     d = h*h - a*c           d < 0: the ray misses
//     t = (-h ± sqrt(d)) / a
//
//            t1        t2
//     o ----->(--------)----->     you see t1, unless you are inside the sphere
//
// YOUR TASK: complete the functions.
//   - `cross`: the vector at right angles to both, (a.y*b.z - a.z*b.y, ...).
//   - `normalized`: the same direction with length 1.
//   - `reflect`: how a ball bounces off a wall. `normal` has length 1. The part of
//     v that goes into the wall is turned round, the rest stays.
//   - `hit_sphere`: the nearest hit with t > min_t, or nullopt. The direction may
//     have any length. The normal has length 1 and points out of the sphere.
//
// Check it:  ./cppling check ray_sphere
// Stuck?     ./cppling hint ray_sphere

#pragma once

#include <cmath>
#include <optional>

struct Vec3 {
    double x = 0, y = 0, z = 0;

    friend constexpr Vec3 operator+(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
    friend constexpr Vec3 operator-(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
    friend constexpr Vec3 operator*(double s, Vec3 v) { return {s * v.x, s * v.y, s * v.z}; }
};

constexpr double dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

struct Ray {
    Vec3 origin;
    Vec3 direction;
};

struct Sphere {
    Vec3 centre;
    double radius = 1;
};

struct Hit {
    double t = 0;
    Vec3 point;
    Vec3 normal;
};

// Hits closer than this are ignored. After a bounce, the new ray starts ON the
// sphere, and rounding errors would let it hit the same place again.
inline constexpr double min_t = 1e-6;

constexpr Vec3 cross(Vec3 a, Vec3 b) {
    (void)a, (void)b;
    return {};  // TODO
}

inline Vec3 normalized(Vec3 v) {
    return v;  // TODO
}

constexpr Vec3 reflect(Vec3 v, Vec3 normal) {
    (void)normal;
    return v;  // TODO
}

inline std::optional<Hit> hit_sphere(const Ray& ray, const Sphere& sphere) {
    (void)ray, (void)sphere;
    return std::nullopt;  // TODO
}
