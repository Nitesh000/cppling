// soa_particles: Turn the data on its side
//
// An array of structs (AoS) keeps everything about one particle together. That feels natural. But a loop often needs
// only some of the members, and the cache still loads all of them:
//
//     AoS:  [x y vx vy mass colour id][x y vx vy mass colour id][x y vx ...
//     SoA:  [x x x x x x x x ...][y y y y y y y y ...][vx vx vx ...] ...
//
// A structure of arrays (SoA) has one array per member. A loop over x reads x and nothing else, and because equal
// values lie side by side, the compiler can handle 4, 8 or 16 of them with one instruction (SIMD). Game engines, column
// databases and machine learning libraries all store their data like this.
//
// The price: one particle is now spread over many arrays. They must always stay in step. A good class hides that behind
// its interface.
//
// YOUR TASK: refactor class Particles from AoS to SoA. The functions keep their meaning:
//   - add, size, get, step work as before.
//   - remove(i) stays cheap: the last particle takes the place of number i.
//   - New: xs(), ys(), vxs(), vys(), masses() and ids() show the columns as spans, without copying. Each span has one
//     entry per particle, side by side in memory, and always shows the current values.
//
// Check it:  ./cppling check soa_particles
// Stuck?     ./cppling hint soa_particles

#pragma once

#include <cstddef>
#include <span>
#include <vector>

struct Particle {
    float x = 0, y = 0;    // position
    float vx = 0, vy = 0;  // velocity
    float mass = 1;
    int id = 0;
};

class Particles {
public:
    void add(const Particle& p) { all_.push_back(p); }
    std::size_t size() const { return all_.size(); }
    Particle get(std::size_t i) const { return all_[i]; }

    void remove(std::size_t i) {
        all_[i] = all_.back();
        all_.pop_back();
    }

    // Moves every particle by velocity * dt.
    void step(float dt) {
        for (auto& p : all_) {
            p.x += p.vx * dt;
            p.y += p.vy * dt;
        }
    }

    std::span<const float> xs() const { return {}; }      // TODO
    std::span<const float> ys() const { return {}; }      // TODO
    std::span<const float> vxs() const { return {}; }     // TODO
    std::span<const float> vys() const { return {}; }     // TODO
    std::span<const float> masses() const { return {}; }  // TODO
    std::span<const int> ids() const { return {}; }       // TODO

private:
    std::vector<Particle> all_;
};
