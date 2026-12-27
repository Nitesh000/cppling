// destructor_order: Quiz: who leaves first?
//
// A destructor, written `~Name()`, runs automatically when an object's life
// ends. You never call it yourself. That one rule carries most of modern C++:
// files close, locks open and memory returns without anybody remembering to.
//
//     {
//         Lamp lamp;      // the constructor runs here
//     }                   // ~Lamp() runs here, at the closing brace
//
// To rely on it you must know exactly WHEN it runs, and in which order.
//
// YOUR TASK: read each function below without running it. A Noisy object adds
// its letter to `trace` when it is destroyed. Write into each answer what the
// trace contains after the call. Change only the answers, not the functions.
//
// Check it:  ./cppling check destructor_order
// Stuck?     ./cppling hint destructor_order

#pragma once

#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>

inline std::string trace;

struct Noisy {
    char letter;
    explicit Noisy(char c) : letter(c) {}
    Noisy(const Noisy&) = delete;
    Noisy& operator=(const Noisy&) = delete;
    ~Noisy() { trace += letter; }
};

// ---------------------------------------------------------------- question 1
inline void three_locals() {
    Noisy a('a');
    Noisy b('b');
    Noisy c('c');
}
inline constexpr std::string_view answer1 = "?";

// ---------------------------------------------------------------- question 2
inline void inner_scope() {
    Noisy a('a');
    {
        Noisy b('b');
    }
    Noisy c('c');
}
inline constexpr std::string_view answer2 = "?";

// ---------------------------------------------------------------- question 3
struct Car {
    Noisy engine{'e'};
    Noisy wheels{'w'};
    ~Car() { trace += 'C'; }
};
inline void members() {
    Car car;
}
inline constexpr std::string_view answer3 = "?";

// ---------------------------------------------------------------- question 4
inline void no_name() {
    Noisy k('k');
    Noisy('t');  // an object without a name: a temporary
    trace += '!';
}
inline constexpr std::string_view answer4 = "?";

// ---------------------------------------------------------------- question 5
inline void risky() {
    Noisy a('a');
    throw std::runtime_error("oh no");
    Noisy b('b');
}
inline void exception() {
    try {
        Noisy x('x');
        risky();
        trace += '?';
    } catch (const std::exception&) {
        trace += '#';
    }
}
inline constexpr std::string_view answer5 = "?";

// ---------------------------------------------------------------- question 6
// std::unique_ptr owns an object on the heap and deletes it in its own
// destructor. `reset()` deletes the object right away.
inline void owners() {
    auto p = std::make_unique<Noisy>('p');
    auto q = std::make_unique<Noisy>('q');
    auto r = std::make_unique<Noisy>('r');
    q.reset();
    trace += '-';
}
inline constexpr std::string_view answer6 = "?";
