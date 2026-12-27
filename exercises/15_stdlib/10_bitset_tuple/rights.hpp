// bitset_tuple: Small helpers: bitset and tuple
//
// std::bitset<N> is a row of N switches. It packs them tightly and does operations on
// all of them at once:
//
//     std::bitset<7> open;            // 0000000, one for each weekday
//     open.set(0);  open.set(4);      // also: reset(i), flip(i), test(i)
//     open.count()                    // 2. Also: any(), none(), all()
//     open & holidays                 // both; | either; ~ turned around
//
// std::tuple holds a fixed number of values of different types. It is good for short
// jobs. For anything that lives longer, a struct with names is easier to read.
//
//     std::tie(a.year, a.month) < std::tie(b.year, b.month)     // compare in this order
//     std::apply(f, std::tuple{1, "x"})                         // calls f(1, "x")
//
// YOUR TASK: write the functions. `Rights` manages what a user may do.
//
// Check it:  ./cppling check bitset_tuple
// Stuck?     ./cppling hint bitset_tuple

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
        // TODO
    }

    void allow(Right r) {
        // TODO
    }

    void forbid(Right r) {
        // TODO
    }

    bool has(Right r) const {
        return false;  // TODO
    }

    int count() const {
        return -1;  // TODO
    }

    // Are all of the needed rights there? More than needed is fine.
    bool covers(const Rights& needed) const {
        return false;  // TODO
    }

    // Everything that a or b has.
    friend Rights operator|(const Rights& a, const Rights& b) {
        return {};  // TODO
    }

private:
    std::bitset<4> bits_;
};

struct Version {
    int big = 0;
    int small = 0;
    int fix = 0;
};

// 1.9.0 is older than 1.10.0. No version is older than itself.
inline bool older(const Version& a, const Version& b) {
    return false;  // TODO
}

// The values of any tuple with ", " between them: (1, "x", 2.5) gives "1, x, 2.5". Every
// value can be written with <<.
template <class... Ts>
std::string join(const std::tuple<Ts...>& values) {
    return "";  // TODO
}
