#include "struct_padding.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <vector>

TEST_CASE("align_up finds the next multiple") {
    struct {
        std::size_t n, alignment, want;
    } cases[] = {{0, 8, 0}, {1, 8, 8}, {7, 8, 8}, {8, 8, 8}, {9, 8, 16}, {13, 4, 16}, {13, 1, 13}, {65, 64, 128}};
    for (auto c : cases) {
        CAPTURE(c.n);
        CAPTURE(c.alignment);
        CHECK(align_up(c.n, c.alignment) == c.want);
    }
}

TEST_CASE("a member moves to the next address that fits its alignment") {
    auto l = lay_out({{1, 1}, {8, 8}});
    CHECK(l.offsets == std::vector<std::size_t>{0, 8});
    CHECK(l.size == 16);
    CHECK(l.alignment == 8);
}

TEST_CASE("the end of a struct is padded too, for arrays") {
    auto l = lay_out({{8, 8}, {1, 1}});
    CHECK(l.offsets == std::vector<std::size_t>{0, 8});
    CHECK_MESSAGE(l.size == 16, "in an array, the next element must start at a multiple of 8");
}

TEST_CASE("size and alignment of a member can differ") {
    // 12 bytes with alignment 4, like std::array<int, 3>
    auto l = lay_out({{2, 2}, {12, 4}, {1, 1}});
    CHECK(l.offsets == std::vector<std::size_t>{0, 4, 16});
    CHECK(l.size == 20);
    CHECK(l.alignment == 4);
}

TEST_CASE("a struct without members still takes one byte") {
    auto l = lay_out({});
    CHECK(l.offsets.empty());
    CHECK(l.size == 1);
    CHECK(l.alignment == 1);
}

TEST_CASE("your layout agrees with the real compiler") {
    struct Mixed {
        char a;
        std::int16_t b;
        char c[5];
        std::int64_t d;
        std::int32_t e;
        alignas(32) char f;
        bool g;
    };
    auto l = lay_out({{1, 1}, {2, 2}, {5, 1}, {8, alignof(std::int64_t)}, {4, 4}, {1, 32}, {1, 1}});
    CHECK(l.offsets == std::vector<std::size_t>{offsetof(Mixed, a), offsetof(Mixed, b), offsetof(Mixed, c), offsetof(Mixed, d),
                                                offsetof(Mixed, e), offsetof(Mixed, f), offsetof(Mixed, g)});
    CHECK(l.size == sizeof(Mixed));
    CHECK(l.alignment == alignof(Mixed));
}

TEST_CASE("a good order wastes little") {
    CHECK(smallest_size({}) == 1);
    CHECK(smallest_size({{1, 1}, {8, 8}, {1, 1}}) == 16);
    CHECK(smallest_size({{1, 1}, {2, 2}, {4, 4}, {8, 8}, {1, 1}}) == 16);
    CHECK_MESSAGE(smallest_size({{12, 4}, {8, 8}, {4, 4}}) == 24, "is the biggest member always the one with the strictest alignment?");
}

TEST_CASE("Trade is as small as it can be") {
    static_assert(std::is_same_v<decltype(Trade::is_buy), bool> && std::is_same_v<decltype(Trade::price), double> &&
                      std::is_same_v<decltype(Trade::venue), char> && std::is_same_v<decltype(Trade::id), std::int64_t> &&
                      std::is_same_v<decltype(Trade::cancelled), bool> && std::is_same_v<decltype(Trade::quantity), std::int32_t>,
                  "keep the names and types of the members");
    static_assert(alignof(Trade) == alignof(double), "no tricks with packed structs, please: misaligned members are slow or illegal");
    CAPTURE(sizeof(Trade));
    CHECK_MESSAGE(sizeof(Trade) == 24, "the members need 23 bytes, so 24 is possible");
}
