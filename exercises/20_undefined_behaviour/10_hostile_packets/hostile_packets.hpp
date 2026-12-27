// hostile_packets: Checkpoint: a parser that fears nothing
//
// Most security holes in C and C++ programs are in code that reads data from
// strangers: a length that lies, a sum that overflows, a pointer that outlives
// its buffer. Here you write such code, and the tests play the attacker. They
// cut packets off, flip bits and send noise, with the sanitizers switched on.
//
// A packet from a weather station. Numbers are big-endian (highest byte first):
//
//     'W' 'S'   version   count   record ... record   checksum
//      1   1       1        1                             1       bytes
//
//     record:   type   length   payload
//                1       2      `length` bytes
//
//     type 1, name:      the payload is a text, possibly empty. The last one wins.
//     type 2, reading:   int32 thousandths of a degree, uint32 time. length is 8
//     other types:       from the future. Skip the payload.
//
// The checksum is the sum of all bytes before it, modulo 256.
//
// YOUR TASK: write parse and average.
// - parse reads from front to back and reports the FIRST problem it meets.
//   Errors are described at enum class PacketError.
// - The Packet must stay valid when the buffer is gone.
// - average: the mean of all temperatures in thousandths, rounded toward zero,
//   and nothing if there are no readings. Also for extreme values.
//
// Check it:  ./cppling check hostile_packets
// Stuck?     ./cppling hint hostile_packets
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

enum class PacketError {
    truncated,     // the data ends too early, anywhere
    bad_magic,     // doesn't start with 'W' 'S'
    bad_version,   // the version isn't 1
    bad_reading,   // a reading whose length isn't 8
    trailing,      // more data after the checksum
    bad_checksum,  // everything is in its place, but the sum is wrong
};

inline std::expected<Packet, PacketError> parse(std::span<const std::byte> data) {
    // TODO
    (void)data;
    return Packet{};
}

inline std::optional<std::int32_t> average(const std::vector<Reading>& readings) {
    // TODO
    (void)readings;
    return std::nullopt;
}
