// golden_files: The golden file
//
// Some results are long: a receipt, a web page, the output of a compiler. Writing
// them into a CHECK is ugly. Instead, store the correct output in a file, the
// *golden file*, and compare. When the output changes on purpose, you don't type the
// new version. You run the tests once in *update mode*, which writes the file, and
// then read the difference in version control:
//
//     UPDATE_GOLDEN=1 ./tests      then:  git diff
//
// That last step matters. Whoever updates without looking has turned the tests off.
//
// A helper for golden files is small, but its messages decide if people like it.
// "Not equal" for 300 lines helps nobody. Say which line, what was expected and what
// came instead.
//
// YOUR TASK: write compare_golden.
//   - update is true: write `actual` into the file (create the folder if it is
//     missing), and return ok.
//   - The file doesn't exist: not ok. The message contains the path and the word
//     UPDATE_GOLDEN, so the reader knows what to do.
//   - Compare line by line. "\r\n" and "\n" count as the same, because git on Windows
//     changes one into the other. A missing line break at the very end doesn't matter.
//     Everything else does.
//   - Different: not ok. The message for the first difference is exactly
//         line 3: expected "a", got "b"
//     Lines count from 1. If one of the texts has no such line, write <end> without
//     quotes for it:  line 4: expected "x", got <end>
//   - Equal: ok, with an empty message.
//
// Check it:  ./cppling check golden_files
// Stuck?     ./cppling hint golden_files

#pragma once

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <format>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

struct GoldenResult {
    bool ok = false;
    std::string message;
};

inline GoldenResult compare_golden(const std::string& actual, const std::filesystem::path& file, bool update) {
    return {false, "compare_golden isn't written yet"};  // TODO
}
