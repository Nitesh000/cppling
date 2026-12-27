// matrix: Checkpoint: a matrix that knows its shape
//
// Games, 3D graphics and robots use small matrices everywhere. Multiplying two
// matrices whose shapes don't fit together is a classic mistake. Many libraries
// find it while the program runs. Yours finds it while compiling, because the
// shape is part of the type:
//
//      Matrix<double, 2, 3>   *   Matrix<double, 3, 4>   =   Matrix<double, 2, 4>
//                 rows, cols
//                        ^               ^
//                        must be equal, or it doesn't compile
//
// The element in row r and column c of a product is the sum of
// a(r, i) * b(i, c) over all i.
//
// YOUR TASK:
//   1. The members of Matrix: the constructor from rows, element access with
//      m(r, c), which throws std::out_of_range outside of the matrix, and
//      transposed() (rows become columns).
//   2. map(f) calls f for each element and returns a matrix of the results. If f
//      turns an int into a std::string, the result is a matrix of strings.
//   3. The operators + and *.
//   4. identity<T, N>(): N x N, ones on the diagonal, else zeros.
//   5. Write two more function templates from scratch:
//        trace(m)            the sum of the diagonal. It must only accept
//                            square matrices: others should not compile.
//        product(a, b, ...)  multiplies one or more matrices from left to right.
//   6. is_matrix<T> is true for every Matrix type, and false for all others.
//
// Check it:  ./cppling check matrix
// Stuck?     ./cppling hint matrix

#pragma once

#include <array>
#include <cstddef>
#include <stdexcept>
#include <type_traits>

template <typename T, std::size_t R, std::size_t C>
class Matrix {
public:
    static constexpr std::size_t rows = R;
    static constexpr std::size_t cols = C;

    // All elements are zero (or empty).
    Matrix() = default;

    // Matrix m({{1, 2, 3}, {4, 5, 6}}); the compiler works out T, R and C.
    explicit Matrix(const T (&values)[R][C]) {
        (void)values;  // TODO
    }

    const T& operator()(std::size_t r, std::size_t c) const {
        (void)r, (void)c;  // TODO
        return cells_[0];
    }
    T& operator()(std::size_t r, std::size_t c) {
        (void)r, (void)c;  // TODO
        return cells_[0];
    }

    Matrix<T, C, R> transposed() const {
        return {};  // TODO
    }

    template <typename F>
    auto map(F f) const {
        (void)f;  // TODO
        return *this;
    }

    bool operator==(const Matrix&) const = default;

private:
    std::array<T, R * C> cells_{};  // row by row
};

template <typename T, std::size_t R, std::size_t C>
Matrix<T, R, C> operator+(const Matrix<T, R, C>& a, const Matrix<T, R, C>& b) {
    (void)a, (void)b;  // TODO
    return {};
}

template <typename T, std::size_t R, std::size_t N, std::size_t C>
Matrix<T, R, C> operator*(const Matrix<T, R, N>& a, const Matrix<T, N, C>& b) {
    (void)a, (void)b;  // TODO
    return {};
}

template <typename T, std::size_t N>
Matrix<T, N, N> identity() {
    return {};  // TODO
}

// TODO: trace and product

template <typename T>
inline constexpr bool is_matrix = false;
// TODO: a specialization
