// bitset_tuple: solution

#pragma once

#include <bitset>
#include <cstddef>
#include <initializer_list>
#include <sstream>
#include <string>
#include <tuple>

enum class Right { read, write, share, remove };

class Rights {
public:
    Rights() = default;
    Rights(std::initializer_list<Right> rights) {
        for (Right r : rights) allow(r);
    }

    void allow(Right r) { bits_.set(index(r)); }
    void forbid(Right r) { bits_.reset(index(r)); }
    bool has(Right r) const { return bits_.test(index(r)); }
    int count() const { return static_cast<int>(bits_.count()); }

    // The classic "mask" test: of the needed bits, take those we have. Are they still
    // all there? No loop, however many rights there are.
    bool covers(const Rights& needed) const { return (bits_ & needed.bits_) == needed.bits_; }

    friend Rights operator|(const Rights& a, const Rights& b) {
        Rights both;
        both.bits_ = a.bits_ | b.bits_;
        return both;
    }

private:
    // The only place that knows how a Right becomes a position. The class around the
    // bitset is worth it: nobody can confuse Right::write with the bare number 1.
    static std::size_t index(Right r) { return static_cast<std::size_t>(r); }

    std::bitset<4> bits_;
};

struct Version {
    int big = 0;
    int small = 0;
    int fix = 0;
};

inline bool older(const Version& a, const Version& b) {
    // tie makes tuples of references, so nothing is copied. Written with && and || by
    // hand, this is wrong surprisingly often. In your own types, `auto operator<=>(const
    // Version&) const = default;` is even shorter. tie helps when only some members
    // count, or in another order.
    return std::tie(a.big, a.small, a.fix) < std::tie(b.big, b.small, b.fix);
}

template <class... Ts>
std::string join(const std::tuple<Ts...>& values) {
    std::ostringstream out;
    // apply unpacks the tuple into arguments, and the fold with the comma runs once per
    // argument. A tuple can't be used with a normal loop, because each element has
    // another type.
    std::apply(
        [&](const auto&... value) {
            [[maybe_unused]] const char* separator = "";
            ((out << separator << value, separator = ", "), ...);
        },
        values);
    return out.str();
}
