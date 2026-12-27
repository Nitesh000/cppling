// destructor_order: solution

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

// Locals are destroyed in the reverse order of their construction. A later
// object may use an earlier one, so the later one has to go first.
inline void three_locals() {
    Noisy a('a');
    Noisy b('b');
    Noisy c('c');
}
inline constexpr std::string_view answer1 = "cba";

// b dies at the inner brace, before c is even constructed. Professionals use
// such small blocks on purpose, for example to hold a lock only briefly.
inline void inner_scope() {
    Noisy a('a');
    {
        Noisy b('b');
    }
    Noisy c('c');
}
inline constexpr std::string_view answer2 = "bca";

// First the body of ~Car, then the members, last one first. The order of
// members in the class decides, not the order in an initialiser list.
struct Car {
    Noisy engine{'e'};
    Noisy wheels{'w'};
    ~Car() { trace += 'C'; }
};
inline void members() {
    Car car;
}
inline constexpr std::string_view answer3 = "Cwe";

// A temporary dies at the end of the full expression, here at the semicolon.
// This is a famous bug: `std::lock_guard<std::mutex>(m);` locks for no time.
inline void no_name() {
    Noisy k('k');
    Noisy('t');
    trace += '!';
}
inline constexpr std::string_view answer4 = "t!k";

// "Stack unwinding": everything constructed so far is destroyed on the way to
// the handler, innermost first. b never existed. That's why cleanup belongs in
// destructors: it also happens when something goes wrong.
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
inline constexpr std::string_view answer5 = "ax#";

// q's object goes at reset(). At the brace the owners r, q, p are destroyed in
// this order, and q has nothing left to delete.
inline void owners() {
    auto p = std::make_unique<Noisy>('p');
    auto q = std::make_unique<Noisy>('q');
    auto r = std::make_unique<Noisy>('r');
    q.reset();
    trace += '-';
}
inline constexpr std::string_view answer6 = "q-rp";
