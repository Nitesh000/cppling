#pragma once

#include <string>
#include <vector>

struct Exporter {
    virtual ~Exporter() = default;
    virtual std::string row(const std::vector<std::string>& cells) const = 0;
};
