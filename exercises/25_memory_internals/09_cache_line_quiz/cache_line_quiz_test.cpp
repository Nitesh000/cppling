#include "cache_line_quiz.hpp"

#include <doctest/doctest.h>

#include "cache_sim.hpp"

namespace {
bool right(int your_answer, int measured) { return your_answer == measured; }

int misses(int count, int step_bytes, int passes = 1) {  // the misses of the last pass
    CacheSim cache;
    int last = 0;
    for (int p = 0; p < passes; ++p) {
        for (int i = 0; i < count; ++i) cache.read(std::uint64_t(i) * std::uint64_t(step_bytes));
        last = cache.take_misses();
    }
    return last;
}

int matrix(bool by_rows) {
    CacheSim cache;
    for (int outer = 0; outer < 256; ++outer)
        for (int inner = 0; inner < 256; ++inner) {
            const int row = by_rows ? outer : inner;
            const int col = by_rows ? inner : outer;
            cache.read(std::uint64_t(row * 256 + col) * 4);
        }
    return cache.take_misses();
}
}  // namespace

TEST_CASE("walking through an array") {
    CHECK_MESSAGE(right(question_1, misses(1024, 4)), "question 1: wrong. How many ints fit in one line? Only the first of them misses");
    CHECK_MESSAGE(right(question_2, misses(64, 64)), "question 2: wrong. How far apart in bytes are two reads? Do any two share a line?");
}

TEST_CASE("one field of many structs") {
    CHECK_MESSAGE(right(question_3, misses(1000, 64)), "question 3: wrong. What else arrives with each score, and is it ever used?");
    CHECK_MESSAGE(right(question_4, misses(1000, 4)), "question 4: wrong. 4000 bytes; a line that is only partly used counts as well");
}

TEST_CASE("the order of the loops") {
    CHECK_MESSAGE(right(question_5, matrix(true)), "question 5: wrong. Row by row, the reads are neighbours. Count the lines in 256 KB");
    CHECK_MESSAGE(right(question_6, matrix(false)), "question 6: wrong. When the loop returns to the line of m[0][0] for m[0][1], is it still in the cache?");
}

TEST_CASE("does it fit?") {
    CHECK_MESSAGE(right(question_7, misses(4096, 4, 2)), "question 7: wrong. Compare 16 KB with the size of the cache");
    CHECK_MESSAGE(right(question_8, misses(16384, 4, 2)), "question 8: wrong. The oldest line leaves first. Which line does the second pass need first?");
}
