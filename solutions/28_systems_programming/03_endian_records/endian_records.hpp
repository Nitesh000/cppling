// endian_records: solution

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
        u8(static_cast<std::uint8_t>(v >> 8));  // the "big end" goes first
        u8(static_cast<std::uint8_t>(v));
    }
    void u32(std::uint32_t v) {
        u16(static_cast<std::uint16_t>(v >> 16));
        u16(static_cast<std::uint16_t>(v));
    }
    void u64(std::uint64_t v) {
        u32(static_cast<std::uint32_t>(v >> 32));
        u32(static_cast<std::uint32_t>(v));
    }
    // A float is 32 bits with a meaning. bit_cast takes the bits, and then they
    // travel like any other u32. A cast to uint32_t would convert the VALUE, and
    // 0.75 would become 0.
    void f32(float v) { u32(std::bit_cast<std::uint32_t>(v)); }
    // A length (u16), then the characters.
    void text(std::string_view s) {
        // Silently cutting the length to 16 bits would write a file that nobody
        // can read again. Better to fail while the data is still there.
        if (s.size() > 0xFFFF) throw std::length_error("text is too long for this format");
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

    std::uint8_t u8() { return static_cast<std::uint8_t>(take(1)[0]); }

    // Two statements, because in `u8() << 8 | u8()` the compiler may call the
    // second u8() first.
    std::uint16_t u16() {
        const unsigned high = u8();
        const unsigned low = u8();
        return static_cast<std::uint16_t>(high << 8 | low);
    }
    std::uint32_t u32() {
        const std::uint32_t high = u16();
        const std::uint32_t low = u16();
        return high << 16 | low;
    }
    std::uint64_t u64() {
        const std::uint64_t high = u32();  // 64 bits wide BEFORE the shift
        const std::uint64_t low = u32();
        return high << 32 | low;
    }
    float f32() { return std::bit_cast<float>(u32()); }

    std::string text() {
        const std::size_t length = u16();
        return std::string(take(length));
    }

private:
    // The only place that touches the input, so one check protects everything.
    // `pos_ + n > size` could overflow for a huge n, this form can't.
    std::string_view take(std::size_t n) {
        if (n > bytes_.size() - pos_) throw std::out_of_range("the data stops too early");
        const auto part = bytes_.substr(pos_, n);
        pos_ += n;
        return part;
    }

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
