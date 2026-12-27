// cache_line_quiz: Quiz: counting cache misses
//
// Adding two numbers takes a CPU less than a nanosecond. Fetching one from main memory takes about 100. That's why each
// CPU core has small, fast caches (about 32 KB in the first level). Memory travels only in whole CACHE LINES of 64
// bytes: when you read one int, its 15 neighbours come along for free.
//
//     memory:  |  line 0  |  line 1  |  line 2  | ...      reading a[0] is a MISS: line 0 is fetched
//     ints:     0 ..... 15 16 .... 31 32 .... 47           reading a[1] to a[15] are HITS
//
// So the speed of a loop depends less on how much it computes than on how many lines it touches. (On Apple's chips a
// line has 128 bytes, the idea is the same.)
//
// YOUR TASK: predict the number of cache misses. The cache holds 32 KB in lines of 64 bytes and is empty before each
// question. When it is full, the line that wasn't used for the longest time leaves. Every array starts at the
// beginning of a line. The tests run your loops through the small simulator in cache_sim.hpp.
//
// Check it:  ./cppling check cache_line_quiz
// Stuck?     ./cppling hint cache_line_quiz

#pragma once

// int a[1024];
// for (int i = 0; i < 1024; i++) sum += a[i];
constexpr int question_1 = 0;

// The same array, but only every 16th element. That's 64 reads instead of 1024.
// for (int i = 0; i < 1024; i += 16) sum += a[i];
constexpr int question_2 = 0;

// struct Player { int score; char everything_else[60]; };      sizeof(Player) == 64
// Player players[1000];
// for (auto& p : players) sum += p.score;
constexpr int question_3 = 0;

// The scores get an array of their own:   int scores[1000];
// for (int s : scores) sum += s;
constexpr int question_4 = 0;

// int m[256][256];       256 KB. One row, m[0], takes 1024 bytes, and the rows follow each other.
// for (int row = 0; row < 256; row++)
//     for (int col = 0; col < 256; col++) sum += m[row][col];
constexpr int question_5 = 0;

// The same matrix, the loops swapped: down each column.
// for (int col = 0; col < 256; col++)
//     for (int row = 0; row < 256; row++) sum += m[row][col];
constexpr int question_6 = 0;

// int b[4096];           16 KB, read completely two times. How many misses are there in the SECOND pass?
constexpr int question_7 = -1;

// int c[16384];          64 KB, read completely two times. How many misses are there in the SECOND pass?
constexpr int question_8 = -1;
