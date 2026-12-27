// variant_visit: One of these, and nothing else
//
// Virtual functions are great when new TYPES keep coming. Often it is the other
// way round: the list of types is fixed, and new OPERATIONS keep coming. For
// that there is std::variant. It holds exactly one of its types, and it knows
// which one:
//
//     std::variant<int, std::string> v = 42;
//     v = "hello";                     // now it holds a string
//
// No base class, no pointers, no heap: it is a plain value that you can copy.
// std::visit calls a function with whatever is inside. The helper `overloaded`
// (below, ready to use) builds that function from several lambdas:
//
//     std::visit(overloaded{
//         [](int n)                { std::cout << "number " << n; },
//         [](const std::string& s) { std::cout << "text " << s; },
//     }, v);
//
// The best part: if you forget a type, the program doesn't compile.
//
// YOUR TASK: a small drawing program gets events.
//   1. describe returns: "key a", "click at 3,4", "resize to 800x600", "quit".
//   2. apply changes the state:
//        KeyPress   adds the letter to `text`, but '<' deletes the last letter
//                   (if there is one)
//        Click      is added to `clicks`, but only inside the window:
//                   0 <= x < width, and the same for y with height
//        Resize     sets width and height, and forgets the clicks that are
//                   outside now
//        Quit       sets running to false
//      Once running is false, all events are ignored.
//   3. count_clicks counts the clicks in a list of events, with
//      std::holds_alternative<Click>(e).
//
// Check it:  ./cppling check variant_visit
// Stuck?     ./cppling hint variant_visit

#pragma once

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
    // TODO
    (void)event;
    return "";
}

inline void apply(State& state, const Event& event) {
    // TODO
    (void)state;
    (void)event;
}

inline std::size_t count_clicks(const std::vector<Event>& events) {
    // TODO
    (void)events;
    return 0;
}
