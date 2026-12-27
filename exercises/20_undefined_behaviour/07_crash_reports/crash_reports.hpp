// crash_reports: Quiz: read the crash report
//
// Beginners see fifty lines of rubbish and close the window. Professionals
// read three of them. A report by AddressSanitizer says:
//
//     1. the kind of bug, in the first line
//     2. where the bad read or write happened: a list of calls ("stack trace").
//        #0 is the innermost function, below it stands who called it.
//     3. where the memory came from, and where it was freed
//
// The debugger gdb shows the same list after a crash with the command `bt`
// (backtrace), and even the values of the parameters. The innermost calls are
// often not your code. Go down until you meet a file you know, then ask at
// each step: was this value already wrong when it arrived?
//
// YOUR TASK: open reports.hpp. It has three short programs and their real
// reports. Answer the questions here, with numbers.
//
// Check it:  ./cppling check crash_reports
// Stuck?     ./cppling hint crash_reports
#pragma once

// --- Report 1: inbox.cpp, heap-use-after-free ---
// Which line of inbox.cpp read the dead memory?
constexpr int read_in_line = 0;
// Which line of main() caused the memory to be freed?
constexpr int freed_by_main_in_line = 0;
// How many bytes did the freed block have?
constexpr int freed_bytes = 0;

// --- Report 2: week.cpp, stack-buffer-overflow ---
// Which line of week.cpp read too far?
constexpr int overflow_in_line = 0;
// How many bytes does the array `hours` have? (Its place is [from, to).)
constexpr int array_bytes = 0;
// Which value did i have at that moment? (An int has 4 bytes.)
constexpr int value_of_i = 0;

// --- Report 3: shop.cpp in gdb, segmentation fault ---
// What is the number of the innermost frame that is code from shop.cpp?
constexpr int first_own_frame = -1;
// The null pointer is only passed on by some functions. What is the number of
// the frame in which it was created?
constexpr int guilty_frame = -1;
