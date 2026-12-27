// byte_order: Which end first?
//
// A number such as 0x0A0B0C0D takes four bytes. In which order? Your computer
// probably stores the *smallest* part first (little endian): 0D 0C 0B 0A. Network
// protocols agreed on the *biggest* part first (big endian): 0A 0B 0C 0D.
//
// Copying a struct straight into a socket therefore goes wrong: the byte order
// differs, and so does the padding between members. Professionals write every
// field byte by byte. Shifts work on the *value*, so the same code is correct on
// every computer:
//
//     auto low    = static_cast<std::byte>(n & 0xFF);          // the last 8 bits
//     auto second = static_cast<std::byte>((n >> 8) & 0xFF);   // the 8 bits before
//
// Our protocol starts each message with this header of 8 bytes:
//
//     +-------+-------+---------+------+-------------------------------+
//     | magic (2)     | version | kind | length of the body (4)        |
//     | 0xC0  | 0xDE  | (1)     | (1)  | biggest byte first            |
//     +-------+-------+---------+------+-------------------------------+
//
// YOUR TASK: write the four functions. `decode` returns std::nullopt if there are
// fewer than 8 bytes, if the magic number is wrong, or if the version isn't 1.
// Extra bytes after the header are fine: they belong to the body.
// Use no reinterpret_cast, memcpy, htons or std::byteswap here.
//
// Check it:  ./cppling check byte_order
// Stuck?     ./cppling hint byte_order
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

struct Header {
    std::uint8_t version = 1;
    std::uint8_t kind = 0;
    std::uint32_t length = 0;
    bool operator==(const Header&) const = default;
};

inline constexpr std::uint16_t magic = 0xC0DE;

// Writes n into the first four bytes of `out`, biggest byte first.
constexpr void put_u32(std::span<std::byte, 4> out, std::uint32_t n) {
    // TODO
    (void)out;
    (void)n;
}

// The number in the four bytes, biggest byte first.
constexpr std::uint32_t get_u32(std::span<const std::byte, 4> in) {
    // TODO
    (void)in;
    return 0;
}

constexpr std::array<std::byte, 8> encode(const Header& h) {
    std::array<std::byte, 8> out{};
    // TODO
    (void)h;
    return out;
}

constexpr std::optional<Header> decode(std::span<const std::byte> in) {
    // TODO
    (void)in;
    return std::nullopt;
}
