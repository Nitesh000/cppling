// Commands for people who write exercises: ./cppling dev ...
#pragma once
#include <string>
#include <vector>

#include "core/course.hpp"

namespace cppling {
int dev_command(const Course& c, const std::vector<std::string>& args);
}
