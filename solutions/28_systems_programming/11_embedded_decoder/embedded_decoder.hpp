// embedded_decoder: solution

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

template <std::size_t MaxPayload>
class FrameDecoder {
    static_assert(MaxPayload >= 1 && MaxPayload <= 255, "the length is a single byte");

public:
    // Takes the next byte from the wire. Returns true if it completes a good
    // frame. payload() is then valid until the next call.
    constexpr bool feed(std::uint8_t byte) noexcept {
        // No default: if somebody adds a state, the compiler warns about every
        // switch that doesn't handle it (-Wswitch, part of -Wall).
        switch (state_) {
            case State::waiting:
                if (byte == start_byte) state_ = State::length;
                return false;

            case State::length:
                if (byte == 0 || byte > MaxPayload) {
                    ++errors_;
                    state_ = State::waiting;
                    return false;
                }
                expected_ = byte;
                size_ = 0;
                sum_ = 0;
                state_ = State::payload;
                return false;

            case State::payload:
                // The check in State::length guarantees that this index is good.
                // One check at the border replaces checks everywhere.
                buffer_[size_++] = byte;
                sum_ = static_cast<std::uint8_t>(sum_ + byte);
                if (size_ == expected_) state_ = State::checksum;
                return false;

            case State::checksum:
                state_ = State::waiting;
                if (byte == sum_) return true;
                ++errors_;
                return false;
        }
        return false;
    }

    constexpr std::span<const std::uint8_t> payload() const noexcept { return {buffer_.data(), size_}; }
    constexpr unsigned errors() const noexcept { return errors_; }

private:
    static constexpr std::uint8_t start_byte = 0x7E;
    // One byte instead of a string of 32, and a typo is a compile error.
    enum class State : std::uint8_t { waiting, length, payload, checksum };

    unsigned errors_ = 0;
    State state_ = State::waiting;
    std::uint8_t expected_ = 0;
    std::uint8_t size_ = 0;
    std::uint8_t sum_ = 0;
    std::array<std::uint8_t, MaxPayload> buffer_{};
};

// In the interrupt you would only push the byte into a small ring buffer, and run
// the decoder in the main loop: interrupts should be short. Libraries such as the
// ETL (Embedded Template Library) offer containers with a fixed capacity, and
// C++26 brings std::inplace_vector.
