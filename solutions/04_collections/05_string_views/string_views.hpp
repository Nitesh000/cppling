// string_views: solution

#pragma once

#include <cstddef>
#include <string_view>

// The result points into the caller's text. That is fast, and it puts a duty on
// the caller: the text must live longer than the view. Functions that return a
// view should say so in their comment.
inline std::string_view file_name(std::string_view path) {
    const std::size_t slash = path.rfind('/');
    if (slash == std::string_view::npos) return path;
    return path.substr(slash + 1);  // substr of a view is a view
}

inline bool has_extension(std::string_view path, std::string_view extension) {
    const std::string_view name = file_name(path);
    return name.size() > extension.size() && name.ends_with(extension);
}

inline int count_word(std::string_view text, std::string_view word) {
    if (word.empty()) return 0;
    int count = 0;
    // `text` is our own copy of the view, so we may shorten it. The characters
    // themselves are never touched, and no second variable is needed.
    while (true) {
        const std::size_t at = text.find(word);
        if (at == std::string_view::npos) return count;
        ++count;
        text.remove_prefix(at + word.size());
    }
}

// Rule of thumb used in many code bases:
//   - read text only:            parameter std::string_view, by value
//   - store the text for later:  parameter std::string, then keep it
//   - return new text:           result std::string
// A std::string_view member in a class is possible, but be suspicious of it.
