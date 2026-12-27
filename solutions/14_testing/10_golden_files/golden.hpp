// golden_files: solution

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

namespace detail {

// getline already has the rule we want for the end: "a\n" and "a" are both one line.
inline std::vector<std::string> lines_of(const std::string& text) {
    std::vector<std::string> lines;
    std::istringstream in(text);
    for (std::string line; std::getline(in, line);) {
        if (line.ends_with('\r')) line.pop_back();
        lines.push_back(line);
    }
    return lines;
}

inline std::string show(const std::vector<std::string>& lines, std::size_t i) {
    return i < lines.size() ? "\"" + lines[i] + "\"" : "<end>";
}

}  // namespace detail

// `update` is a parameter, not a getenv in here. So this function can be tested, and
// the one place that reads UPDATE_GOLDEN is the small wrapper around it.
inline GoldenResult compare_golden(const std::string& actual, const std::filesystem::path& file, bool update) {
    if (update) {
        // For "plain.golden" the parent path is empty, and creating "" is an error.
        if (file.has_parent_path()) std::filesystem::create_directories(file.parent_path());
        std::ofstream out(file, std::ios::binary);
        out << actual;
        // Writing can fail (disk full, no permission). close() writes the rest, and
        // only after it the state of the stream is the truth.
        out.close();
        if (!out) return {false, "can't write " + file.string()};
        return {true, ""};
    }

    std::ifstream in(file, std::ios::binary);
    if (!in) {
        // A good message says what to do next.
        return {false, "can't read " + file.string() + ". Run the tests with UPDATE_GOLDEN=1 to create it."};
    }
    const std::string golden{std::istreambuf_iterator<char>(in), {}};

    const auto want = detail::lines_of(golden);
    const auto got = detail::lines_of(actual);
    // Comparing up to the longer one finds missing and additional lines as well.
    for (std::size_t i = 0; i < std::max(want.size(), got.size()); ++i) {
        const auto w = detail::show(want, i);
        const auto g = detail::show(got, i);
        // The quotes make sure that a line with the text <end> isn't mistaken for the
        // end. They also make spaces visible in the message.
        if (w != g) return {false, std::format("line {}: expected {}, got {}", i + 1, w, g)};
    }
    return {true, ""};
}
