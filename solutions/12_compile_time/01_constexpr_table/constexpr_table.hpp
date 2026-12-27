// constexpr_table: solution

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

// std::array instead of std::vector: its values live inside of the object, so
// they can become part of the program file.
constexpr std::array<std::uint32_t, 256> make_crc_table() {
    std::array<std::uint32_t, 256> table{};
    for (std::uint32_t i = 0; i < 256; ++i) {
        std::uint32_t c = i;
        for (int bit = 0; bit < 8; ++bit) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
        table[i] = c;
    }
    return table;
}

// `inline`, because this is a header: all source files share one table. A
// constexpr variable is const automatically. Besides being fast, it can't be
// used before it is ready, a real danger for global variables that are
// calculated when the program starts.
inline constexpr std::array<std::uint32_t, 256> crc_table = make_crc_table();

// constexpr functions are inline without saying so.
constexpr std::uint32_t crc32(std::string_view data) {
    std::uint32_t crc = 0xFFFFFFFFu;
    for (char c : data) crc = crc_table[(crc ^ static_cast<unsigned char>(c)) & 0xFF] ^ (crc >> 8);
    return crc ^ 0xFFFFFFFFu;
}

// If somebody breaks the function, the project doesn't even compile.
static_assert(crc32("123456789") == 0xCBF43926u);
