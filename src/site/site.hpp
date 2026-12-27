// The website: static pages made from the same curriculum files the course
// itself uses, so the two never disagree.
#pragma once

#include <filesystem>
#include <string>

#include "core/course.hpp"

namespace cppling {

// Writes the site to `out`. `base_url` is its public address; empty means the
// official one. Returns 0 when everything was written.
int build_site(const Course& c, const fs::path& out, const std::string& base_url);

}  // namespace cppling
