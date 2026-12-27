// market_feed: solution

#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <string_view>

struct FeedError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

enum class Side : char { buy = 'B', sell = 'S' };

struct AddOrder {
    std::uint64_t id = 0;
    Side side = Side::buy;
    std::uint32_t quantity = 0;
    std::string_view symbol;  // without the spaces, points into the buffer
    std::uint32_t price = 0;
};

struct CancelOrder {
    std::uint64_t id = 0;
    std::uint32_t quantity = 0;
};

namespace detail {
// Reads a big endian number. No reinterpret_cast: the bytes may lie at an odd address,
// and that is undefined behaviour. Compilers recognise this loop and make a single
// load plus a byte swap out of it.
template <class T>
T big_endian(const std::byte* p) {
    T value = 0;
    for (std::size_t i = 0; i < sizeof(T); ++i) value = static_cast<T>(value << 8 | std::to_integer<T>(p[i]));
    return value;
}

inline std::string_view trimmed_text(const std::byte* p, std::size_t size) {
    // Looking at bytes as char is always allowed.
    const std::string_view text(reinterpret_cast<const char*>(p), size);
    return text.substr(0, text.find_last_not_of(' ') + 1);  // npos + 1 is 0
}
}  // namespace detail

template <class Handler>
std::size_t parse_feed(std::span<const std::byte> buffer, Handler&& handler) {
    using detail::big_endian;
    std::size_t used = 0;

    while (buffer.size() - used >= 2) {
        const std::byte* const start = buffer.data() + used;
        const std::size_t length = big_endian<std::uint16_t>(start);
        if (length == 0) throw FeedError("a message with length 0");
        if (buffer.size() - used - 2 < length) break;  // the rest comes later

        const char type = std::to_integer<char>(start[2]);
        const std::byte* const body = start + 3;
        const std::size_t body_size = length - 1;
        // One check per message covers all its fields. Afterwards the offsets are
        // constants, and the compiler produces straight code without branches.
        const auto need = [body_size](std::size_t size) {
            if (body_size < size) throw FeedError("a message is too short for its type");
        };

        switch (type) {
            case 'A': {
                need(25);
                const char side = std::to_integer<char>(body[8]);
                if (side != 'B' && side != 'S') throw FeedError("a side must be B or S");
                handler.on_add(AddOrder{big_endian<std::uint64_t>(body), static_cast<Side>(side),
                                        big_endian<std::uint32_t>(body + 9), detail::trimmed_text(body + 13, 8),
                                        big_endian<std::uint32_t>(body + 21)});
                break;
            }
            case 'X':
                need(12);
                handler.on_cancel(CancelOrder{big_endian<std::uint64_t>(body), big_endian<std::uint32_t>(body + 8)});
                break;
            case 'T':
                need(8);
                handler.on_time(big_endian<std::uint64_t>(body));
                break;
            default:
                break;  // from the future: skip it
        }
        // Always go on by the length in the message, not by the size we know. This is
        // what allows a format to grow.
        used += 2 + length;
    }
    return used;
}
