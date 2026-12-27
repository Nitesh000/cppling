// byte_order: solution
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
// The shifts work on the value, so nobody has to ask which computer this is.
// Compilers recognise the pattern and turn it into one instruction.
constexpr void put_u32(std::span<std::byte, 4> out, std::uint32_t n) {
    out[0] = static_cast<std::byte>(n >> 24);
    out[1] = static_cast<std::byte>((n >> 16) & 0xFF);
    out[2] = static_cast<std::byte>((n >> 8) & 0xFF);
    out[3] = static_cast<std::byte>(n & 0xFF);
}

// The number in the four bytes, biggest byte first.
constexpr std::uint32_t get_u32(std::span<const std::byte, 4> in) {
    std::uint32_t n = 0;
    // Converting to an *unsigned 32 bit* number first matters: a byte would become
    // an int, and shifting 200 by 24 places overflows an int.
    for (std::byte b : in) n = (n << 8) | std::to_integer<std::uint32_t>(b);
    return n;
}

constexpr std::array<std::byte, 8> encode(const Header& h) {
    std::array<std::byte, 8> out{};
    out[0] = static_cast<std::byte>(magic >> 8);
    out[1] = static_cast<std::byte>(magic & 0xFF);
    out[2] = static_cast<std::byte>(h.version);
    out[3] = static_cast<std::byte>(h.kind);
    put_u32(std::span(out).last<4>(), h.length);
    return out;
}

constexpr std::optional<Header> decode(std::span<const std::byte> in) {
    // Check the size before touching a single byte: input from the network is
    // never to be trusted.
    if (in.size() < 8) return std::nullopt;
    if (in[0] != static_cast<std::byte>(magic >> 8) || in[1] != static_cast<std::byte>(magic & 0xFF)) return std::nullopt;
    Header h;
    h.version = std::to_integer<std::uint8_t>(in[2]);
    if (h.version != 1) return std::nullopt;
    h.kind = std::to_integer<std::uint8_t>(in[3]);
    h.length = get_u32(in.subspan<4, 4>());
    return h;
}

// In code that uses sockets you will also meet htons, htonl, ntohs and ntohl
// ("host to network short" and so on). They are fine for a port number. For whole
// messages, teams often use a format with a generator, such as Protocol Buffers.
