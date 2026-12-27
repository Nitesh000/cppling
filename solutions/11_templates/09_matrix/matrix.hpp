// matrix: solution

#pragma once

#include <array>
#include <cstddef>
#include <stdexcept>
#include <type_traits>
#include <utility>

template <typename T, std::size_t R, std::size_t C>
class Matrix {
    static_assert(R > 0 && C > 0, "a matrix needs at least one row and one column");

public:
    static constexpr std::size_t rows = R;
    static constexpr std::size_t cols = C;

    Matrix() = default;

    // A reference to a two-dimensional array. T, R and C can all be deduced
    // from it, so CTAD works without a deduction guide.
    explicit Matrix(const T (&values)[R][C]) {
        for (std::size_t r = 0; r < R; ++r)
            for (std::size_t c = 0; c < C; ++c) (*this)(r, c) = values[r][c];
    }

    const T& operator()(std::size_t r, std::size_t c) const { return cells_[position(r, c)]; }
    T& operator()(std::size_t r, std::size_t c) { return cells_[position(r, c)]; }

    Matrix<T, C, R> transposed() const {
        Matrix<T, C, R> result;
        for (std::size_t r = 0; r < R; ++r)
            for (std::size_t c = 0; c < C; ++c) result(c, r) = (*this)(r, c);
        return result;
    }

    template <typename F>
    auto map(F f) const {
        // Which type does f return for a const T&? Without decay_t, a function
        // that returns a reference would give us a matrix of references.
        using Result = std::decay_t<std::invoke_result_t<F&, const T&>>;
        Matrix<Result, R, C> result;
        for (std::size_t r = 0; r < R; ++r)
            for (std::size_t c = 0; c < C; ++c) result(r, c) = f((*this)(r, c));
        return result;
    }

    bool operator==(const Matrix&) const = default;

private:
    // One function for both versions of operator(). Checking only the position
    // would be wrong: in a 2 x 3 matrix, (0, 3) would silently be (1, 0).
    static std::size_t position(std::size_t r, std::size_t c) {
        if (r >= R || c >= C) throw std::out_of_range("Matrix: no such element");
        return r * C + c;
    }

    // One flat block: no allocation, and friendly to the CPU cache.
    std::array<T, R * C> cells_{};
};

template <typename T, std::size_t R, std::size_t C>
Matrix<T, R, C> operator+(const Matrix<T, R, C>& a, const Matrix<T, R, C>& b) {
    Matrix<T, R, C> result;
    for (std::size_t r = 0; r < R; ++r)
        for (std::size_t c = 0; c < C; ++c) result(r, c) = a(r, c) + b(r, c);
    return result;
}

// The N stands in both parameters. If the shapes don't fit, the compiler finds
// no value for N, and there is no operator* for this call.
template <typename T, std::size_t R, std::size_t N, std::size_t C>
Matrix<T, R, C> operator*(const Matrix<T, R, N>& a, const Matrix<T, N, C>& b) {
    Matrix<T, R, C> result;
    // With i in the middle, the innermost loop walks along the rows of b and
    // the result, so memory is read in order. For large matrices that is
    // several times faster than the order from the textbook.
    for (std::size_t r = 0; r < R; ++r)
        for (std::size_t i = 0; i < N; ++i)
            for (std::size_t c = 0; c < C; ++c) result(r, c) += a(r, i) * b(i, c);
    return result;
}

template <typename T, std::size_t N>
Matrix<T, N, N> identity() {
    Matrix<T, N, N> result;
    for (std::size_t i = 0; i < N; ++i) result(i, i) = T{1};
    return result;
}

// The same trick: N twice, so only square matrices fit. A static_assert inside
// of the function would stop the others as well, but `requires` and overloads
// could not see it.
template <typename T, std::size_t N>
T trace(const Matrix<T, N, N>& m) {
    T sum{};
    for (std::size_t i = 0; i < N; ++i) sum += m(i, i);
    return sum;
}

// Asking for a `First` says clearly that zero matrices are not allowed.
template <typename First, typename... Rest>
auto product(const First& first, const Rest&... rest) {
    return (first * ... * rest);
}

template <typename T>
inline constexpr bool is_matrix = false;
template <typename T, std::size_t R, std::size_t C>
inline constexpr bool is_matrix<Matrix<T, R, C>> = true;

// Eigen, the library most people use for this, works with fixed shapes such as
// Eigen::Matrix<double, 3, 3> too, and with shapes chosen at run time.
