// Text on a terminal: colours, widths, wrapping, bars and boxes.
#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace cppling::ui {

enum class Colors { none, ansi256, truecolor };

// Looks at NO_COLOR, CLICOLOR_FORCE, TERM, COLORTERM and whether standard
// output is a terminal.
Colors detect_colors();
void set_colors(Colors c);
Colors colors();
// Colours for a light background. CPPLING_THEME=light or COLORFGBG set it.
void set_light(bool on);
bool is_light();

struct Rgb {
    int r, g, b;
};
std::string paint(std::string_view text, Rgb color, bool bold = false);

std::string accent(std::string_view s);  // links, files, keys
std::string title(std::string_view s);
std::string bold(std::string_view s);
std::string good(std::string_view s);
std::string bad(std::string_view s);
std::string warn(std::string_view s);
std::string dim(std::string_view s);
std::string code(std::string_view s);
std::string reverse(std::string_view s);

// Columns on screen. Escape sequences count as nothing, CJK and emoji as two.
int width(std::string_view s);
std::string cut(std::string_view s, int columns);  // shortens with "…" when too wide
std::string pad(std::string_view s, int columns);  // cuts or fills to exactly this width

std::vector<std::string> split_lines(std::string_view s);
std::string join_lines(const std::vector<std::string>& lines);
std::string trim(std::string_view s);
std::string indent(std::string_view text, std::string_view prefix);
std::string replace_all(std::string text, std::string_view from, std::string_view to);
std::string repeat(std::string_view s, int n);
std::string lower(std::string_view s);
std::string upper(std::string_view s);
std::string count(std::size_t n, std::string_view noun);  // "1 problem", "2 problems"

std::vector<std::string> wrap(std::string_view text, int columns);
// Wraps, and highlights `code`.
std::string prose(std::string_view text, int columns);
// Keeps the first lines and says how many were left out.
std::string clip(std::string_view text, std::size_t lines);

std::string bar(int done, int total, int columns);
std::string stars(int level);
// Exactly `columns` wide and `rows` high, borders included.
std::vector<std::string> box(const std::vector<std::string>& content, int columns, int rows);
// Colours C++ source text.
std::string highlight(std::string_view source);

int terminal_width();  // of standard output, 90 when unknown

}  // namespace cppling::ui
