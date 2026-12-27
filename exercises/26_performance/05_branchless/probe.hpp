// A number that notices when a program makes a decision based on it. You don't need to change this file.
//
// Comparing two probes gives a Bit. A Bit converts to 0 or 1 for free. But when it is used as a bool, in an `if`, `?:`,
// `&&`, `||` or the condition of a loop, that counts as a branch that depends on the data.
#pragma once

#include <cstddef>

struct Bit {
    static inline int branches = 0;
    std::size_t value;

    operator std::size_t() const { return value; }
    explicit operator bool() const {
        ++branches;
        return value != 0;
    }
    friend Bit operator!(Bit b) { return {1 - b.value}; }
    friend Bit operator&(Bit a, Bit b) { return {a.value & b.value}; }
    friend Bit operator|(Bit a, Bit b) { return {a.value | b.value}; }
};

struct Probe {
    static inline int comparisons = 0;
    int value = 0;

    friend Bit operator<(Probe a, Probe b) { return compare(a.value < b.value); }
    friend Bit operator>(Probe a, Probe b) { return compare(a.value > b.value); }
    friend Bit operator<=(Probe a, Probe b) { return compare(a.value <= b.value); }
    friend Bit operator>=(Probe a, Probe b) { return compare(a.value >= b.value); }

private:
    static Bit compare(bool result) {
        ++comparisons;
        return {static_cast<std::size_t>(result)};
    }
};
