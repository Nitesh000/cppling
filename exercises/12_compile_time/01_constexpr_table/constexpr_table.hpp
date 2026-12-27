// constexpr_table: Work done before the program starts
//
// A checksum shows whether data was damaged on its way. CRC-32 is used in zip
// files, PNG images and network cards. It needs a table with 256 numbers, and
// this program calculates the table every time it starts.
//
// The compiler can do that. A `constexpr` function may run at compile time, and
// a `constexpr` variable must be calculated there:
//
//     constexpr int square(int x) { return x * x; }
//
//     constexpr int area = square(12);     // the program contains just 144
//     static_assert(square(3) == 9);       // a test that costs nothing
//     int n = read_number();
//     int m = square(n);                   // works as before, at run time
//
// Inside of a constexpr function most of C++ is allowed: loops, variables, even
// std::vector. But memory that was allocated at compile time must be gone at
// the end, so a constexpr variable can't be a std::vector. A std::array can.
//
// YOUR TASK: let the compiler do the work.
//   - crc_table must be a constexpr variable.
//   - crc32 must be usable at compile time too.
//   - Add a static_assert that checks crc32("123456789") == 0xCBF43926, the
//     official test value.
// The results must stay the same.
//
// Check it:  ./cppling check constexpr_table
// Stuck?     ./cppling hint constexpr_table

#pragma once

#include <cstdint>
#include <string_view>
#include <vector>

inline std::vector<std::uint32_t> make_crc_table() {
    std::vector<std::uint32_t> table;
    for (std::uint32_t i = 0; i < 256; ++i) {
        std::uint32_t c = i;
        for (int bit = 0; bit < 8; ++bit) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
        table.push_back(c);
    }
    return table;
}

inline const std::vector<std::uint32_t> crc_table = make_crc_table();

inline std::uint32_t crc32(std::string_view data) {
    std::uint32_t crc = 0xFFFFFFFFu;
    for (char c : data) crc = crc_table[(crc ^ static_cast<unsigned char>(c)) & 0xFF] ^ (crc >> 8);
    return crc ^ 0xFFFFFFFFu;
}
