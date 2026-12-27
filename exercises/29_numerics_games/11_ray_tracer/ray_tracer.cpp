// ray_tracer: Checkpoint: paint with light
//
// A ray tracer makes pictures by following light backwards. For each pixel, it sends
// a ray from the camera into the world and asks: what do I hit, and how bright is it
// there? Animated films are made this way.
//
//              sun
//               \  (is something in the way? then it is shadow)
//     camera     \
//       o----|----(  )----> mirror: follow the reflected ray
//          pixel  sphere
//
// YOUR TASK: ray_tracer.hpp and vec3.hpp have the types. Work part by part.
//
//   Part 1, `to_ppm`: PPM is the simplest image format, plain text. First the line
//     "P3", then "width height", then "255", and then each pixel on its own line as
//     "r g b". A colour from 0 to 1 becomes a whole number from 0 to 255, rounded to
//     the nearest. Colours outside are cut off first.
//   Part 2, `camera_ray`: the camera is at (0, 0, 0) and looks along -z. The image is
//     a window at z = -1. Its height is 2 (y from +1 at the top to -1), its width is
//     2 * width / height, centred. The ray goes through the CENTRE of the pixel.
//   Part 3, `closest_hit`: the nearest hit with t > 1e-6, over all spheres.
//   Part 4, `trace`: the colour that a ray sees.
//     - Nothing hit: the sky. With k = (direction.y + 1) / 2, mix white and
//       (0.5, 0.7, 1): (1 - k) * white + k * blue.
//     - Brightness on a sphere: 0.1, plus 0.9 * dot(normal, to_light) if that is
//       positive and no other sphere is between the point and the sun.
//     - own = brightness * color. If the sphere has a mirror value m > 0 and
//       bounces > 0: (1 - m) * own + m * (what the reflected ray sees, with one
//       bounce less). Otherwise just own.
//   Part 5, `render`: trace every pixel, with 5 bounces.
//
// Then make your own picture! Write to_ppm(render(scene, 800, 600)) into a file with
// the ending .ppm. Many image viewers can open it.
//
// Check it:  ./cppling check ray_tracer
// Stuck?     ./cppling hint ray_tracer

#include "ray_tracer.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <format>
#include <iterator>
#include <optional>
#include <string>

std::string to_ppm(const Image& image) {
    (void)image;
    return "";  // TODO: part 1
}

Ray camera_ray(int x, int y, int width, int height) {
    (void)x, (void)y, (void)width, (void)height;
    return {};  // TODO: part 2
}

std::optional<Hit> closest_hit(const Scene& scene, const Ray& ray) {
    (void)scene, (void)ray;
    return std::nullopt;  // TODO: part 3
}

Color trace(const Scene& scene, const Ray& ray, int bounces) {
    (void)scene, (void)ray, (void)bounces;
    return {};  // TODO: part 4
}

Image render(const Scene& scene, int width, int height) {
    (void)scene, (void)width, (void)height;
    return {};  // TODO: part 5
}
