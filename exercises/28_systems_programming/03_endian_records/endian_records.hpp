// endian_records: Bug hunt: the score from another planet
//
// The number 0x12345678 needs 4 bytes. In which order? There are two habits:
//
//     big endian      12 34 56 78     network protocols, many file formats
//     little endian   78 56 34 12     the memory of almost every computer today
//
// So copying an int straight into a file or socket gives different bytes on
// different machines. A format must DEFINE its order, and code should build the
// numbers from bytes with shifts. Shifts work on values, not on memory, so the
// same code is right on every machine:
//
//     unsigned value = (unsigned{first} << 8) | second;     // big endian, 2 bytes
//
// Three traps wait here. `char` may be signed, so the byte 0xF0 can turn into
// -16. Small types become `int` before a shift, and an int has only 32 bits.
// And data from outside may stop too early.
//
// YOUR TASK: the high score file below is big endian. Old test files come out
// wrong, and a damaged file even crashed the game. Find the bugs. Keep the
// function names. Reading past the end must throw std::out_of_range, and writing
// a text that is too long for its 16-bit length must throw std::length_error.
//
// Check it:  ./cppling check endian_records
// Stuck?     ./cppling hint endian_records

#pragma once

#include <bit>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>

// Appends numbers to a string of raw bytes, big endian.
class ByteWriter {
public:
    void u8(std::uint8_t v) { bytes_ += static_cast<char>(v); }
    void u16(std::uint16_t v) {
        u8(static_cast<std::uint8_t>(v));
        u8(static_cast<std::uint8_t>(v >> 8));
    }
    void u32(std::uint32_t v) {
        u8(static_cast<std::uint8_t>(v >> 24));
        u8(static_cast<std::uint8_t>(v >> 16));
        u8(static_cast<std::uint8_t>(v >> 8));
        u8(static_cast<std::uint8_t>(v));
    }
    void u64(std::uint64_t v) {
        u32(static_cast<std::uint32_t>(v >> 32));
        u32(static_cast<std::uint32_t>(v));
    }
    void f32(float v) { u32(static_cast<std::uint32_t>(v)); }
    // A length (u16), then the characters.
    void text(std::string_view s) {
        u16(static_cast<std::uint16_t>(s.size()));
        bytes_ += s;
    }

    const std::string& bytes() const { return bytes_; }

private:
    std::string bytes_;
};

// Takes the numbers out again, in the same order.
class ByteReader {
public:
    explicit ByteReader(std::string_view bytes) : bytes_(bytes) {}

    std::uint8_t u8() { return static_cast<std::uint8_t>(bytes_[pos_++]); }
    std::uint16_t u16() {
        const int high = bytes_[pos_++];
        const int low = bytes_[pos_++];
        return static_cast<std::uint16_t>(high << 8 | low);
    }
    std::uint32_t u32() {
        const std::uint32_t high = u16();
        const std::uint32_t low = u16();
        return high << 16 | low;
    }
    std::uint64_t u64() {
        const auto high = u32();
        const auto low = u32();
        return static_cast<std::uint64_t>(high << 16) << 16 | low;
    }
    float f32() { return static_cast<float>(u32()); }

    std::string text() {
        const std::size_t length = u16();
        std::string result(bytes_.substr(pos_, length));
        pos_ += length;
        return result;
    }

private:

    std::string_view bytes_;
    std::size_t pos_ = 0;
};

struct Score {
    std::string player;
    std::uint64_t points = 0;
    float accuracy = 0;
    std::uint16_t level = 0;

    bool operator==(const Score&) const = default;
};

inline std::string save(const Score& s) {
    ByteWriter out;
    out.text(s.player);
    out.u64(s.points);
    out.f32(s.accuracy);
    out.u16(s.level);
    return out.bytes();
}

inline Score load(std::string_view bytes) {
    ByteReader in(bytes);
    Score s;
    s.player = in.text();
    s.points = in.u64();
    s.accuracy = in.f32();
    s.level = in.u16();
    return s;
}
