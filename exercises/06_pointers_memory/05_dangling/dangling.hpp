// The declarations. You may change this file too, if a function needs another
// result type.
#pragma once

#include <string>
#include <vector>

struct Ghost {
    std::string name;
};

const std::string& full_name(const std::string& first, const std::string& last);
std::string badge(const std::string& name);
int best_bonus(const std::vector<int>& scores);
std::string banish(Ghost* ghost);
