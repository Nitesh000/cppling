// fold_expressions: solution

#pragma once

#include <sstream>
#include <string>
#include <utility>
#include <vector>

template <typename... Args>
auto sum(const Args&... args) {
    // With a start value the fold also works for zero arguments. `auto` makes
    // the result a double as soon as one argument is a double.
    return (0 + ... + args);
}

template <typename T, typename... Options>
bool is_one_of(const T& value, const Options&... options) {
    // && and || know what to do with an empty pack: true and false. And they
    // stop early, exactly as if you had written the comparisons by hand.
    return ((value == options) || ...);
}

template <typename T, typename... Args>
void push_all(std::vector<T>& list, Args&&... args) {
    // Args&& together with std::forward: perfect forwarding for a whole pack.
    // A reserve(size + n) here looks tempting, but can make many small calls
    // slower: it may defeat the doubling of the capacity.
    (list.push_back(std::forward<Args>(args)), ...);
}

template <typename... Args>
std::string join(const std::string& separator, const Args&... args) {
    std::ostringstream out;
    bool first = true;
    // A lambda is handy when each step does more than one thing. Before C++17
    // this needed recursion: one function for the first argument, which called
    // itself with the rest. You will still see that in older code.
    // For zero arguments, nobody uses print: [[maybe_unused]] avoids a warning.
    [[maybe_unused]] auto print = [&](const auto& value) {
        if (!first) out << separator;
        first = false;
        out << value;
    };
    (print(args), ...);
    return out.str();
}
