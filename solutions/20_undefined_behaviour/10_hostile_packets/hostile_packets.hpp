// hostile_packets: solution
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <vector>

struct Reading {
    std::int32_t millidegrees = 0;
    std::uint32_t time = 0;
    bool operator==(const Reading&) const = default;
};

struct Packet {
    std::string name;
    std::vector<Reading> readings;
    bool operator==(const Packet&) const = default;
};

enum class PacketError { truncated, bad_magic, bad_version, bad_reading, trailing, bad_checksum };

// The central idea: ONE small class may touch the bytes, and it can't read too
// far. The code that knows the format has no indexes and no lengths to get
// wrong. Every serious parser has such a "cursor" or "reader".
class Reader {
public:
    explicit Reader(std::span<const std::byte> data) : rest_(data) {}

    std::size_t left() const { return rest_.size(); }

    // Compare n with what is left. `position + n > size` could overflow.
    std::optional<std::span<const std::byte>> bytes(std::size_t n) {
        if (n > rest_.size()) return std::nullopt;
        auto front = rest_.first(n);
        rest_ = rest_.subspan(n);
        return front;
    }

    // A big-endian number of up to 4 bytes. Shifting has no alignment and no
    // byte order problems. Unsigned, because shifts into a sign bit are ugly.
    std::optional<std::uint32_t> number(std::size_t size) {
        auto raw = bytes(size);
        if (!raw) return std::nullopt;
        std::uint32_t value = 0;
        for (std::byte b : *raw) value = value << 8 | std::to_integer<std::uint32_t>(b);
        return value;
    }

private:
    std::span<const std::byte> rest_;
};

inline std::expected<Packet, PacketError> parse(std::span<const std::byte> data) {
    using enum PacketError;
    Reader in(data);

    // Byte by byte, so that "W" alone is truncated, but "X" is no packet at all.
    for (std::uint32_t expected : {'W', 'S'}) {
        auto letter = in.number(1);
        if (!letter) return std::unexpected(truncated);
        if (*letter != expected) return std::unexpected(bad_magic);
    }
    auto version = in.number(1);
    if (!version) return std::unexpected(truncated);
    if (*version != 1) return std::unexpected(bad_version);
    auto count = in.number(1);
    if (!count) return std::unexpected(truncated);

    // Never reserve memory for a number the stranger claims. One byte is
    // harmless; with a 32-bit count, a tiny packet could ask for gigabytes.
    Packet packet;
    for (std::uint32_t i = 0; i < *count; ++i) {
        auto type = in.number(1);
        auto length = in.number(2);
        if (!type || !length) return std::unexpected(truncated);
        auto payload = in.bytes(*length);
        if (!payload) return std::unexpected(truncated);

        if (*type == 1) {
            // A copy, not a string_view: the buffer belongs to somebody else.
            packet.name.clear();
            for (std::byte b : *payload) packet.name += static_cast<char>(b);
        } else if (*type == 2) {
            if (payload->size() != 8) return std::unexpected(bad_reading);
            Reader fields(*payload);
            // Unsigned to signed is well defined since C++20.
            auto temperature = static_cast<std::int32_t>(*fields.number(4));
            packet.readings.push_back({temperature, *fields.number(4)});
        }
        // Unknown types were skipped by in.bytes(). So version 1 programs can
        // read packets of stations with newer features.
    }

    auto checksum = in.number(1);
    if (!checksum) return std::unexpected(truncated);
    if (in.left() > 0) return std::unexpected(trailing);
    std::uint32_t sum = 0;
    for (std::byte b : data.first(data.size() - 1)) sum += std::to_integer<std::uint32_t>(b);
    if (sum % 256 != *checksum) return std::unexpected(bad_checksum);
    // A checksum finds accidents. Against an attacker you need a signature.
    return packet;
}

inline std::optional<std::int32_t> average(const std::vector<Reading>& readings) {
    if (readings.empty()) return std::nullopt;
    std::int64_t sum = 0;  // room for 4 billion extreme values
    for (const Reading& r : readings) sum += r.millidegrees;
    // Careful: size() is unsigned. Without the cast, a negative sum would turn
    // into a huge positive number before the division.
    return static_cast<std::int32_t>(sum / static_cast<std::int64_t>(readings.size()));
}
