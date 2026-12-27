// mini_shell: Checkpoint: your own shell
//
// Everything from this chapter meets here. A shell reads a line, cuts it into
// commands, and starts programs that are connected with pipes:
//
//     sort < names.txt | uniq -c > result.txt && echo done
//
//     names.txt ─0> sort ─1─[pipe]─0> uniq ─1> result.txt
//
// Every program just reads descriptor 0 and writes descriptor 1. It never knows
// what is behind them. The shell arranges that with `dup2` between fork and
// exec. This idea is more than 50 years old and still one of the best in
// computing.
//
// YOUR TASK: mini_shell.hpp has the types. Work in this order, the tests follow
// the same parts:
//
//   Part 1, `parse`: words are separated by spaces. '...' and "..." keep
//     spaces and special characters as text, also in the middle of a word:
//     a'b c'd is one word. '' is an empty word. The special signs are
//     |  <  >  >>  &&  ||  ;  and they work without spaces around them. Throw
//     SyntaxError for: an open quote, a missing file name after < or >, an empty
//     command next to |, && or ||, and a single &. An empty line has no steps. A
//     ; at the end is fine, but ";;" and a ; at the start are errors.
//   Part 2, programs: run one command, wait, return its exit code. 127 with a
//     message on stderr if the program doesn't exist, 128 + n if signal n killed
//     it. Redirect with < > >>. If a file can't be opened, print a message, don't
//     run the program, and return 1. New files get the mode 0644.
//   Part 3, pipelines: all commands run AT THE SAME TIME. The exit code is the
//     one of the last command. Close every pipe end that a process doesn't need,
//     or somebody waits forever.
//   Part 4, `;` `&&` `||` and the built-in commands `cd dir` and `exit [code]`. A
//     built-in only needs to work as the only command of its pipeline. `cd` to a
//     missing directory returns 1. After `exit`, nothing on the line runs. Why
//     can't `cd` be a normal program?
//
// Check it:  ./cppling check mini_shell
// Stuck?     ./cppling hint mini_shell

#include "mini_shell.hpp"

#include <fcntl.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cerrno>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

// Part 1
std::vector<Step> parse(std::string_view line) {
    (void)line;
    return {};  // TODO
}

// Parts 2 and 3, and the built-in commands of part 4
int Shell::run_pipeline(const Pipeline& pipeline) {
    (void)pipeline;
    return 0;  // TODO
}

// Part 4
int Shell::run(std::string_view line) {
    (void)line;
    return last_;  // TODO
}
