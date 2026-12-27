#include "matrix_cache_order.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <vector>

namespace {
// A cache with 16 lines of 64 bytes. If it is full, the line that was not used for
// the longest time has to go.
struct Cache {
    std::vector<std::uintptr_t> lines;  // the newest at the end
    long misses = 0;

    void touch(const void* p) {
        const auto line = reinterpret_cast<std::uintptr_t>(p) / 64;
        const auto it = std::find(lines.begin(), lines.end(), line);
        if (it != lines.end()) {
            lines.erase(it);
        } else {
            ++misses;
            if (lines.size() == 16) lines.erase(lines.begin());
        }
        lines.push_back(line);
    }
};
Cache cache;
long multiplications = 0;

// A number that reports each access to the cache.
struct Probe {
    double value = 0;

    Probe() = default;
    Probe(double v) : value(v) {}
    Probe(const Probe& o) : value(o.value) { cache.touch(&o); }
    Probe& operator=(const Probe& o) {
        cache.touch(&o);
        cache.touch(this);
        value = o.value;
        return *this;
    }
    Probe& operator+=(const Probe& o) {
        cache.touch(this);
        value += o.value;
        return *this;
    }
    friend Probe operator*(const Probe& a, const Probe& b) {
        ++multiplications;
        cache.touch(&a);
        cache.touch(&b);
        return Probe(a.value * b.value);
    }
    friend Probe operator+(const Probe& a, const Probe& b) {
        cache.touch(&a);
        cache.touch(&b);
        return Probe(a.value + b.value);
    }
};

Matrix<double> make(std::size_t rows, std::size_t cols, std::initializer_list<double> values) {
    Matrix<double> m(rows, cols);
    std::size_t i = 0;
    for (double v : values) {
        m(i / cols, i % cols) = v;
        ++i;
    }
    return m;
}
}  // namespace

TEST_CASE("a small product is right") {
    const auto c = multiply(make(2, 3, {1, 2, 3, 4, 5, 6}), make(3, 2, {7, 8, 9, 10, 11, 12}));
    REQUIRE(c.rows() == 2);
    REQUIRE(c.cols() == 2);
    CHECK(c(0, 0) == 58);
    CHECK(c(0, 1) == 64);
    CHECK(c(1, 0) == 139);
    CHECK(c(1, 1) == 154);
}

TEST_CASE("a row times a column gives one number") {
    const auto c = multiply(make(1, 3, {1, 2, 3}), make(3, 1, {4, 5, 6}));
    REQUIRE(c.rows() == 1);
    REQUIRE(c.cols() == 1);
    CHECK(c(0, 0) == 32);
}

TEST_CASE("big matrices don't fight against the cache") {
    constexpr std::size_t n = 48;
    Matrix<Probe> a(n, n), b(n, n);
    for (std::size_t r = 0; r < n; ++r)
        for (std::size_t col = 0; col < n; ++col) {
            a(r, col).value = static_cast<double>(r + 1);
            b(r, col).value = col == r ? 2 : 0;
        }
    cache = {};
    multiplications = 0;
    const auto c = multiply(a, b);
    const long misses = cache.misses;

    CHECK(c(0, 0).value == 2);
    CHECK(c(47, 5).value == 96);
    CHECK_MESSAGE(multiplications == 48 * 48 * 48, "each pair is multiplied exactly once");
    CHECK_MESSAGE(misses < 28'000, "cache misses: ", misses,
                  ". In the innermost loop, which matrix is read in jumps?");
}
