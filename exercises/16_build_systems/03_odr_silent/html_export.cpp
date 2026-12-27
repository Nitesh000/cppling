#include "exporters.hpp"

struct Escaper {
    // HTML: some characters have a special meaning and need a code name.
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

std::string html_row(const std::vector<std::string>& cells) {
    Escaper escape;
    std::string row = "<tr>";
    for (const std::string& cell : cells) row += "<td>" + escape(cell) + "</td>";
    return row + "</tr>";
}
