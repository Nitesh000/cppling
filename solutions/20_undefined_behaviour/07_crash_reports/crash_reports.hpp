// crash_reports: solution
#pragma once

// Frame #0 below "READ of size 4". print() is only the victim: it got a
// reference that was already dead.
constexpr int read_in_line = 13;
// "freed by": the vector's inner functions, then receive(), then main in line
// 21. The second push_back moved the elements, and `first` was left behind.
constexpr int freed_by_main_in_line = 21;
// "located 0 bytes inside of 4-byte region": room for exactly one int.
constexpr int freed_bytes = 4;

constexpr int overflow_in_line = 6;
// [32, 60) is 28 bytes: 7 ints of 4 bytes.
constexpr int array_bytes = 28;
// The access is at offset 60, the array begins at 32: 28 bytes later is
// element number 7, and the last one is number 6. The real bug is `i <= count`.
constexpr int value_of_i = 7;

// Frame #0 is strlen. A crash inside the standard library nearly always means
// that we handed it something bad.
constexpr int first_own_frame = 1;
// Frames 1 and 2 show text=0x0 and label=0x0: they received the null pointer.
// Frame 3 didn't receive any pointer, so it made it: labels[item] silently
// inserts an entry with a null pointer when the item is unknown.
constexpr int guilty_frame = 3;
