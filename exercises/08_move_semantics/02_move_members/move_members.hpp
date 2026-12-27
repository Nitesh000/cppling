// move_members: Take the house keys
//
// How do you move a house with a million things in it? You hand over the key.
// Moving an object works the same way. The new object takes the POINTER to the
// data, and the old one gets an empty state:
//
//     before:   a ──► [ 1000000 samples ]      b  (new)
//     after:    a ──► nothing                  b ──► [ 1000000 samples ]
//
// No memory is requested and nothing is copied, whatever the size.
//
//     Jar(Jar&& other) noexcept               // Jar b = std::move(a);
//     Jar& operator=(Jar&& other) noexcept    // b = std::move(a);
//
// The moved-from object still exists, and its destructor will run! So leave it
// valid: empty, safe to destroy, safe to reuse. std::exchange(x, 0) from
// <utility> returns the old value of x and sets x to 0, all in one.
//
// `noexcept` promises that no exception comes out. A later exercise shows why
// that matters so much for moves.
//
// YOUR TASK: SoundClip has a destructor and both copy functions. Add the two
// move functions, which completes the "rule of five".
//   - They allocate nothing, and the source is an empty clip afterwards.
//   - Move assignment frees what the target had before.
//   - Moving a clip to itself must not lose its content.
//
// Check it:  ./cppling check move_members
// Stuck?     ./cppling hint move_members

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

    // TODO: move constructor and move assignment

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
