// string_views: Look, don't copy
//
// `substr` and passing a text literal to a `const std::string&` both build a new
// string. A long one needs memory from the system, which is slow work. Often
// you only want to look at text that already exists somewhere.
//
// That is what `std::string_view` is for: it stores where the text starts and
// how long it is, nothing else.
//
//     std::string line = "GET /index.html";
//     std::string_view v = line;       // copies no text
//     v.substr(4)                      // a smaller view, also no copy
//     v.starts_with("GET")             // true
//     v.remove_prefix(4);              // moves the start of the view
//
//         line:  G E T   / i n d e x . h t m l
//         v:             ^ start, length 11
//
// Views are small, so pass them by value: `std::string_view text`. One warning:
// a view doesn't keep the text alive. Never use it after the text is gone.
//
// YOUR TASK: the functions work, but the test counts how often they ask for
// memory. Change parameters, results and variables to `std::string_view`, until
// the count is 0. `file_name` must still return a view into the same text.
//
// Check it:  ./cppling check string_views
// Stuck?     ./cppling hint string_views

#pragma once

#include <cstddef>
#include <string>
#include <string_view>

// Returns the part after the last '/':
//     file_name("photos/2024/cat.jpg")  gives  "cat.jpg"
inline std::string file_name(const std::string& path) {
    const std::size_t slash = path.rfind('/');  // like find, but from the end
    if (slash == std::string::npos) return path;
    return path.substr(slash + 1);
}

// Returns true when the file name ends with the extension, such as ".jpg".
inline bool has_extension(const std::string& path, const std::string& extension) {
    const std::string name = file_name(path);
    return name.size() > extension.size() && name.ends_with(extension);
}

// Counts how often the word occurs. The matches don't overlap.
inline int count_word(const std::string& text, const std::string& word) {
    if (word.empty()) return 0;
    int count = 0;
    std::string rest = text;
    while (true) {
        const std::size_t at = rest.find(word);
        if (at == std::string::npos) return count;
        ++count;
        rest = rest.substr(at + word.size());
    }
}
