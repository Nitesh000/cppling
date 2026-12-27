// Turns messages of compilers, linkers and sanitizers into plain English with
// a next step, so learners know what to fix rather than just what is wrong.
#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace cppling {

struct Tip {
    std::string why;  // what the message means
    std::string fix;  // what to try
};

std::optional<Tip> explain(std::string_view message);

std::size_t explain_rule_count();

}  // namespace cppling
