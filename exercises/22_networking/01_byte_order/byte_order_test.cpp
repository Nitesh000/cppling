#include "byte_order.hpp"

#include <doctest/doctest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace {
std::string hex(std::span<const std::byte> bytes) {
    std::string s;
    for (auto b : bytes) {
        if (!s.empty()) s += ' ';
        s += "0123456789ABCDEF"[std::to_integer<int>(b) >> 4];
        s += "0123456789ABCDEF"[std::to_integer<int>(b) & 15];
    }
    return s;
}
std::vector<std::byte> bytes(std::initializer_list<int> list) {
    std::vector<std::byte> v;
    for (int i : list) v.push_back(static_cast<std::byte>(i));
    return v;
}
}  // namespace

TEST_CASE("the biggest byte goes first") {
    std::array<std::byte, 4> b{};
    put_u32(b, 0x0A0B0C0D);
    CHECK(hex(b) == "0A 0B 0C 0D");
    put_u32(b, 1);
    CHECK(hex(b) == "00 00 00 01");
}

TEST_CASE("reading gives back what was written") {
    for (std::uint32_t n : {0u, 1u, 200u, 256u, 0x0A0B0C0Du, 0x80000000u, 0xFFFFFFFFu}) {
        CAPTURE(n);
        std::array<std::byte, 4> b{};
        put_u32(b, n);
        CHECK(get_u32(b) == n);
    }
    std::array<std::byte, 4> known{std::byte{0xFE}, std::byte{0xDC}, std::byte{0xBA}, std::byte{0x98}};
    CHECK(get_u32(known) == 0xFEDCBA98u);
}

TEST_CASE("a header is encoded exactly as in the drawing") {
    CHECK(hex(encode({.version = 1, .kind = 7, .length = 0x01020304})) == "C0 DE 01 07 01 02 03 04");
    CHECK(hex(encode({.version = 1, .kind = 255, .length = 3})) == "C0 DE 01 FF 00 00 00 03");
}

TEST_CASE("a header survives the journey") {
    Header h{.version = 1, .kind = 42, .length = 4'000'000'000u};
    auto back = decode(encode(h));
    REQUIRE_MESSAGE(back.has_value(), "decode refused a correct header");
    CHECK(*back == h);
}

TEST_CASE("bytes after the header belong to the body") {
    auto h = decode(bytes({0xC0, 0xDE, 1, 2, 0, 0, 0, 2, 'h', 'i'}));
    REQUIRE(h.has_value());
    CHECK(h->length == 2);
}

TEST_CASE("decode refuses what isn't our protocol") {
    CHECK_MESSAGE(!decode(bytes({})), "no bytes at all");
    CHECK_MESSAGE(!decode(bytes({0xC0, 0xDE, 1, 2, 0, 0, 0})), "7 bytes are not enough");
    CHECK_MESSAGE(!decode(bytes({0xDE, 0xC0, 1, 2, 0, 0, 0, 2})), "the magic number is the wrong way round");
    CHECK_MESSAGE(!decode(bytes({0xC0, 0xDF, 1, 2, 0, 0, 0, 2})), "the second byte of the magic number is wrong");
    CHECK_MESSAGE(!decode(bytes({0xC0, 0xDE, 2, 2, 0, 0, 0, 2})), "version 2 is unknown");
}
