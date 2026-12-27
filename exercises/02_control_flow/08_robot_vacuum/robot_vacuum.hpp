// robot_vacuum: Checkpoint: the robot vacuum cleaner
//
// Time to combine loops, conditions and a switch. Programs that read commands
// one by one are everywhere: game controls, printers, calculators, and even
// the processor in your computer works that way.
//
// A robot stands on the first tile of a corridor. '#' is a dirty tile and '.' a
// clean one, for example "####". The commands are the characters of a text:
//
//     R   one step to the right
//     L   one step to the left
//     C   clean the tile below the robot
//     Q   switch off: ignore everything that follows
//     2 to 9   run the NEXT command that many times: "3R" is the same as "RRR"
//
// More rules:
//   - At both ends of the corridor is a wall. A step into the wall does nothing.
//   - Any other character is ignored, and it also uses up a waiting number:
//     "3xR" goes only one step to the right.
//   - Of two numbers in a row, the last one counts: "35R" is five steps.
//
//     run_robot("#####", "C2RC") returns ".#.##"
//
// You can read and change single characters of a text: floor[0] is the first one,
// and floor[0] = 'x' replaces it. For a digit c, `c - '0'` is its value as int.
//
// YOUR TASK: write both functions. The floor has at least one tile.
//
// Check it:  ./cppling check robot_vacuum
// Stuck?     ./cppling hint robot_vacuum

#pragma once

#include <string>

// How many tiles are still dirty?
inline int count_dirty(const std::string& floor) {
    // TODO
    return 0;
}

// Runs all commands and returns how the floor looks afterwards.
// `floor` is a copy that belongs to this function, so you may change it.
inline std::string run_robot(std::string floor, const std::string& commands) {
    // TODO
    return floor;
}
