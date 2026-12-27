#include "constexpr_table.hpp"

#include <doctest/doctest.h>

#include <cstdint>
#include <string>
#include <string_view>
#include <type_traits>

namespace {
// True if the compiler is able to run F.
template <auto F>
constexpr bool at_compile_time = requires { typename std::bool_constant<(F(), true)>; };
}  // namespace

TEST_CASE("the checksums are correct") {
    CHECK(crc32("123456789") == 0xCBF43926u);
    CHECK(crc32("") == 0u);
    CHECK(crc32("a") == 0xE8B7BE43u);
    CHECK(crc32("hello world") == 0x0D4A1185u);
    CHECK_MESSAGE(crc32("\xff\xff\xff\xff") == 0xFFFFFFFFu, "characters above 127 must work too");
}

TEST_CASE("crc32 still works for data that is only known at run time") {
    std::string text = "1234";
    text += "56789";
    CHECK(crc32(text) == 0xCBF43926u);
}

TEST_CASE("the table is correct") {
    CHECK(crc_table.size() == std::size_t{256});
    CHECK(crc_table[1] == 0x77073096u);
    CHECK(crc_table[255] == 0x2D02EF8Du);
}

TEST_CASE("the table is made by the compiler") {
    constexpr bool ok = at_compile_time<[] { return crc_table[1]; }>;
    CHECK_MESSAGE(ok, "crc_table can't be read at compile time: it is not a constexpr variable");
}

TEST_CASE("crc32 can run at compile time") {
    constexpr bool ok = at_compile_time<[] { return crc32("abc"); }>;
    CHECK_MESSAGE(ok, "the compiler is not able to run crc32");
}
