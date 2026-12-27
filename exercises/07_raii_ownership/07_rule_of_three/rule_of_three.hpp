// rule_of_three: The copy that shares too much
//
// If you don't write a copy constructor, the compiler makes one that copies
// member by member. For numbers and strings that is right. For a raw pointer it
// copies the ADDRESS, and then two objects believe they own the same memory:
//
//     a.cells_ ──┐
//                ├──► [ 0 0 0 0 0 0 ]      deleted by a AND by b
//     b.cells_ ──┘
//
// Hence the "rule of three": a class that needs its own destructor almost
// certainly needs its own copy constructor and copy assignment as well.
//
//     Book(const Book& other);               // Book b = a;   makes a new object
//     Book& operator=(const Book& other);    // b = a;        b exists already!
//
// (With the two move functions from the next chapter it is the rule of five.)
//
// YOUR TASK: Grid is a game board of `width` times `height` numbers. Give it a
// copy constructor and a copy assignment, so each Grid has its own cells.
//   - Assignment also works between grids of different sizes, returns *this,
//     leaks nothing and survives `g = g;`.
//   - If making room for the copy fails, the target keeps its old content. So
//     allocate first and delete afterwards.
//   - Keep the int* member for this exercise. The next one gets rid of it.
//
// Check it:  ./cppling check rule_of_three
// Stuck?     ./cppling hint rule_of_three

#pragma once

#include <algorithm>
#include <cstddef>

class Grid {
public:
    Grid(std::size_t width, std::size_t height)
        : width_(width), height_(height), cells_(new int[width * height]{}) {}

    ~Grid() { delete[] cells_; }

    std::size_t width() const { return width_; }
    std::size_t height() const { return height_; }

    int& at(std::size_t x, std::size_t y) { return cells_[y * width_ + x]; }
    int at(std::size_t x, std::size_t y) const { return cells_[y * width_ + x]; }

private:
    std::size_t width_;
    std::size_t height_;
    int* cells_;
};
