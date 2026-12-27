// variant_visit: solution

#pragma once

#include <algorithm>
#include <cstddef>
#include <string>
#include <variant>
#include <vector>

struct KeyPress {
    char letter;
};
struct Click {
    int x;
    int y;
    bool operator==(const Click&) const = default;
};
struct Resize {
    int width;
    int height;
};
struct Quit {};

using Event = std::variant<KeyPress, Click, Resize, Quit>;

struct State {
    int width = 640;
    int height = 480;
    std::string text;
    std::vector<Click> clicks;
    bool running = true;
};

// Puts several lambdas together into one object. Take it as it is for now: it
// inherits from all of them and so has all their call operators.
template <class... Fs>
struct overloaded : Fs... {
    using Fs::operator()...;
};

inline std::string describe(const Event& event) {
    // No default case on purpose. When somebody adds a type to Event, the
    // compiler lists every visit that has to be extended.
    return std::visit(overloaded{
                          [](const KeyPress& k) { return std::string("key ") + k.letter; },
                          [](const Click& c) { return "click at " + std::to_string(c.x) + "," + std::to_string(c.y); },
                          [](const Resize& r) {
                              return "resize to " + std::to_string(r.width) + "x" + std::to_string(r.height);
                          },
                          [](const Quit&) { return std::string("quit"); },  // all lambdas must return the same type
                      },
                      event);
}

inline bool inside(const State& s, const Click& c) {
    return c.x >= 0 && c.x < s.width && c.y >= 0 && c.y < s.height;
}

inline void apply(State& state, const Event& event) {
    if (!state.running) return;
    std::visit(overloaded{
                   [&](const KeyPress& k) {
                       if (k.letter != '<')
                           state.text += k.letter;
                       else if (!state.text.empty())
                           state.text.pop_back();
                   },
                   [&](const Click& c) {
                       if (inside(state, c)) state.clicks.push_back(c);
                   },
                   [&](const Resize& r) {
                       state.width = r.width;
                       state.height = r.height;
                       std::erase_if(state.clicks, [&](const Click& c) { return !inside(state, c); });
                   },
                   [&](const Quit&) { state.running = false; },
               },
               event);
}

// For a question about a single type, holds_alternative is enough. To also use
// the value: `if (const auto* c = std::get_if<Click>(&e)) ...`.
inline std::size_t count_clicks(const std::vector<Event>& events) {
    return static_cast<std::size_t>(
        std::ranges::count_if(events, [](const Event& e) { return std::holds_alternative<Click>(e); }));
}

// Virtual functions or variant?
//   - Open set of types (plugins, code of other teams): virtual functions.
//   - Closed set, many operations (events, messages, syntax trees): variant.
// A variant is as big as its biggest type, and changing the list of types means
// compiling everything again that uses it.
