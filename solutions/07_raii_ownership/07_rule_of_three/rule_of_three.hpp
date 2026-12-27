// rule_of_three: solution

#pragma once

#include <algorithm>
#include <cstddef>

class Grid {
public:
    Grid(std::size_t width, std::size_t height)
        : width_(width), height_(height), cells_(new int[width * height]{}) {}

    ~Grid() { delete[] cells_; }

    // A new object: take memory of the same size, then copy the content.
    Grid(const Grid& other)
        : width_(other.width_), height_(other.height_), cells_(new int[other.width_ * other.height_]) {
        std::copy_n(other.cells_, width_ * height_, cells_);
    }

    // The object exists already and owns something. The order matters: `new` is
    // the only step that can fail, so it comes before we touch anything.
    Grid& operator=(const Grid& other) {
        // Needed? With this order g = g would work even without it. It only
        // saves the pointless copy. With "delete first" it would be vital.
        if (this == &other) return *this;
        const std::size_t size = other.width_ * other.height_;
        int* fresh = new int[size];
        std::copy_n(other.cells_, size, fresh);
        delete[] cells_;
        cells_ = fresh;
        width_ = other.width_;
        height_ = other.height_;
        return *this;
    }

    std::size_t width() const { return width_; }
    std::size_t height() const { return height_; }

    int& at(std::size_t x, std::size_t y) { return cells_[y * width_ + x]; }
    int at(std::size_t x, std::size_t y) const { return cells_[y * width_ + x]; }

private:
    std::size_t width_;
    std::size_t height_;
    int* cells_;
};

// If copies make no sense for a type (a file, a lock), don't write these
// functions: delete them. If the member were a std::vector<int>, you wouldn't
// need any of them. That's what professionals do nearly always.
