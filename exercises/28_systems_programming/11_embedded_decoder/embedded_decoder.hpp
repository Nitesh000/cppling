// embedded_decoder: No heap, no surprises
//
// A sensor sends its measurements over a wire, packed into FRAMES:
//
//     7e   03   10 20 30   60
//     |    |    |          checksum: the sum of the payload, lowest 8 bits
//     |    |    payload
//     |    length of the payload
//     start of a frame
//
// Bytes can get lost or damaged. A decoder is a STATE MACHINE: it remembers
// which part it waits for, and every byte moves it to the next state.
//
// The decoder below works, but it was written for a PC. It must now run on a chip
// with 16 KiB of memory, inside an interrupt. There, `new` is forbidden: it may
// take long, and after weeks of running the free memory is in small pieces, and
// some `new` fails. So embedded code (also cars and aircraft) decides at compile
// time how much memory it needs. Good tools are `enum class` with `switch`, and
// std::array with a counter.
//
// YOUR TASK: rewrite the inside of `FrameDecoder`.
//   - It must never allocate, and the object must be at most 16 bytes bigger
//     than MaxPayload.
//   - It must be trivially destructible and copyable, and no function may throw
//     (mark them noexcept).
//   - The behaviour stays the same. `payload()` may return another type, as long
//     as it converts to std::span<const std::uint8_t>.
//
// Check it:  ./cppling check embedded_decoder
// Stuck?     ./cppling hint embedded_decoder

#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <vector>

template <std::size_t MaxPayload>
class FrameDecoder {
public:
    FrameDecoder() {
        handlers_["waiting"] = [](FrameDecoder& d, std::uint8_t byte) {
            if (byte == 0x7E) d.state_ = "length";
            return false;
        };
        handlers_["length"] = [](FrameDecoder& d, std::uint8_t byte) {
            if (byte == 0 || byte > MaxPayload) {
                ++d.errors_;
                d.state_ = "waiting";
                return false;
            }
            d.expected_ = byte;
            d.payload_ = std::vector<std::uint8_t>();
            d.state_ = "payload";
            return false;
        };
        handlers_["payload"] = [](FrameDecoder& d, std::uint8_t byte) {
            d.payload_.push_back(byte);
            if (d.payload_.size() == d.expected_) d.state_ = "checksum";
            return false;
        };
        handlers_["checksum"] = [](FrameDecoder& d, std::uint8_t byte) {
            unsigned sum = 0;
            for (auto b : d.payload_) sum += b;
            d.state_ = "waiting";
            if (byte == (sum & 0xFF)) return true;
            ++d.errors_;
            return false;
        };
    }

    // Takes the next byte from the wire. Returns true if it completes a good
    // frame. payload() is then valid until the next call.
    bool feed(std::uint8_t byte) { return handlers_.at(state_)(*this, byte); }

    const std::vector<std::uint8_t>& payload() const { return payload_; }

    // How many frames had a bad length or a bad checksum.
    unsigned errors() const { return errors_; }

private:
    std::map<std::string, std::function<bool(FrameDecoder&, std::uint8_t)>> handlers_;
    std::string state_ = "waiting";
    std::vector<std::uint8_t> payload_;
    std::size_t expected_ = 0;
    unsigned errors_ = 0;
};
