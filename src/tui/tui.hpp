// The dashboard: a map of the course, and a workbench that checks the current
// exercise whenever a file is saved.
#pragma once

#include <string>
#include <vector>

#include "core/course.hpp"
#include "core/state.hpp"

namespace cppling::tui {

// Runs until the learner quits. With `direct` it opens the current exercise.
int run(const Course& c, State& s, bool direct);

// One frame as text, after pressing these keys (see parse_keys). For tests
// and screenshots.
std::string render(const Course& c, State& s, int columns, int rows, const std::vector<std::string>& keys);

}  // namespace cppling::tui
