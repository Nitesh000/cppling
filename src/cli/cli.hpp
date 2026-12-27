// The commands of cppling.
#pragma once

#include <string>
#include <vector>

namespace cppling {

inline constexpr const char* version = "1.0.0";

// Runs a command and returns the exit code.
int run_cli(const std::vector<std::string>& args);

}  // namespace cppling
