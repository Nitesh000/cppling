// matrix_cache_order: solution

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
    // Only two loops changed places. Now the innermost loop moves along a row in
    // b AND in c, so 7 of 8 accesses are already in the cache. On top of that the
    // compiler can now use SIMD instructions: 4 or 8 numbers at a time.
    //
    // In the old order, a(i,k) * b(k,j) with k running, b was read down a column.
    for (std::size_t i = 0; i < a.rows(); ++i)
        for (std::size_t k = 0; k < a.cols(); ++k)
            for (std::size_t j = 0; j < b.cols(); ++j) c(i, j) += a(i, k) * b(k, j);
    // When a row of b no longer fits into the cache, the next step is "blocking":
    // cut the matrices into tiles, and multiply tile by tile. Libraries such as
    // Eigen, OpenBLAS and Intel MKL do this, tuned for every processor. Use one of
    // them for real work.
    return c;
}
