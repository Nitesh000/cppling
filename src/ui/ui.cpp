#include "ui/ui.hpp"

#include <sys/ioctl.h>
#include <unistd.h>

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <set>

namespace cppling::ui {
namespace {

Colors current = Colors::none;
bool light = [] {
    if (const char* t = std::getenv("CPPLING_THEME")) return std::string_view(t) == "light";
    const char* c = std::getenv("COLORFGBG");  // "15;0" is white on black
    if (!c) return false;
    std::string_view v(c);
    v = v.substr(v.rfind(';') + 1);
    return v == "7" || v == "15";
}();

struct Tone {
    Rgb dark, light;
};
constexpr Tone blue{{0x6c, 0xb6, 0xf2}, {0x00, 0x59, 0x9c}};
constexpr Tone green{{0x7e, 0xe7, 0x87}, {0x1a, 0x7f, 0x37}};
constexpr Tone red{{0xff, 0x7b, 0x72}, {0xcf, 0x22, 0x2e}};
constexpr Tone yellow{{0xf2, 0xcc, 0x60}, {0x8a, 0x5a, 0x00}};
constexpr Tone gray{{0x8b, 0x94, 0x9e}, {0x6e, 0x77, 0x81}};
constexpr Tone violet{{0xd2, 0xa8, 0xff}, {0x82, 0x50, 0xdf}};

Rgb pick(Tone t) { return light ? t.light : t.dark; }

int cube(int v) { return v < 48 ? 0 : v < 115 ? 1 : (v - 35) / 40; }

struct Char {
    char32_t code = 0;
    std::size_t size = 1;
};
Char decode(std::string_view s) {
    auto b = [&](std::size_t i) { return static_cast<unsigned char>(s[i]); };
    std::size_t n = b(0) < 0x80 ? 1 : b(0) >> 5 == 6 ? 2 : b(0) >> 4 == 14 ? 3 : b(0) >> 3 == 30 ? 4 : 1;
    if (n > s.size()) n = 1;
    if (n == 1) return {b(0), 1};
    char32_t c = b(0) & (0xffu >> (n + 1));
    for (std::size_t i = 1; i < n; ++i) {
        if (b(i) >> 6 != 2) return {b(0), 1};
        c = c << 6 | (b(i) & 0x3fu);
    }
    return {c, n};
}

int columns_of(char32_t c) {
    if (c < 32 || c == 127) return 0;
    if (c < 0x300) return 1;
    if (c < 0x370 || (c >= 0x200b && c <= 0x200f) || (c >= 0x20d0 && c <= 0x20ff) || (c >= 0xfe00 && c <= 0xfe0f) || c == 0xfeff) return 0;
    bool wide = (c >= 0x1100 && c <= 0x115f) || (c >= 0x2e80 && c <= 0xa4cf) || (c >= 0xac00 && c <= 0xd7a3) || (c >= 0xf900 && c <= 0xfaff) ||
                (c >= 0xfe30 && c <= 0xfe6f) || (c >= 0xff00 && c <= 0xff60) || (c >= 0xffe0 && c <= 0xffe6) || (c >= 0x1f300 && c <= 0x1f64f) ||
                (c >= 0x1f680 && c <= 0x1f6ff) || (c >= 0x1f900 && c <= 0x1faff) || (c >= 0x20000 && c <= 0x3fffd) || c == 0x26a1 || c == 0x2705 ||
                c == 0x274c || c == 0x2728 || c == 0x231a || c == 0x23f3 || c == 0x2b50;
    return wide ? 2 : 1;
}

// The length of an escape sequence at the start of `s`, or 0.
std::size_t escape_size(std::string_view s) {
    if (s.size() < 2 || s[0] != '\x1b') return 0;
    if (s[1] != '[') return 2;
    std::size_t i = 2;
    while (i < s.size() && (s[i] < '@' || s[i] > '~')) ++i;
    return std::min(i + 1, s.size());
}

std::string styled(std::string_view codes, std::string_view text) {
    if (current == Colors::none || text.empty()) return std::string(text);
    return "\x1b[" + std::string(codes) + "m" + std::string(text) + "\x1b[0m";
}

}  // namespace

Colors detect_colors() {
    auto env = [](const char* n) {
        const char* v = std::getenv(n);
        return std::string_view(v ? v : "");
    };
    if (!env("NO_COLOR").empty()) return Colors::none;
    bool forced = !env("CLICOLOR_FORCE").empty() && env("CLICOLOR_FORCE") != "0";
    if (!forced && (!isatty(STDOUT_FILENO) || env("TERM") == "dumb")) return Colors::none;
    return env("COLORTERM") == "truecolor" || env("COLORTERM") == "24bit" ? Colors::truecolor : Colors::ansi256;
}
void set_colors(Colors c) { current = c; }
Colors colors() { return current; }
void set_light(bool on) { light = on; }
bool is_light() { return light; }

std::string paint(std::string_view text, Rgb c, bool bold) {
    std::string codes = bold ? "1;" : "";
    if (current == Colors::truecolor)
        codes += "38;2;" + std::to_string(c.r) + ";" + std::to_string(c.g) + ";" + std::to_string(c.b);
    else if (c.r == c.g && c.g == c.b)
        codes += "38;5;" + std::to_string(232 + std::clamp((c.r - 8) / 10, 0, 23));
    else
        codes += "38;5;" + std::to_string(16 + 36 * cube(c.r) + 6 * cube(c.g) + cube(c.b));
    return styled(codes, text);
}

std::string accent(std::string_view s) { return paint(s, pick(blue)); }
std::string title(std::string_view s) { return paint(s, pick(blue), true); }
std::string bold(std::string_view s) { return styled("1", s); }
std::string good(std::string_view s) { return paint(s, pick(green)); }
std::string bad(std::string_view s) { return paint(s, pick(red)); }
std::string warn(std::string_view s) { return paint(s, pick(yellow)); }
std::string dim(std::string_view s) { return paint(s, pick(gray)); }
std::string code(std::string_view s) { return paint(s, pick(violet)); }
std::string reverse(std::string_view s) { return styled("7", s); }

int width(std::string_view s) {
    int n = 0;
    while (!s.empty()) {
        if (auto e = escape_size(s)) {
            s.remove_prefix(e);
            continue;
        }
        auto c = decode(s);
        n += columns_of(c.code);
        s.remove_prefix(c.size);
    }
    return n;
}

std::string cut(std::string_view s, int columns) {
    if (width(s) <= columns) return std::string(s);
    if (columns <= 0) return "";
    std::string out;
    int n = 0;
    bool open = false;
    while (!s.empty()) {
        if (auto e = escape_size(s)) {
            open = s.substr(0, e) != "\x1b[0m";
            out += s.substr(0, e);
            s.remove_prefix(e);
            continue;
        }
        auto c = decode(s);
        int w = columns_of(c.code);
        if (n + w > columns - 1) break;
        n += w;
        out += s.substr(0, c.size);
        s.remove_prefix(c.size);
    }
    out += "…";
    if (open) out += "\x1b[0m";
    return out;
}

std::string pad(std::string_view s, int columns) {
    auto out = cut(s, columns);
    out.append(static_cast<std::size_t>(std::max(0, columns - width(out))), ' ');
    return out;
}

std::vector<std::string> split_lines(std::string_view s) {
    std::vector<std::string> out;
    while (true) {
        auto at = s.find('\n');
        auto line = s.substr(0, at);
        if (line.ends_with('\r')) line.remove_suffix(1);
        out.emplace_back(line);
        if (at == std::string_view::npos) return out;
        s.remove_prefix(at + 1);
    }
}

std::string join_lines(const std::vector<std::string>& lines) {
    std::string out;
    for (std::size_t i = 0; i < lines.size(); ++i) out += (i ? "\n" : "") + lines[i];
    return out;
}

std::string trim(std::string_view s) {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.remove_suffix(1);
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) s.remove_prefix(1);
    return std::string(s);
}

std::string indent(std::string_view text, std::string_view prefix) {
    auto lines = split_lines(text);
    for (auto& l : lines) l.insert(0, prefix);
    return join_lines(lines);
}

std::string replace_all(std::string text, std::string_view from, std::string_view to) {
    if (from.empty()) return text;
    for (std::size_t at = 0; (at = text.find(from, at)) != std::string::npos; at += to.size()) text.replace(at, from.size(), to);
    return text;
}

std::string repeat(std::string_view s, int n) {
    std::string out;
    for (int i = 0; i < n; ++i) out += s;
    return out;
}

std::string lower(std::string_view s) {
    std::string out(s);
    for (char& c : out)
        if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    return out;
}
std::string upper(std::string_view s) {
    std::string out(s);
    for (char& c : out)
        if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
    return out;
}

std::string count(std::size_t n, std::string_view noun) {
    return std::to_string(n) + " " + std::string(noun) + (n == 1 ? "" : "s");
}

std::vector<std::string> wrap(std::string_view text, int columns) {
    columns = std::max(columns, 12);
    std::vector<std::string> out;
    for (auto& line : split_lines(text)) {
        line = replace_all(line, "\t", "    ");
        if (width(line) <= columns) {
            out.push_back(line);
            continue;
        }
        auto start = line.find_first_not_of(' ');
        std::string margin = line.substr(0, start);
        if (static_cast<int>(margin.size()) > columns / 2) margin.clear();
        // The lines after a bullet or a number line up with its text.
        std::string_view rest = std::string_view(line).substr(start);
        std::string next_margin = margin;
        if (rest.starts_with("- ") || rest.starts_with("* ")) next_margin += "  ";
        if (rest.size() > 3 && std::isdigit(static_cast<unsigned char>(rest[0])) && rest.substr(1, 2) == ". ") next_margin += "   ";
        std::string current_line = margin;
        bool empty = true;
        while (!rest.empty()) {
            auto end = std::min(rest.find(' ', 0), rest.size());
            std::string_view word = rest.substr(0, end);
            int room = columns - width(current_line) - (empty ? 0 : 1);
            if (width(word) > room && !empty) {
                out.push_back(current_line);
                current_line = next_margin;
                empty = true;
                continue;
            }
            if (width(word) > room) {  // longer than a whole line
                std::size_t n = 0;
                for (int used = 0; n < word.size();) {
                    auto e = escape_size(word.substr(n));
                    auto c = decode(word.substr(n));
                    int w = e ? 0 : columns_of(c.code);
                    if (used + w > room && n > 0) break;
                    used += w;
                    n += e ? e : c.size;
                }
                out.push_back(current_line + std::string(word.substr(0, n)));
                current_line = next_margin;
                rest.remove_prefix(n);
                continue;
            }
            if (!empty) current_line += ' ';
            current_line += word;
            empty = false;
            rest.remove_prefix(end);
            if (!rest.empty()) rest.remove_prefix(1);
        }
        if (!empty) out.push_back(current_line);
    }
    return out;
}

std::string prose(std::string_view text, int columns) {
    std::string out;
    bool fenced = false;
    for (auto& paragraph : split_lines(text)) {
        if (trim(paragraph).starts_with("```")) {
            fenced = !fenced;
            continue;
        }
        bool in_code = fenced;
        for (auto& line : wrap(paragraph, columns)) {
            if (!out.empty()) out += '\n';
            if (current == Colors::none) {
                out += line;
                continue;
            }
            std::string_view rest = line;
            while (true) {
                auto at = fenced ? std::string_view::npos : rest.find('`');
                auto piece = rest.substr(0, at);
                out += in_code ? code(piece) : std::string(piece);
                if (at == std::string_view::npos) break;
                in_code = !in_code;
                rest.remove_prefix(at + 1);
            }
        }
    }
    return out;
}

std::string clip(std::string_view text, std::size_t n) {
    auto lines = split_lines(text);
    if (lines.size() <= n) return std::string(text);
    auto left = lines.size() - n;
    lines.resize(n);
    return join_lines(lines) + "\n" + dim("… " + count(left, "more line"));
}

std::string bar(int done, int total, int columns) {
    int n = total > 0 ? done * columns / total : 0;
    if (done > 0 && n == 0) n = 1;
    return good(repeat("█", n)) + dim(repeat("░", columns - n));
}

std::string stars(int level) { return warn(repeat("★", level)) + dim(repeat("☆", 5 - level)); }

std::vector<std::string> box(const std::vector<std::string>& content, int columns, int rows) {
    std::vector<std::string> out{dim("╭" + repeat("─", columns - 2) + "╮")};
    for (int i = 0; i < rows - 2; ++i)
        out.push_back(dim("│") + " " + pad(i < static_cast<int>(content.size()) ? content[static_cast<std::size_t>(i)] : "", columns - 4) + " " + dim("│"));
    out.push_back(dim("╰" + repeat("─", columns - 2) + "╯"));
    return out;
}

std::string highlight(std::string_view s) {
    if (current == Colors::none) return std::string(s);
    static const std::set<std::string_view> keywords{
        "alignas", "alignof", "auto", "bool", "break", "case", "catch", "char", "class", "co_await", "co_return", "co_yield", "concept", "const",
        "consteval", "constexpr", "constinit", "const_cast", "continue", "decltype", "default", "delete", "do", "double", "dynamic_cast", "else",
        "enum", "explicit", "export", "extern", "false", "final", "float", "for", "friend", "goto", "if", "import", "inline", "int", "long", "module",
        "mutable", "namespace", "new", "noexcept", "nullptr", "operator", "override", "private", "protected", "public", "reinterpret_cast",
        "requires", "return", "short", "signed", "sizeof", "static", "static_assert", "static_cast", "struct", "switch", "template", "this",
        "thread_local", "throw", "true", "try", "typedef", "typeid", "typename", "union", "unsigned", "using", "virtual", "void", "volatile", "while"};
    std::string out;
    auto lines_of = [&](std::string_view text, auto style) {  // never colour across a line end
        auto lines = split_lines(text);
        for (std::size_t i = 0; i < lines.size(); ++i) out += (i ? "\n" : "") + style(lines[i]);
    };
    auto word = [](char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; };
    bool line_start = true;
    for (std::size_t i = 0; i < s.size();) {
        std::size_t n = 1;
        if (s.substr(i, 2) == "//") {
            n = std::min(s.find('\n', i), s.size()) - i;
            lines_of(s.substr(i, n), dim);
        } else if (s.substr(i, 2) == "/*") {
            auto end = s.find("*/", i + 2);
            n = (end == std::string_view::npos ? s.size() : end + 2) - i;
            lines_of(s.substr(i, n), dim);
        } else if (s.substr(i, 2) == "R\"") {
            auto open = s.find('(', i);
            std::string close = ")" + std::string(s.substr(i + 2, open == std::string_view::npos ? 0 : open - i - 2)) + "\"";
            auto end = s.find(close, i);
            n = (end == std::string_view::npos ? s.size() : end + close.size()) - i;
            lines_of(s.substr(i, n), warn);
        } else if (s[i] == '"' || s[i] == '\'') {
            while (i + n < s.size() && s[i + n] != s[i] && s[i + n] != '\n') n += s[i + n] == '\\' ? 2 : 1;
            n = std::min(n + (i + n < s.size() && s[i + n] == s[i] ? 1 : 0), s.size() - i);
            lines_of(s.substr(i, n), warn);
        } else if (s[i] == '#' && line_start) {
            while (i + n < s.size() && (word(s[i + n]) || (n == 1 && s[i + n] == ' '))) ++n;
            out += code(s.substr(i, n));
        } else if (word(s[i])) {
            // The ' in 1'000'000 belongs to the number.
            bool number = std::isdigit(static_cast<unsigned char>(s[i])) != 0;
            while (i + n < s.size() && (word(s[i + n]) || (number && s[i + n] == '\'' && i + n + 1 < s.size() && word(s[i + n + 1])))) ++n;
            auto w = s.substr(i, n);
            out += keywords.contains(w) ? accent(w) : std::string(w);
        } else {
            out += s[i];
        }
        line_start = s[i] == '\n' || (line_start && s[i] == ' ');
        i += n;
    }
    return out;
}

int terminal_width() {
    winsize w{};
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == 0 && w.ws_col > 0) return std::clamp<int>(w.ws_col, 40, 100);
    return 90;
}

}  // namespace cppling::ui
