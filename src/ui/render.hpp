// Results, hints and lists as text. The commands and the dashboard share this,
// so both look the same.
#pragma once

#include <string>

#include "core/check.hpp"
#include "core/course.hpp"
#include "core/state.hpp"

namespace cppling::ui {

std::string kind(const std::string& k);  // "🔧 fix"
std::string header(const Course& c, const Exercise& e);
std::string result(const Course& c, const Exercise& e, const CheckResult& r, int columns);
std::string hints(const Exercise& e, int shown, int columns);
std::string solution(const Course& c, const Exercise& e);
std::string mark(const State& s, const Exercise& e, const Exercise* current);
std::string stats(const Course& c, const State& s, int columns);  // the one-line summary

}  // namespace cppling::ui
