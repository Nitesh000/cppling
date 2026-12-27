// copy_and_swap: First the copy, then the swap
//
// What if a copy fails half way? Then the target of the assignment should keep
// its old value. This is the "strong guarantee": it works, or nothing happened.
//
// There is a famous trick to get it, and it replaces both assignment operators
// by one. The parameter comes BY VALUE:
//
//     friend void swap(Bag& a, Bag& b) noexcept;   // exchange all members
//
//     Bag& operator=(Bag other) noexcept {
//         swap(*this, other);
//         return *this;
//     }
//
// Read it slowly. All the dangerous work, the copy, happens while `other` is
// made, before anything in *this is touched. The swap can't fail. Then `other`
// dies and takes the OLD content with it. If the caller gives a temporary,
// `other` is made with a move, so this is the move assignment as well.
//
// YOUR TASK: refactor Row, whose copy assignment leaves a mess when a copy fails.
//   1. Write a friend function swap for Row: noexcept, and it copies no cell.
//   2. Replace BOTH assignment operators by a single one, as above.
// The constructors stay as they are.
//
// Check it:  ./cppling check copy_and_swap
// Stuck?     ./cppling hint copy_and_swap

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

    Row& operator=(const Row& other) {
        if (this == &other) return *this;
        size_ = other.size_;
        cells_ = std::make_unique<Cell[]>(size_);
        std::copy_n(other.cells_.get(), size_, cells_.get());
        return *this;
    }
    Row& operator=(Row&& other) noexcept {
        size_ = std::exchange(other.size_, 0);
        cells_ = std::move(other.cells_);
        return *this;
    }

    std::size_t size() const { return size_; }
    int operator[](std::size_t i) const { return cells_[i].value; }

private:
    std::size_t size_ = 0;
    std::unique_ptr<Cell[]> cells_;
};
