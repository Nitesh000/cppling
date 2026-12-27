#include "matrix.hpp"

#include <doctest/doctest.h>

#include <array>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <type_traits>

namespace {

template <typename T, std::size_t R, std::size_t C>
std::string show(const Matrix<T, R, C>& m) {
    std::string text;
    for (std::size_t r = 0; r < R; ++r) {
        text += r ? " / " : "";
        for (std::size_t c = 0; c < C; ++c) {
            if constexpr (std::is_same_v<T, std::string>)
                text += (c ? " " : "") + m(r, c);
            else
                text += (c ? " " : "") + std::to_string(m(r, c));
        }
    }
    return text;
}

template <typename M>
constexpr bool has_trace = requires(const M& m) { trace(m); };

// The functions you write from scratch. If one is missing, you get a message
// instead of a compiler error.
template <typename M>
void check_trace(const M& m, int expected) {
    if constexpr (has_trace<M>)
        CHECK(trace(m) == expected);
    else
        FAIL_CHECK("trace doesn't exist yet, or doesn't accept this square matrix");
}

template <typename... Ms>
std::string show_product(const Ms&... ms) {
    if constexpr (requires { product(ms...); })
        return show(product(ms...));
    else
        return "product doesn't exist yet, or doesn't accept these " + std::to_string(sizeof...(ms)) + " matrices";
}

template <typename A, typename B>
constexpr bool can_multiply = requires(const A& a, const B& b) { a * b; };
template <typename A, typename B>
constexpr bool can_add = requires(const A& a, const B& b) { a + b; };

const Matrix a({{1, 2, 3}, {4, 5, 6}});       // 2 x 3
const Matrix b({{1, 0}, {0, 1}, {2, 2}});     // 3 x 2
const Matrix sq({{1, 2}, {3, 4}});            // 2 x 2

}  // namespace

TEST_CASE("the shape and the element type are found out from the rows") {
    CHECK(std::is_same_v<decltype(a), const Matrix<int, 2, 3>>);
    CHECK(a.rows == std::size_t{2});
    CHECK(a.cols == std::size_t{3});
}

TEST_CASE("elements are found by row and column") {
    CHECK(show(a) == "1 2 3 / 4 5 6");
    CHECK(show(b) == "1 0 / 0 1 / 2 2");
    CHECK(show(Matrix<int, 2, 2>()) == "0 0 / 0 0");
}

TEST_CASE("elements can be changed") {
    Matrix<int, 2, 3> m;
    m(1, 2) = 7;
    m(0, 1) = 5;
    CHECK(show(m) == "0 5 0 / 0 0 7");
}

TEST_CASE("positions outside of the matrix throw") {
    CHECK_THROWS_AS(a(2, 0), std::out_of_range);
    CHECK_THROWS_AS_MESSAGE(a(0, 3), std::out_of_range, "column 3 of row 0 must not end up in row 1");
    Matrix<int, 2, 3> m;
    CHECK_THROWS_AS(m(0, 3) = 1, std::out_of_range);
}

TEST_CASE("transposed swaps rows and columns") {
    CHECK(show(a.transposed()) == "1 4 / 2 5 / 3 6");
    CHECK(show(a.transposed().transposed()) == show(a));
}

TEST_CASE("map calls a function for each element") {
    CHECK(show(a.map([](int x) { return x * 10; })) == "10 20 30 / 40 50 60");
    auto text = sq.map([](int x) { return std::string(static_cast<std::size_t>(x), 'x'); });
    CHECK_MESSAGE((std::is_same_v<decltype(text), Matrix<std::string, 2, 2>>),
                  "the results are strings, so it should be a matrix of strings");
    CHECK(show(text) == "x xx / xxx xxxx");
}

TEST_CASE("matrices of the same shape can be added") {
    CHECK(show(a + a) == "2 4 6 / 8 10 12");
    CHECK_FALSE(can_add<Matrix<int, 2, 3>, Matrix<int, 3, 2>>);
}

TEST_CASE("matrices that fit together can be multiplied") {
    CHECK(show(a * b) == "7 8 / 16 17");
    CHECK(show(b * a) == "1 2 3 / 4 5 6 / 10 14 18");
    CHECK_MESSAGE(show(sq * a) == "9 12 15 / 19 26 33", "2 x 2 times 2 x 3 is 2 x 3");
    CHECK_FALSE(can_multiply<Matrix<int, 2, 3>, Matrix<int, 2, 3>>);
}

TEST_CASE("multiplying with the identity changes nothing") {
    CHECK(show(identity<int, 3>()) == "1 0 0 / 0 1 0 / 0 0 1");
    CHECK(show(a * identity<int, 3>()) == show(a));
}

TEST_CASE("trace adds the diagonal of square matrices") {
    check_trace(sq, 5);
    check_trace(identity<int, 4>(), 4);
    CHECK_MESSAGE((!has_trace<Matrix<int, 2, 3>>), "trace of a 2 x 3 matrix should not compile");
}

TEST_CASE("product multiplies any number of matrices") {
    CHECK(show_product(a) == "1 2 3 / 4 5 6");
    CHECK(show_product(a, b) == "7 8 / 16 17");
    CHECK(show_product(a, b, sq, a) == show(((a * b) * sq) * a));
    CHECK(show_product(a, b, sq, sq) == "169 246 / 367 534");
}

TEST_CASE("is_matrix recognises matrices of all shapes") {
    CHECK(is_matrix<Matrix<int, 2, 3>>);
    CHECK(is_matrix<Matrix<std::string, 1, 1>>);
    CHECK_FALSE(is_matrix<int>);
    CHECK_FALSE(is_matrix<std::array<int, 6>>);
}
