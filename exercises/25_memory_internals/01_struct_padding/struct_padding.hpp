// struct_padding: Gaps between the members
//
// Every type has an ALIGNMENT: the address of an object must be divisible by it. A double (8 bytes, alignment 8) may
// live at address 16 or 24, but not at 20. Members of a struct stay in the order you wrote them, so the compiler
// leaves unused bytes between them where needed. These gaps are called padding:
//
//     struct Sensor { char id; double value; };
//
//     byte   0    1..7      8..15
//           [id] [padding] [value]        sizeof(Sensor) == 16, not 9
//
// The struct itself gets the largest alignment of its members, and its size is rounded up to a multiple of that.
// Otherwise the second element of an array of structs would be misaligned. `sizeof(T)` and `alignof(T)` tell you both
// numbers. With 100 million records in memory, padding is real money.
//
// YOUR TASK: play compiler.
//   1. align_up(n, alignment): the smallest multiple of `alignment` that is not below n. Alignments are powers of two.
//   2. lay_out(members): the offset of every member, plus the size and the alignment of the struct. A struct without
//      members has size 1 and alignment 1.
//   3. smallest_size(members): the size of the struct if you may choose the order of the members.
//   4. Reorder the members of Trade, so that it becomes as small as possible. Keep their names and types.
//
// Check it:  ./cppling check struct_padding
// Stuck?     ./cppling hint struct_padding

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

struct Member {
    std::size_t size;
    std::size_t alignment;
};

struct Layout {
    std::vector<std::size_t> offsets;
    std::size_t size = 0;
    std::size_t alignment = 0;
};

constexpr std::size_t align_up(std::size_t n, std::size_t alignment) {
    return n;  // TODO
}

inline Layout lay_out(const std::vector<Member>& members) {
    return {};  // TODO
}

inline std::size_t smallest_size(std::vector<Member> members) {
    return 0;  // TODO
}

struct Trade {
    bool is_buy;
    double price;
    char venue;
    std::int64_t id;
    bool cancelled;
    std::int32_t quantity;
};
