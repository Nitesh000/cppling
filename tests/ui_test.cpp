#include <doctest/doctest.h>

#include "helpers.hpp"
#include "tui/terminal.hpp"
#include "tui/tui.hpp"
#include "ui/logo.hpp"
#include "ui/ui.hpp"

using namespace cppling;
using Strings = std::vector<std::string>;

TEST_CASE("logo: plain ASCII, aligned, and it fits") {
    auto lines = ui::split_lines(ui::logo);
    CHECK(lines.size() == 6);
    for (auto& l : lines) {
        CHECK(l.size() <= 76);
        CHECK_FALSE(l.ends_with(' '));
        for (char c : l) CHECK((c >= ' ' && c <= '~'));
        // A free column between the mascot and the letters.
        CHECK(l.substr(static_cast<std::size_t>(ui::logo_split) - 2, 2) == "  ");
    }
    // The bars of the l, which has no descender, stand above each other.
    for (std::size_t row : {1u, 2u, 3u}) CHECK(lines[row][34] == '|');
    ui::set_colors(ui::Colors::none);
    CHECK(ui::banner() == ui::logo);
    ui::set_colors(ui::Colors::truecolor);
    CHECK(ui::banner() != ui::logo);
    CHECK(ui::width(ui::split_lines(ui::banner())[2]) == ui::width(lines[2]));
    ui::set_colors(ui::Colors::none);
}

TEST_CASE("ui: width counts columns") {
    CHECK(ui::width("abc") == 3);
    CHECK(ui::width("é█…") == 3);
    CHECK(ui::width("🔧") == 2);
    CHECK(ui::width("漢字") == 4);
    CHECK(ui::width("\x1b[1;31mred\x1b[0m") == 3);
    CHECK(ui::width("\xff") == 1);  // broken text doesn't break us
}

TEST_CASE("ui: cut and pad") {
    CHECK(ui::cut("hello", 5) == "hello");
    CHECK(ui::cut("hello", 4) == "hel…");
    CHECK(ui::cut("\x1b[31mhello\x1b[0m", 3) == "\x1b[31mhe…\x1b[0m");
    CHECK(ui::pad("ab", 4) == "ab  ");
    CHECK(ui::width(ui::pad("🔧🔧🔧", 4)) == 4);
}

TEST_CASE("ui: wrap") {
    CHECK(ui::wrap("one two three four", 12) == Strings{"one two", "three four"});
    CHECK(ui::wrap("    int x = 1;", 40) == Strings{"    int x = 1;"});  // code keeps its shape
    CHECK(ui::wrap("abcdefghijklmnopqrst", 12) == Strings{"abcdefghijkl", "mnopqrst"});
    CHECK(ui::wrap("", 12) == Strings{""});
    for (auto& l : ui::wrap("- a list item that is long enough to need three lines", 20)) CHECK(ui::width(l) <= 20);
}

TEST_CASE("ui: colours never change the text") {
    ui::set_colors(ui::Colors::truecolor);
    std::string code = "#include <x>\nauto s = R\"(a\n)\"; // c\nint n = 1'000 + '\\'';\n\"open";
    auto painted = ui::highlight(code);
    std::string plain;
    for (std::size_t i = 0; i < painted.size(); ++i) {
        if (painted[i] == '\x1b') i = painted.find('m', i);
        else plain += painted[i];
    }
    CHECK(plain == code);
    ui::set_colors(ui::Colors::none);
}

TEST_CASE("terminal: keys") {
    CHECK(tui::parse_keys("a\x1b[A\r") == Strings{"a", "up", "enter"});
    CHECK(tui::parse_keys("\x1b") == Strings{"esc"});
    CHECK(tui::parse_keys("\x1b[1;5Cq") == Strings{"q"});
    CHECK(tui::parse_keys("é\x03\x7f") == Strings{"é", "ctrl+c", "backspace"});
}

TEST_CASE("dashboard: every frame fits the window") {
    TempCourse t(TempCourse::exercise("one", "test", "one.hpp") + TempCourse::exercise("two", "test", "two.hpp"));
    unsetenv("CPPLING_PROGRESS");
    auto c = t.load();
    for (auto [w, h] : {std::pair{80, 24}, {120, 40}, {60, 16}, {200, 60}, {30, 5}})
        for (Strings keys : {Strings{}, Strings{"down"}, Strings{"/", "t", "w"}, Strings{"/", "z", "z"}, Strings{"?"}}) {
            auto s = State::load(t.root);
            auto lines = ui::split_lines(tui::render(c, s, w, h, keys));
            CHECK(static_cast<int>(lines.size()) == h + 1);
            for (auto& l : lines) CHECK(ui::width(l) <= w);
        }
    auto s = State::load(t.root);
    CHECK(tui::render(c, s, 100, 30, {"down"}).contains("T two"));
    CHECK(tui::render(c, s, 100, 30, {"/", "z", "z"}).contains("Nothing matches"));
}
