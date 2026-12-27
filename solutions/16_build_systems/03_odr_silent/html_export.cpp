// odr_silent: solution, part 2

#include "exporters.hpp"

// Repairing only one file would be enough for the linker today. Doing both
// means that a third Escaper, added next year, can't break anything.
namespace {

struct Escaper {
    std::string operator()(const std::string& text) const {
        std::string out;
        for (char c : text) {
            if (c == '<') out += "&lt;";
            else if (c == '>') out += "&gt;";
            else if (c == '&') out += "&amp;";
            else out += c;
        }
        return out;
    }
};

}  // namespace

std::string html_row(const std::vector<std::string>& cells) {
    Escaper escape;
    std::string row = "<tr>";
    for (const std::string& cell : cells) row += "<td>" + escape(cell) + "</td>";
    return row + "</tr>";
}
