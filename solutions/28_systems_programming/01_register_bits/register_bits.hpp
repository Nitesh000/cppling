// register_bits: solution

#pragma once

#include <cstdint>

struct Field {
    unsigned shift;
    unsigned width;  // 1 to 32
};

namespace uart {
inline constexpr Field enable{0, 1};
inline constexpr Field parity{1, 2};
inline constexpr Field data_bits{3, 4};
inline constexpr Field divisor{16, 16};
}  // namespace uart

constexpr std::uint32_t mask(Field f) {
    // Start with all ones and push the surplus out at the top. The common
    // `(1u << width) - 1` is undefined for a width of 32.
    return (~std::uint32_t{0} >> (32 - f.width)) << f.shift;
}

template <class Register>
std::uint32_t read_field(const Register& reg, Field f) {
    const std::uint32_t value = reg;
    return (value & mask(f)) >> f.shift;
}

template <class Register>
void write_field(Register& reg, Field f, std::uint32_t value) {
    // One read into a local copy, all the work there, one write back. With
    // `reg = reg & ~m; reg = reg | v;` the device would see the field as 0 for a
    // moment: a serial port with divisor 0 is not what you want.
    //
    // This "read-modify-write" is not atomic. If an interrupt handler changes
    // the same register, drivers disable interrupts around it, or use the
    // separate SET and CLEAR registers that many chips have for this reason.
    const std::uint32_t old = reg;
    reg = (old & ~mask(f)) | ((value << f.shift) & mask(f));
}

template <class Register>
void clear_flags(Register& status, std::uint32_t flags) {
    // No `status = status | flags` here! It would write back a 1 for every flag
    // that happens to be set, and so clear events nobody has handled yet.
    // This is one of the most common driver bugs.
    status = flags;
}
