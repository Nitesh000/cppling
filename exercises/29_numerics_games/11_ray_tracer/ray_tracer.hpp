#pragma once

#include "vec3.hpp"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

struct Ray {
    Vec3 origin;
    Vec3 direction;  // has length 1
};

struct Sphere {
    Vec3 centre;
    double radius = 1;
    Color color{1, 1, 1};
    double mirror = 0;  // 0: no reflection, 1: a perfect mirror
};

struct Scene {
    std::vector<Sphere> spheres;
    Vec3 to_light{0, 1, 0};  // towards the sun, has length 1
};

struct Hit {
    double t = 0;
    Vec3 point;
    Vec3 normal;  // has length 1, points out of the sphere
    const Sphere* sphere = nullptr;
};

struct Image {
    int width = 0;
    int height = 0;
    std::vector<Color> pixels;  // row by row, the top row first

    const Color& at(int x, int y) const {
        return pixels.at(static_cast<std::size_t>(y) * static_cast<std::size_t>(width) + static_cast<std::size_t>(x));
    }
};

std::string to_ppm(const Image& image);                             // part 1
Ray camera_ray(int x, int y, int width, int height);                // part 2
std::optional<Hit> closest_hit(const Scene& scene, const Ray& ray); // part 3
Color trace(const Scene& scene, const Ray& ray, int bounces);       // part 4
Image render(const Scene& scene, int width, int height);            // part 5
