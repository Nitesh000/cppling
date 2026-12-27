// register_bits: Talking to hardware, bit by bit
//
// A microcontroller controls its devices through REGISTERS: numbers at fixed
// addresses, where every group of bits means something. This one belongs to a
// serial port:
//
//     bit   31 ............ 16  15 ... 7  6 .. 3   2 .. 1   0
//           [    divisor     ]  [unused]  [bits]  [parity]  [on]
//
// A group of bits is a FIELD: where it starts (shift) and how many bits it has
// (width). A MASK has a 1 for each bit you care about. With a mask you can
//
//     x & m      keep only those bits          x | m    switch them on
//     x & ~m     switch them off               m << 4   move the mask up
//
// Registers are not normal memory. The hardware notices EVERY read and write.
// Writing a register in two steps would show the device a half-finished value,
// and some flags react to being written: in a "write 1 to clear" register, a 1
// clears that flag, and a 0 leaves it alone.
//
// YOUR TASK: complete the four functions. `Register` is anything that can be
// read like a number and assigned a number.
//   - `mask`: a 1 for each bit of the field. A field may be 32 bits wide, and
//     shifting a 32-bit number by 32 is undefined behaviour.
//   - `read_field`: the value of the field, moved down to bit 0.
//   - `write_field`: change this field only. Bits of `value` that don't fit are
//     dropped. Read the register exactly once and write it exactly once.
//   - `clear_flags`: for a "write 1 to clear" register. Clear the given flags
//     and no others.
//
// Check it:  ./cppling check register_bits
// Stuck?     ./cppling hint register_bits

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
    (void)f;
    return 0;  // TODO
}

template <class Register>
std::uint32_t read_field([[maybe_unused]] const Register& reg, [[maybe_unused]] Field f) {
    return 0;  // TODO
}

template <class Register>
void write_field([[maybe_unused]] Register& reg, [[maybe_unused]] Field f, [[maybe_unused]] std::uint32_t value) {
    // TODO
}

template <class Register>
void clear_flags([[maybe_unused]] Register& status, [[maybe_unused]] std::uint32_t flags) {
    // TODO
}
