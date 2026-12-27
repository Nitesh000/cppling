// odr_silent: solution

#include "exporters.hpp"

// Both files defined a struct Escaper with an inline operator(). The linker
// kept the first one it met, so the result depended on the order of the files.
// With optimisation switched on, the calls may be inlined and the bug vanishes:
// this kind of error appears and disappears with the weather.
//
// Habit of professionals: EVERYTHING in a .cpp file that its header doesn't
// announce goes into an anonymous namespace. `static` does the same for
// functions and variables, but not for types. clang-tidy finds forgotten ones
// (misc-use-internal-linkage), and link-time optimisation with GCC warns about
// different types with one name (-flto -Wodr).
namespace {

struct Escaper {
    std::string operator()(const std::string& text) const {
        std::string out = "\"";
        for (char c : text) {
            if (c == '"') out += '"';
            out += c;
        }
        return out + "\"";
    }
};

}  // namespace

std::string csv_line(const std::vector<std::string>& cells) {
    Escaper escape;
    std::string line;
    for (const std::string& cell : cells) {
        if (!line.empty()) line += ',';
        line += escape(cell);
    }
    return line;
}
