#pragma once

#include <string>
#include <string_view>

namespace cppling::ui {

// Plain ASCII, also used by the README and the website.
extern const std::string_view logo;
// The column where the mascot ends and the lettering begins.
inline constexpr int logo_split = 17;

std::string banner();  // the logo in colour, or plain when colours are off

}  // namespace cppling::ui
