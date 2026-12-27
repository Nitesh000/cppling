// ray_sphere: solution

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
    // Each line leaves out its own letter: x uses y and z, y uses z and x, ...
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

inline Vec3 normalized(Vec3 v) {
    return (1 / std::sqrt(dot(v, v))) * v;
}

constexpr Vec3 reflect(Vec3 v, Vec3 normal) {
    // dot(v, normal) * normal is the part of v that goes into the wall. Taking it
    // away once makes the ball slide along the wall, twice makes it bounce.
    return v - 2 * dot(v, normal) * normal;
}

inline std::optional<Hit> hit_sphere(const Ray& ray, const Sphere& sphere) {
    const Vec3 oc = ray.origin - sphere.centre;
    const double a = dot(ray.direction, ray.direction);
    const double h = dot(oc, ray.direction);
    const double c = dot(oc, oc) - sphere.radius * sphere.radius;
    const double d = h * h - a * c;
    if (d < 0) return std::nullopt;

    // The smaller t first. If that is behind us, we may still be inside.
    const double root = std::sqrt(d);
    double t = (-h - root) / a;
    if (t <= min_t) t = (-h + root) / a;
    if (t <= min_t) return std::nullopt;

    const Vec3 point = ray.origin + t * ray.direction;
    // From the centre to the surface is exactly one radius, so no square root is
    // needed to bring this to length 1.
    return Hit{t, point, (1 / sphere.radius) * (point - sphere.centre)};
}
