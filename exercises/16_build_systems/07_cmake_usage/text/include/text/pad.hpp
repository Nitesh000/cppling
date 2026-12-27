#pragma once

#include <cstddef>
#include <string>

namespace text {

struct Width {
    std::size_t characters = 0;
};

// pad("tea", {5}) is "tea.."
std::string pad(std::string s, Width width);

}  // namespace text
