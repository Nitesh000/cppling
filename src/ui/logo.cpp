#include "ui/logo.hpp"

#include "ui/ui.hpp"

namespace cppling::ui {

// The mascot is the hexagon of the C++ logo, with a plus in each hand.
const std::string_view logo =
    R"(    _______                        _ _
   / O   O \       ___ _ __  _ __ | (_)_ __   __ _
+_/   \_/   \_+   / __| '_ \| '_ \| | | '_ \ / _` |
  \   C++   /    | (__| |_) | |_) | | | | | | (_| |
   \_______/      \___| .__/| .__/|_|_|_| |_|\__, |
     d   b            |_|   |_|              |___/)";

std::string banner() {
    static constexpr Rgb dark[] = {{0xb3, 0xdb, 0xfa}, {0x93, 0xcb, 0xf6}, {0x70, 0xb8, 0xf0}, {0x4c, 0xa2, 0xe4}, {0x2b, 0x8b, 0xd2}, {0x14, 0x78, 0xc0}};
    static constexpr Rgb on_white[] = {{0x2b, 0x8b, 0xd2}, {0x1b, 0x7a, 0xc0}, {0x0c, 0x69, 0xae}, {0x00, 0x59, 0x9c}, {0x00, 0x4c, 0x88}, {0x00, 0x42, 0x83}};
    std::string out;
    std::size_t row = 0;
    for (auto& line : split_lines(logo)) {
        auto split = static_cast<std::size_t>(logo_split);
        if (row) out += '\n';
        out += warn(line.substr(0, split)) + paint(line.substr(split), is_light() ? on_white[row] : dark[row], true);
        ++row;
    }
    return out;
}

}  // namespace cppling::ui
