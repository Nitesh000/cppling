#include "endian_records.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <initializer_list>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {
std::string raw(std::initializer_list<int> values) {
    std::string s;
    for (int v : values) s += static_cast<char>(v);
    return s;
}
std::string hex(std::string_view s) {
    std::string out;
    for (unsigned char c : s) {
        out += "0123456789abcdef"[c >> 4];
        out += "0123456789abcdef"[c & 15];
        out += ' ';
    }
    return out;
}
}  // namespace

TEST_CASE("numbers are written with the big end first") {
    ByteWriter w;
    w.u8(0x01);
    w.u16(0x1234);
    w.u32(0x56789ABC);
    CHECK(hex(w.bytes()) == "01 12 34 56 78 9a bc ");
    ByteWriter w64;
    w64.u64(0x0102030405060708);
    CHECK(hex(w64.bytes()) == "01 02 03 04 05 06 07 08 ");
}

TEST_CASE("numbers are read with the big end first") {
    CHECK(ByteReader(raw({0x12, 0x34})).u16() == 0x1234);
    CHECK(ByteReader(raw({0x01, 0x02, 0x03, 0x04})).u32() == 0x01020304u);
}

TEST_CASE("bytes above 0x7f are not negative") {
    CHECK_MESSAGE(ByteReader(raw({0x01, 0xF0})).u16() == 0x01F0, "the byte 0xf0 should count as 240");
    CHECK(ByteReader(raw({0x00, 0x80, 0x00, 0xFF})).u32() == 0x008000FFu);
}

TEST_CASE("a 64-bit number keeps its upper half") {
    CHECK(ByteReader(raw({0x89, 0xAB, 0xCD, 0xEF, 0x01, 0x23, 0x45, 0x67})).u64() == 0x89ABCDEF01234567ull);
}

TEST_CASE("a float travels as its 32 bits") {
    ByteWriter w;
    w.f32(0.75f);
    CHECK_MESSAGE(hex(w.bytes()) == "3f 40 00 00 ", "0.75f is stored as the bits 0x3f400000");
    CHECK(ByteReader(raw({0xC0, 0x20, 0x00, 0x00})).f32() == -2.5f);
}

TEST_CASE("a score survives saving and loading") {
    const Score s{"Zoë", 9'876'543'210'123ull, 0.985f, 200};
    CHECK(load(save(s)) == s);
}

TEST_CASE("a damaged file throws, whatever byte it stops at") {
    const std::string good = save({"Ada", 1000, 0.5f, 3});
    for (std::size_t n = 0; n < good.size(); ++n) {
        CAPTURE(n);
        // An exact copy on the heap, so that the sanitizer sees every wrong byte.
        const auto cut = std::make_unique<char[]>(n + 1);
        good.copy(cut.get(), n);
        CHECK_THROWS_AS(load(std::string_view(cut.get(), n)), std::out_of_range);
    }
}

TEST_CASE("a length that promises too much throws") {
    CHECK_THROWS_AS(ByteReader(raw({0x00, 0x05, 'a', 'b'})).text(), std::out_of_range);
}

TEST_CASE("a text that is too long for its length field is refused") {
    ByteWriter w;
    CHECK_THROWS_AS(w.text(std::string(65'536, 'x')), std::length_error);
    CHECK_NOTHROW(w.text(std::string(65'535, 'x')));
}
