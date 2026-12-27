// The declarations.
#pragma once

#include <string>
#include <vector>

struct Ghost {
    std::string name;
};

std::string full_name(const std::string& first, const std::string& last);
std::string badge(const std::string& name);
int best_bonus(const std::vector<int>& scores);
std::string banish(Ghost* ghost);
