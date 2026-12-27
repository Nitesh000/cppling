// odr_silent: Bug hunt: the wrong Escaper
//
// Two people wrote two files. Alone, each file works. In the same program, one
// of the two suddenly uses the code of the other, and no tool says a word.
//
// Functions defined inside a class are inline, and for inline things the linker
// keeps ONE copy and throws the others away. It trusts you that they are all
// the same. If they aren't, the program has undefined behaviour.
//
// Names that nobody outside a .cpp file needs should not be visible outside.
// An anonymous namespace does that, for functions, variables AND types:
//
//     namespace {
//     constexpr int limit = 10;       // other files can't see or clash with it
//     }
//
// YOUR TASK: run the check, read both .cpp files, and find out what they have
// in common. Repair both files. Don't rename anything.
//
// Check it:  ./cppling check odr_silent
// Stuck?     ./cppling hint odr_silent

#include "exporters.hpp"

struct Escaper {
    // CSV: put the text into quotes and double the quotes in it.
    std::string operator()(const std::string& text) const {
        std::string out = "\"";
        for (char c : text) {
            if (c == '"') out += '"';
            out += c;
        }
        return out + "\"";
    }
};

std::string csv_line(const std::vector<std::string>& cells) {
    Escaper escape;
    std::string line;
    for (const std::string& cell : cells) {
        if (!line.empty()) line += ',';
        line += escape(cell);
    }
    return line;
}
