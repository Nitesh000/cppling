#include "hostile_packets.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <optional>
#include <random>
#include <span>
#include <string>
#include <vector>

namespace {

using Bytes = std::vector<std::uint8_t>;

std::string show(const std::expected<Packet, PacketError>& r) {
    if (r) return "a packet named '" + r->name + "' with " + std::to_string(r->readings.size()) + " readings";
    static const char* names[] = {"truncated", "bad_magic", "bad_version", "bad_reading", "trailing", "bad_checksum"};
    return names[static_cast<int>(r.error())];
}

// The data lies in a block of exactly the right size, so reading a single byte
// too far is noticed. The block is gone when this function returns.
std::expected<Packet, PacketError> feed(const Bytes& bytes) {
    std::unique_ptr<std::byte[]> block(new std::byte[bytes.size()]);
    if (!bytes.empty()) std::memcpy(block.get(), bytes.data(), bytes.size());
    return parse(std::span<const std::byte>(block.get(), bytes.size()));
}

void fails_with(const Bytes& bytes, PacketError expected) {
    auto result = feed(bytes);
    std::string got = show(result), wanted = show(std::unexpected(expected));
    REQUIRE(got == wanted);
}

void add_u32(Bytes& b, std::uint32_t v) {
    for (int shift = 24; shift >= 0; shift -= 8) b.push_back(static_cast<std::uint8_t>(v >> shift));
}

void add_record(Bytes& b, std::uint8_t type, const Bytes& payload) {
    b.push_back(type);
    b.push_back(static_cast<std::uint8_t>(payload.size() >> 8));
    b.push_back(static_cast<std::uint8_t>(payload.size()));
    b.insert(b.end(), payload.begin(), payload.end());
}

void add_reading(Bytes& b, std::int32_t temperature, std::uint32_t time) {
    Bytes p;
    add_u32(p, static_cast<std::uint32_t>(temperature));
    add_u32(p, time);
    add_record(b, 2, p);
}

void add_checksum(Bytes& b) {
    unsigned sum = 0;
    for (std::uint8_t byte : b) sum += byte;
    b.push_back(static_cast<std::uint8_t>(sum));
}

Bytes sample() {
    Bytes b{'W', 'S', 1, 4};
    add_record(b, 1, {'R', 'o', 'o', 'f'});
    add_reading(b, 21500, 1'000);
    add_record(b, 99, {1, 2, 3});  // a type we don't know
    add_reading(b, -4250, 4'000'000'000u);
    add_checksum(b);
    return b;
}

}  // namespace

TEST_CASE("a complete packet") {
    auto result = feed(sample());
    REQUIRE_MESSAGE(result.has_value(), show(result));
    CHECK(result->name == "Roof");
    REQUIRE(result->readings.size() == 2);
    CHECK(result->readings[0].millidegrees == 21500);
    CHECK(result->readings[0].time == 1000u);
    CHECK(result->readings[1].millidegrees == -4250);
    CHECK(result->readings[1].time == 4'000'000'000u);
}

TEST_CASE("a packet without records") {
    Bytes b{'W', 'S', 1, 0};
    add_checksum(b);
    auto result = feed(b);
    REQUIRE_MESSAGE(result.has_value(), show(result));
    CHECK(*result == Packet{});
}

TEST_CASE("long names, empty names, and the last one wins") {
    Bytes b{'W', 'S', 1, 2};
    add_record(b, 1, {});
    add_record(b, 1, Bytes(700, 'x'));
    add_checksum(b);
    auto result = feed(b);
    REQUIRE_MESSAGE(result.has_value(), show(result));
    CHECK(result->name == std::string(700, 'x'));
}

TEST_CASE("wrong beginnings") {
    Bytes b = sample();
    b[0] = 'X';
    fails_with(b, PacketError::bad_magic);
    b = sample();
    b[1] = 's';
    fails_with(b, PacketError::bad_magic);
    b = sample();
    b[2] = 2;
    fails_with(b, PacketError::bad_version);
    fails_with({'H', 'T', 'T', 'P'}, PacketError::bad_magic);
}

TEST_CASE("a packet that is cut off, at every possible place") {
    Bytes whole = sample();
    for (std::size_t n = 0; n < whole.size(); ++n) {
        CAPTURE(n);
        fails_with(Bytes(whole.begin(), whole.begin() + static_cast<std::ptrdiff_t>(n)), PacketError::truncated);
    }
}

TEST_CASE("a length that lies") {
    Bytes b{'W', 'S', 1, 1, 1, 0xFF, 0xFF, 'h', 'i'};
    add_checksum(b);
    fails_with(b, PacketError::truncated);
    Bytes unknown{'W', 'S', 1, 1, 77, 0x80, 0x00, 0};
    fails_with(unknown, PacketError::truncated);
}

TEST_CASE("a reading with a wrong length") {
    for (std::size_t length : {0u, 7u, 9u}) {
        CAPTURE(length);
        Bytes b{'W', 'S', 1, 1};
        add_record(b, 2, Bytes(length, 0));
        add_checksum(b);
        fails_with(b, PacketError::bad_reading);
    }
}

TEST_CASE("too much data, and a wrong checksum") {
    Bytes b = sample();
    b.push_back(0);
    fails_with(b, PacketError::trailing);
    b = sample();
    b.back() ^= 1;
    fails_with(b, PacketError::bad_checksum);
    b = sample();
    b[7] = 'r';  // Roof -> roof
    fails_with(b, PacketError::bad_checksum);
}

TEST_CASE("no single flipped bit goes unnoticed") {
    Bytes whole = sample();
    for (std::size_t i = 0; i < whole.size() * 8; ++i) {
        CAPTURE(i);
        Bytes b = whole;
        b[i / 8] ^= static_cast<std::uint8_t>(1u << (i % 8));
        REQUIRE_FALSE(feed(b).has_value());
    }
}

TEST_CASE("noise is never accepted as something it isn't, and never crashes") {
    std::mt19937 random(2024);
    for (int round = 0; round < 20'000; ++round) {
        Bytes b(random() % 60);
        for (auto& byte : b) byte = static_cast<std::uint8_t>(random() % 4 == 0 ? random() : random() % 12);
        if (b.size() > 3 && round % 8 != 0) {
            b[0] = 'W';
            b[1] = 'S';
            b[2] = 1;
        }
        if (auto r = feed(b)) CHECK(r->readings.size() <= b.size() / 11);
    }
}

TEST_CASE("the average temperature") {
    CHECK(average({}) == std::nullopt);
    CHECK(average({{10, 0}, {21, 0}}) == 15);
    CHECK(average({{-10, 0}, {-21, 0}}) == -15);
    CHECK(average({{INT32_MAX, 0}, {INT32_MAX, 0}, {INT32_MAX, 0}}) == INT32_MAX);
    CHECK(average({{INT32_MIN, 0}, {INT32_MIN, 0}}) == INT32_MIN);
}
