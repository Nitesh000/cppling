// matrix_cache_order: The same work, eight times faster
//
// Memory is slow, so the processor keeps recently used pieces of it in a CACHE.
// It always loads 64 bytes at once, a cache line: that is 8 doubles. Reading the
// next number in memory is nearly free. Reading one far away costs about as much
// as 100 calculations.
//
// A matrix with 3 columns is stored row by row:
//
//     (0,0) (0,1) (0,2) (1,0) (1,1) (1,2) ...
//     ----- along a row: next to each other -----
//
// Walking DOWN a column jumps over a whole row each time.
//
// Matrix multiplication is behind graphics, physics and neural networks. Each
// element of the result is a sum:   c(i,j) = a(i,0)*b(0,j) + a(i,1)*b(1,j) + ...
//
// YOUR TASK: `multiply` gives correct results, but it is slow for big matrices.
// The tests run it with a small simulated cache and count the MISSES. Reduce them
// to less than a quarter. The number of multiplications stays the same: only the
// order in which you touch the memory matters. Don't change `Matrix`.
//
// Check it:  ./cppling check matrix_cache_order
// Stuck?     ./cppling hint matrix_cache_order

#pragma once

#include <cstddef>
#include <vector>

template <class T>
class Matrix {
public:
    // All elements start as T{}, which is 0 for numbers.
    Matrix(std::size_t rows, std::size_t cols) : rows_(rows), cols_(cols), data_(rows * cols) {}

    std::size_t rows() const { return rows_; }
    std::size_t cols() const { return cols_; }
    T& operator()(std::size_t r, std::size_t c) { return data_[r * cols_ + c]; }
    const T& operator()(std::size_t r, std::size_t c) const { return data_[r * cols_ + c]; }

private:
    std::size_t rows_;
    std::size_t cols_;
    std::vector<T> data_;
};

template <class T>
Matrix<T> multiply(const Matrix<T>& a, const Matrix<T>& b) {
    Matrix<T> c(a.rows(), b.cols());
    for (std::size_t i = 0; i < a.rows(); ++i)
        for (std::size_t j = 0; j < b.cols(); ++j)
            for (std::size_t k = 0; k < a.cols(); ++k) c(i, j) += a(i, k) * b(k, j);
    return c;
}
