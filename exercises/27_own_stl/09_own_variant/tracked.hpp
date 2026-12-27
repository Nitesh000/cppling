// A value that watches how it is treated. You don't need to change this file.
#pragma once

#include <compare>
#include <stdexcept>

struct Tracked {
    static inline int alive = 0;       // objects that exist now
    static inline int copies = 0;
    static inline int moves = 0;
    static inline int misuse = 0;      // something was done with memory that holds no object
    static inline int copies_left = -1;  // the copy after this many throws; -1 means never

    static void reset() {
        alive = copies = moves = misuse = 0;
        copies_left = -1;
    }

    int value = 0;

    Tracked(int v = 0) : value(v), self_(this) { ++alive; }
    Tracked(const Tracked& o) : value(o.value), self_(this) {
        o.check();
        may_throw();
        ++copies;
        ++alive;
    }
    Tracked(Tracked&& o) noexcept : value(o.value), self_(this) {
        o.check();
        o.value = -1;
        ++moves;
        ++alive;
    }
    Tracked& operator=(const Tracked& o) {
        check();
        o.check();
        may_throw();
        value = o.value;
        ++copies;
        return *this;
    }
    Tracked& operator=(Tracked&& o) noexcept {
        check();
        o.check();
        if (this != &o) {
            value = o.value;
            o.value = -1;
        }
        ++moves;
        return *this;
    }
    ~Tracked() {
        check();
        self_ = nullptr;
        --alive;
    }

    friend bool operator==(const Tracked& a, const Tracked& b) { return a.value == b.value; }
    friend auto operator<=>(const Tracked& a, const Tracked& b) { return a.value <=> b.value; }

private:
    void check() const {
        if (self_ != this) ++misuse;
    }
    static void may_throw() {
        if (copies_left == 0) throw std::runtime_error("this copy fails");
        if (copies_left > 0) --copies_left;
    }

    const Tracked* self_;
};
