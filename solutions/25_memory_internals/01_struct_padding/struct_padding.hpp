// struct_padding: solution

#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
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

// (n + a - 1) / a * a works for every a. For powers of two, allocators use this form: adding a - 1 steps over the next
// multiple, and the mask then clears the low bits. You will meet this line in every memory allocator.
constexpr std::size_t align_up(std::size_t n, std::size_t alignment) {
    return (n + alignment - 1) & ~(alignment - 1);
}

inline Layout lay_out(const std::vector<Member>& members) {
    Layout l{.offsets = {}, .size = 0, .alignment = 1};
    for (const auto& m : members) {
        const auto offset = align_up(l.size, m.alignment);
        l.offsets.push_back(offset);
        l.size = offset + m.size;
        l.alignment = std::max(l.alignment, m.alignment);
    }
    // Two different objects need two different addresses, so even an empty struct takes a byte.
    l.size = align_up(std::max<std::size_t>(l.size, 1), l.alignment);
    return l;
}

inline std::size_t smallest_size(std::vector<Member> members) {
    // Strictest alignment first. The size of a type is always a multiple of its alignment, so in this order every
    // member ends where the next one may begin: no gaps, except at the very end.
    std::ranges::sort(members, std::greater{}, &Member::alignment);
    return lay_out(members).size;
}

// 40 bytes became 24. In real code, group members by meaning first, and reorder only the structs you have millions of.
// `clang++ -Wpadded` reports padding, and the tool `pahole` prints the layout of the structs in a finished program.
struct Trade {
    double price;
    std::int64_t id;
    std::int32_t quantity;
    char venue;
    bool is_buy;
    bool cancelled;
};
