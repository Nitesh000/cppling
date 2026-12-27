// string_building: solution

#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

struct Row {
    std::string name;
    int year = 0;
    int stars = 0;
};

// name,year,stars
// Ada,1815,5
inline std::string to_csv(const std::vector<Row>& rows) {
    std::string csv = "name,year,stars\n";
    // An exact size isn't needed. The names are the only part whose length we can't guess, so add them up. Two numbers,
    // two commas and the end of the line take 25 characters at most.
    std::size_t size = csv.size();
    for (const auto& row : rows) size += row.name.size() + 25;
    csv.reserve(size);

    for (const auto& row : rows) {
        csv += row.name;
        csv += ',';
        csv += std::to_string(row.year);  // short enough for the small buffer, so no heap
        csv += ',';
        csv += std::to_string(row.stars);
        csv += '\n';
    }
    // `csv += row.name + "," + ...` would still build a temporary string per row. std::format_to(std::back_inserter(csv),
    // "{},{},{}\n", ...) is a readable alternative that also writes directly into csv.
    return csv;
}

// join({"a", "b", "c"}, ", ") is "a, b, c".
inline std::string join(const std::vector<std::string>& parts, std::string_view separator) {
    if (parts.empty()) return {};
    std::size_t size = separator.size() * (parts.size() - 1);
    for (const auto& part : parts) size += part.size();

    std::string result;
    result.reserve(size);
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (i > 0) result += separator;
        result += parts[i];
    }
    return result;
}

// Replaces each `from` by `to`, from left to right. Inserted text is not searched again. An empty `from` changes nothing.
inline std::string replace_all(std::string_view text, std::string_view from, std::string_view to) {
    if (from.empty()) return std::string(text);

    // First pass: count, to know the final size. If memory is reserved, the second pass is only searching and copying.
    std::size_t count = 0;
    for (auto at = text.find(from); at != std::string_view::npos; at = text.find(from, at + from.size())) ++count;

    std::string result;
    result.reserve(text.size() - count * from.size() + count * to.size());
    std::size_t done = 0;
    for (auto at = text.find(from); at != std::string_view::npos; at = text.find(from, done)) {
        result += text.substr(done, at - done);  // whole pieces, not single characters: find and memcpy are very fast
        result += to;
        done = at + from.size();
    }
    result += text.substr(done);
    return result;
}
