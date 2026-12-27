// soa_particles: solution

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
    // Particle remains as the type for one particle at the border of the class. Inside, it doesn't exist any more.
    void add(const Particle& p) {
        x_.push_back(p.x);
        y_.push_back(p.y);
        vx_.push_back(p.vx);
        vy_.push_back(p.vy);
        mass_.push_back(p.mass);
        id_.push_back(p.id);
    }

    std::size_t size() const { return id_.size(); }
    Particle get(std::size_t i) const { return {x_[i], y_[i], vx_[i], vy_[i], mass_[i], id_[i]}; }

    void remove(std::size_t i) {
        // One helper for all columns, so nobody can forget one of the two steps.
        auto drop = [i](auto& column) {
            column[i] = column.back();
            column.pop_back();
        };
        drop(x_);
        drop(y_);
        drop(vx_);
        drop(vy_);
        drop(mass_);
        drop(id_);
    }

    void step(float dt) {
        // Two simple loops instead of one. Each reads two arrays from front to back: ideal for the cache, and the
        // compiler turns both into SIMD instructions at -O2 or -O3.
        advance(x_, vx_, dt);
        advance(y_, vy_, dt);
    }

    std::span<const float> xs() const { return x_; }
    std::span<const float> ys() const { return y_; }
    std::span<const float> vxs() const { return vx_; }
    std::span<const float> vys() const { return vy_; }
    std::span<const float> masses() const { return mass_; }
    std::span<const int> ids() const { return id_; }

private:
    static void advance(std::vector<float>& position, const std::vector<float>& velocity, float dt) {
        for (std::size_t i = 0; i < position.size(); ++i) position[i] += velocity[i] * dt;
    }

    // SoA isn't always better. If your loops use most members of an object, or jump to random objects, AoS wins: one
    // cache line then has all you need. Let the access pattern decide, and measure.
    std::vector<float> x_, y_, vx_, vy_, mass_;
    std::vector<int> id_;
};
