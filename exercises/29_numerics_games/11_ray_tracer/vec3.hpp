#pragma once

#include <cmath>

struct Vec3 {
    double x = 0, y = 0, z = 0;

    friend constexpr Vec3 operator+(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
    friend constexpr Vec3 operator-(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
    friend constexpr Vec3 operator*(double s, Vec3 v) { return {s * v.x, s * v.y, s * v.z}; }
};

constexpr double dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 normalized(Vec3 v) { return (1 / std::sqrt(dot(v, v))) * v; }
constexpr Vec3 reflect(Vec3 v, Vec3 normal) { return v - 2 * dot(v, normal) * normal; }

using Color = Vec3;  // red, green, blue, each from 0 to 1
