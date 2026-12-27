#pragma once

#include <string>

#include "text/pad.hpp"

namespace report {

// One line of a report. The type of `width` comes from the library text.
std::string line(const std::string& name, int amount, text::Width width);

}  // namespace report
