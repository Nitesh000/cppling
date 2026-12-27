// A number whose copy can fail, as if there were no memory left. Don't change it.

#pragma once

#include <stdexcept>

struct Cell {
    int value = 0;

    Cell() = default;
    Cell(int v) : value(v) {}
    Cell(const Cell& o) : value(o.value) { count(); }
    Cell& operator=(const Cell& o) {
        count();
        value = o.value;
        return *this;
    }

    // The copy with this number throws. -1 means that no copy ever fails.
    static inline int fail_at = -1;

private:
    static void count() {
        if (fail_at > 0 && --fail_at == 0) {
            fail_at = -1;
            throw std::runtime_error("no room for another cell");
        }
    }
};
