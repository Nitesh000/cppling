// robot_vacuum: solution

#pragma once

#include <cstddef>
#include <string>

inline int count_dirty(const std::string& floor) {
    int dirty{0};
    for (char tile : floor) {
        if (tile == '#') {
            ++dirty;
        }
    }
    return dirty;
}

inline std::string run_robot(std::string floor, const std::string& commands) {
    // Everything the robot has to remember between two commands lives here, before
    // the loop. std::size_t is the type of positions and sizes. It has no
    // negative values, so 0 - 1 would become a gigantic number. That is why the
    // left wall is checked before the step, and not afterwards.
    std::size_t position{0};
    int repeat{1};

    for (char command : commands) {
        // The two commands that work differently are dealt with first.
        // `return` also avoids a trap: inside the switch below, `break` would
        // leave the switch, not the loop.
        if (command == 'Q') {
            return floor;
        }
        if (command >= '2' && command <= '9') {
            repeat = command - '0';
            continue;  // keep the number for the next round
        }

        for (int i = 0; i < repeat; ++i) {
            switch (command) {
                case 'R':
                    // position + 1 < size, not position < size - 1. Both work here,
                    // but the second goes wrong for size 0: a good habit.
                    if (position + 1 < floor.size()) {
                        ++position;
                    }
                    break;
                case 'L':
                    if (position > 0) {
                        --position;
                    }
                    break;
                case 'C': floor[position] = '.'; break;
                default: break;  // unknown: do nothing, on purpose
            }
        }
        repeat = 1;  // the number is used up, also by unknown commands
    }
    return floor;
}
