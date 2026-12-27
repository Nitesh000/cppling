// market_feed: A million messages per second
//
// An exchange tells everybody what happens, in a tight stream of binary messages.
// JSON would be ten times bigger and much slower. All numbers are big endian. This
// format is a small sister of ITCH, the feed of the Nasdaq:
//
//     every message:   length (2 bytes) | type (1 byte) | body
//                      the length counts the type and the body
//
//     'A'  add order   id (8) | side 'B' or 'S' (1) | quantity (4) | symbol (8) | price (4)
//     'X'  cancel      id (8) | quantity (4)
//     'T'  time        nanoseconds since midnight (8)
//
// The symbol is filled up with spaces: "AAPL    ".
//
// Three habits make such a parser fast. ZERO COPY: the symbol is a string_view into
// the network buffer. NO ALLOCATION. And NO VIRTUAL CALLS: the handler is a template
// parameter, so the compiler can put its code right into the loop.
//
// The network cuts the stream wherever it likes. So a buffer often ends in the middle
// of a message, and the caller has to keep the rest for the next time.
//
// YOUR TASK: complete `parse_feed`. For each complete message, call handler.on_add,
// on_cancel or on_time. Return how many bytes were used by complete messages.
//   - An incomplete message at the end is normal: stop in front of it.
//   - Unknown types are skipped, so an old program survives new messages.
//   - A known type may be LONGER than expected: a newer version has added fields at
//     the end. Ignore them.
//   - Throw FeedError for a length of 0, a known type that is too short, and a side
//     that is neither B nor S.
//
// Check it:  ./cppling check market_feed
// Stuck?     ./cppling hint market_feed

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

template <class Handler>
std::size_t parse_feed(std::span<const std::byte> buffer, Handler&& handler) {
    (void)buffer, (void)handler;
    return 0;  // TODO
}
