// file_tools: solution

#pragma once

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;

inline std::vector<std::string> list_files(const fs::path& folder) {
    std::vector<std::string> names;
    for (const auto& entry : fs::recursive_directory_iterator(folder)) {
        // generic_string uses / on Windows too. lexically_relative only works with
        // the text of the paths; fs::relative would ask the disk about links.
        if (entry.is_regular_file()) names.push_back(entry.path().lexically_relative(folder).generic_string());
    }
    // The order of the iterator depends on the file system. Forgetting to sort is a
    // classic reason for tests that pass on one computer only.
    std::ranges::sort(names);
    return names;
}

inline std::map<std::string, std::uintmax_t> bytes_by_extension(const fs::path& folder) {
    std::map<std::string, std::uintmax_t> bytes;
    for (const auto& entry : fs::recursive_directory_iterator(folder))
        if (entry.is_regular_file()) bytes[entry.path().extension().string()] += entry.file_size();
    return bytes;
}

inline fs::path free_name(const fs::path& wanted) {
    // Between this check and creating the file, another program may take the name. If
    // that matters, create the file with std::ios::noreplace (C++23), which fails if
    // it exists, and try the next number.
    fs::path candidate = wanted;
    for (int n = 1; fs::exists(candidate); ++n)
        candidate = wanted.parent_path() /
                    (wanted.stem().string() + " (" + std::to_string(n) + ")" + wanted.extension().string());
    return candidate;
}

inline void save_safely(const fs::path& file, const std::string& text) {
    // The same folder, because renaming works only inside one file system. += adds
    // text to the path, while / would add a new part.
    fs::path temporary = file;
    temporary += ".tmp";

    std::ofstream out(temporary, std::ios::binary);
    out << text;
    out.close();
    // Check after closing: a full disk often shows only when the last bytes are written.
    if (!out) {
        std::error_code ignored;
        fs::remove(temporary, ignored);
        throw std::runtime_error("can't write " + temporary.string());
    }
    fs::rename(temporary, file);
    // Databases go one step further. They call fsync on the file and its folder, so
    // the data also survives a power cut. We will do that much later in the course.
}
