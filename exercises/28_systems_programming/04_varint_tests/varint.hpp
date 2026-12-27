// Variable-length integers, as used by Protocol Buffers, SQLite and WebAssembly.
//
// Each byte carries 7 bits of the number, the lowest bits first. The top bit of
// a byte says "more bytes follow".
//
//     5      ->  05
//     300    ->  ac 02          300 = 0b10'0101100
//
// A uint64_t needs at most 10 bytes.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

inline std::string encode_varint(std::uint64_t value) {
    std::string out;
    while (value >= 0x80) {
        out += static_cast<char>((value & 0x7F) | 0x80);
        value >>= 7;
    }
    out += static_cast<char>(value);
    return out;
}

struct Decoded {
    std::uint64_t value;
    std::size_t length;  // how many bytes were used
};

// Reads one number from the start of `bytes`. More data may follow it.
// nullopt if the data stops in the middle, or if the number needs more than 64 bits.
inline std::optional<Decoded> decode_varint(std::string_view bytes) {
    std::uint64_t value = 0;
    for (std::size_t i = 0; i < bytes.size(); ++i) {
        const auto byte = static_cast<unsigned char>(bytes[i]);
        const std::uint64_t part = byte & 0x7F;
        if (i == 9 && byte > 1) return std::nullopt;  // the tenth byte has room for 1 bit
        value |= part << (7 * i);
        if ((byte & 0x80) == 0) return Decoded{value, i + 1};
    }
    return std::nullopt;
}
