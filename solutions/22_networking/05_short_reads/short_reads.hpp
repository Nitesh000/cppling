// short_reads: solution
#pragma once

#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>

#include "stream.hpp"

inline constexpr std::size_t max_message = 1024 * 1024;

// Reads until `size` bytes are there or the stream ends. Returns how many it got.
// Nearly every network program has a function like this one ("read_full", "readn").
// All the special cases live here, once, and the protocol code stays simple.
inline std::size_t read_full(Stream& s, char* buffer, std::size_t size) {
    std::size_t got = 0;
    while (got < size) {
        long n = s.read(buffer + got, size - got);
        if (n < 0 && errno == EINTR) continue;
        if (n < 0) throw std::system_error(errno, std::generic_category(), "read");
        if (n == 0) break;
        got += static_cast<std::size_t>(n);
    }
    return got;
}

inline void write_full(Stream& s, std::string_view data) {
    while (!data.empty()) {
        long n = s.write(data.data(), data.size());
        if (n < 0 && errno == EINTR) continue;
        if (n < 0) throw std::system_error(errno, std::generic_category(), "write");
        data.remove_prefix(static_cast<std::size_t>(n));
    }
}

inline void write_message(Stream& s, std::string_view message) {
    // Check before the cast: 5 GB would silently become a small 32 bit number.
    if (message.size() > max_message) throw std::length_error("message too long");
    auto n = static_cast<std::uint32_t>(message.size());
    std::string frame;
    frame.reserve(4 + message.size());
    for (int shift : {24, 16, 8, 0}) frame += static_cast<char>((n >> shift) & 0xFF);
    frame += message;
    // One write for both parts: two would often mean two packets on the network.
    write_full(s, frame);
}

inline std::optional<std::string> read_message(Stream& s) {
    unsigned char size[4];
    std::size_t got = read_full(s, reinterpret_cast<char*>(size), 4);
    if (got == 0) return std::nullopt;  // the other side stopped between messages: fine
    if (got < 4) throw std::runtime_error("the stream ended inside a length");
    std::uint32_t n = 0;
    for (unsigned char byte : size) n = (n << 8) | byte;
    // Without the limit, 4 bytes from anybody make us reserve 4 GB.
    if (n > max_message) throw std::length_error("message too long");
    std::string message(n, '\0');
    if (read_full(s, message.data(), n) < n) throw std::runtime_error("the stream ended inside a message");
    return message;
}
