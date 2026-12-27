// short_reads: Bug hunt: the message that came in halves
//
// "It works on my computer, but in production one message in a thousand is broken."
// This is the most common bug in network code. TCP is a stream: one `write` can
// arrive as three `read`s, or three writes as one. On your own computer it nearly
// always arrives in one piece, so nobody notices.
//
// The fix is *framing*: each message says how long it is. We put 4 bytes with the
// length in front, biggest byte first:
//
//     00 00 00 05 h e l l o 00 00 00 02 h i
//     '----5----'           '----2----'
//
// YOUR TASK: the code below knows the format, but it trusts the network. Repair it:
//
// * Messages survive whatever way the stream cuts them up, in both directions.
// * A call that fails with errno == EINTR (interrupted by a signal) is repeated. All
//   other errors throw a std::system_error.
// * The end of the stream *between* two messages is normal: std::nullopt. In the
//   middle of one (also in the middle of the length) throw a std::runtime_error.
// * A length above max_message throws a std::length_error, before any memory is
//   reserved for it. This is also checked when writing.
//
// Check it:  ./cppling check short_reads
// Stuck?     ./cppling hint short_reads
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

inline void write_message(Stream& s, std::string_view message) {
    auto n = static_cast<std::uint32_t>(message.size());
    std::string frame;
    for (int shift : {24, 16, 8, 0}) frame += static_cast<char>((n >> shift) & 0xFF);
    frame += message;
    s.write(frame.data(), frame.size());
}

// The next message, or std::nullopt if the other side has finished.
inline std::optional<std::string> read_message(Stream& s) {
    unsigned char size[4];
    if (s.read(reinterpret_cast<char*>(size), 4) <= 0) return std::nullopt;
    std::uint32_t n = 0;
    for (unsigned char byte : size) n = (n << 8) | byte;
    std::string message(n, '\0');
    s.read(message.data(), n);
    return message;
}
