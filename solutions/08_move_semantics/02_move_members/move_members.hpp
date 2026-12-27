// move_members: solution

#pragma once

#include <algorithm>
#include <cstddef>
#include <utility>

class SoundClip {
public:
    SoundClip() = default;
    explicit SoundClip(std::size_t size) : samples_(allocate(size)), size_(size) { std::fill_n(samples_, size, 0.0f); }

    ~SoundClip() { delete[] samples_; }

    SoundClip(const SoundClip& other) : samples_(allocate(other.size_)), size_(other.size_) {
        std::copy_n(other.samples_, size_, samples_);
    }

    SoundClip& operator=(const SoundClip& other) {
        if (this == &other) return *this;
        float* fresh = allocate(other.size_);
        std::copy_n(other.samples_, other.size_, fresh);
        delete[] samples_;
        samples_ = fresh;
        size_ = other.size_;
        return *this;
    }

    // std::exchange takes the pointer and leaves nullptr behind. `delete[]` on
    // nullptr does nothing, so the destructor of the old object is harmless.
    SoundClip(SoundClip&& other) noexcept
        : samples_(std::exchange(other.samples_, nullptr)), size_(std::exchange(other.size_, 0)) {}

    // Here we own something already, so it has to go first. Without the check,
    // a = std::move(a) would delete the samples and then keep the pointer.
    SoundClip& operator=(SoundClip&& other) noexcept {
        if (this == &other) return *this;
        delete[] samples_;
        samples_ = std::exchange(other.samples_, nullptr);
        size_ = std::exchange(other.size_, 0);
        return *this;
    }
    // A short alternative is to swap both members with `other`. It is safe for
    // self-moves, but the old samples then live on until `other` dies.

    std::size_t size() const { return size_; }
    float* data() { return samples_; }
    float& operator[](std::size_t i) { return samples_[i]; }

    static inline int allocations = 0;  // for the tests

private:
    static float* allocate(std::size_t size) {
        ++allocations;
        return new float[size];
    }

    float* samples_ = nullptr;
    std::size_t size_ = 0;
};

// This is what std::vector and std::string do inside. In real code the member
// would be a std::vector<float>, and all five functions would come for free.
