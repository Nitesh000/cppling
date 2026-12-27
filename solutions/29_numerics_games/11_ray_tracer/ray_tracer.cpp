// ray_tracer: solution

#include "ray_tracer.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <format>
#include <iterator>
#include <optional>
#include <string>

namespace {
constexpr double min_t = 1e-6;

int to_byte(double c) { return static_cast<int>(std::lround(255 * std::clamp(c, 0.0, 1.0))); }

Color sky(const Ray& ray) {
    const double k = (ray.direction.y + 1) / 2;
    return (1 - k) * Color{1, 1, 1} + k * Color{0.5, 0.7, 1};
}
}  // namespace

std::string to_ppm(const Image& image) {
    // Real renderers also apply "gamma" here (about the square root), because screens
    // don't show brightness in a linear way.
    std::string out = std::format("P3\n{} {}\n255\n", image.width, image.height);
    for (const Color& c : image.pixels)
        std::format_to(std::back_inserter(out), "{} {} {}\n", to_byte(c.x), to_byte(c.y), to_byte(c.z));
    return out;
}

Ray camera_ray(int x, int y, int width, int height) {
    // + 0.5 for the centre of the pixel. Images count y downwards, the world upwards,
    // hence the minus. Shooting several rays through random points of each pixel and
    // taking the average gives smooth edges ("anti-aliasing").
    const double size = 2.0 / height;  // the size of a pixel in the window
    const double px = (x + 0.5 - width / 2.0) * size;
    const double py = -(y + 0.5 - height / 2.0) * size;
    return {{0, 0, 0}, normalized({px, py, -1})};
}

std::optional<Hit> closest_hit(const Scene& scene, const Ray& ray) {
    std::optional<Hit> best;
    for (const Sphere& s : scene.spheres) {
        // The direction has length 1, so a = 1 in the quadratic equation.
        const Vec3 oc = ray.origin - s.centre;
        const double h = dot(oc, ray.direction);
        const double d = h * h - (dot(oc, oc) - s.radius * s.radius);
        if (d < 0) continue;
        double t = -h - std::sqrt(d);
        if (t <= min_t) t = -h + std::sqrt(d);
        if (t <= min_t || (best && t >= best->t)) continue;
        const Vec3 point = ray.origin + t * ray.direction;
        best = Hit{t, point, (1 / s.radius) * (point - s.centre), &s};
    }
    // Every ray asks every sphere. With millions of triangles, a tree of boxes (BVH)
    // answers the same question with about 20 to 50 checks.
    return best;
}

Color trace(const Scene& scene, const Ray& ray, int bounces) {
    const auto hit = closest_hit(scene, ray);
    if (!hit) return sky(ray);

    // The flatter the light comes in, the darker the surface: Lambert's law.
    double brightness = 0.1;
    const double facing = dot(hit->normal, scene.to_light);
    if (facing > 0 && !closest_hit(scene, {hit->point, scene.to_light})) brightness += 0.9 * facing;
    const Color own = brightness * hit->sphere->color;

    const double m = hit->sphere->mirror;
    // The limit is needed: between two mirrors a ray would never stop.
    if (m <= 0 || bounces <= 0) return own;
    const Ray mirrored{hit->point, reflect(ray.direction, hit->normal)};
    return (1 - m) * own + m * trace(scene, mirrored, bounces - 1);
}

Image render(const Scene& scene, int width, int height) {
    Image image{width, height, {}};
    image.pixels.reserve(static_cast<std::size_t>(width) * static_cast<std::size_t>(height));
    // No pixel depends on another one, so this is easy to spread over all cores:
    // give each thread some rows.
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x) image.pixels.push_back(trace(scene, camera_ray(x, y, width, height), 5));
    return image;
}
