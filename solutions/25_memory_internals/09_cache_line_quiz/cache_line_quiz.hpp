// cache_line_quiz: solution

#pragma once

// 1024 ints * 4 bytes = 4096 bytes = 64 lines.
constexpr int question_1 = 64;

// A sixteenth of the work, but the same number of lines, so on a real machine it takes nearly as long. Counting
// operations ("big O") isn't enough to predict speed.
constexpr int question_2 = 64;

// Every score drags 60 unused bytes along: one miss per player.
constexpr int question_3 = 1000;

// 4000 / 64 = 62.5, so 63 lines. This is the reason for "structure of arrays", which you'll build in the next chapter.
constexpr int question_4 = 63;

// 65536 ints / 16 per line.
constexpr int question_5 = 4096;

// Each read jumps 1024 bytes ahead. All 256 lines of a column fall into only 4 of the 64 sets, so each is thrown out long
// before the next column needs it. Every single read misses: 16 times more than row by row. If you must go down the
// columns, as matrix multiplication does, work in small square blocks ("cache blocking").
constexpr int question_6 = 65536;

// Everything still fits, the second pass is free.
constexpr int question_7 = 0;

// Twice the size of the cache. With "least recently used", each line leaves just before it is needed again, so the
// second pass is as slow as the first: 65536 / 64. Real programs get much slower at the moment when their data
// outgrows a cache. Tools such as `perf stat -e cache-misses` or `valgrind --tool=cachegrind` count this for you.
constexpr int question_8 = 1024;
