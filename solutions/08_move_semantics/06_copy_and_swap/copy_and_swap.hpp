// copy_and_swap: solution

#pragma once

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <memory>
#include <utility>

#include "cell.hpp"

class Row {
public:
    Row() = default;
    Row(std::initializer_list<int> values) : size_(values.size()), cells_(std::make_unique<Cell[]>(size_)) {
        std::size_t i = 0;
        for (int v : values) cells_[i++].value = v;
    }

    Row(const Row& other) : size_(other.size_), cells_(std::make_unique<Cell[]>(other.size_)) {
        std::copy_n(other.cells_.get(), size_, cells_.get());
    }
    Row(Row&& other) noexcept : size_(std::exchange(other.size_, 0)), cells_(std::move(other.cells_)) {}

    // A friend defined inside the class is found automatically for Row
    // arguments. `using std::swap;` makes the standard one available for members
    // that have no swap of their own: the usual idiom in generic code.
    friend void swap(Row& a, Row& b) noexcept {
        using std::swap;
        swap(a.size_, b.size_);
        swap(a.cells_, b.cells_);
    }

    // noexcept is honest: the copy that may throw is made by the CALLER, before
    // this function starts. There is no self-assignment check either: a = a
    // makes a copy and swaps it in, which is slow but right, and very rare.
    Row& operator=(Row other) noexcept {
        swap(*this, other);
        return *this;
    }

    std::size_t size() const { return size_; }
    int operator[](std::size_t i) const { return cells_[i].value; }

private:
    std::size_t size_ = 0;
    std::unique_ptr<Cell[]> cells_;
};

// The price: an assignment always allocates, even if the old memory would have
// been big enough. std::vector reuses its memory and gives only a weaker
// guarantee when a copy fails. For most classes safety and less code win. Where
// assignments are hot (big buffers in a loop), people write both by hand.
