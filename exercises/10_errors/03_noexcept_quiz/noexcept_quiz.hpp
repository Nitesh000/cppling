// noexcept_quiz: Quiz: what happens after a throw?
//
// While an exception travels up to its handler, C++ destroys the local objects
// of every function it leaves. This is called stack unwinding, and it is the
// reason why RAII works.
//
// `noexcept` after a function's parameters is a promise: no exception leaves
// this function. If one tries to, the program ends at once: `std::terminate`.
// The operator `noexcept(expression)` tells whether an expression has made that
// promise. It only looks at declarations and runs nothing:
//
//     int twice(int x) noexcept { return 2 * x; }
//     static_assert(noexcept(twice(1)));
//
// YOUR TASK: read the code below and write your prediction into the answers.
// Don't run anything first. Being wrong is the best way to remember it. Change
// only the answers.
//
// Check it:  ./cppling check noexcept_quiz
// Stuck?     ./cppling hint noexcept_quiz

#pragma once

#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// ---- Question 1 -------------------------------------------------------------
// Which letters does `trace` contain at the end of question1, in which order?

struct Noisy {
    std::string& trace;
    char letter;
    ~Noisy() { trace += letter; }
};

inline void inner(std::string& trace) {
    Noisy b{trace, 'b'};
    Noisy c{trace, 'c'};
    throw std::runtime_error("oops");
    Noisy d{trace, 'd'};
}

inline std::string question1() {
    std::string trace;
    try {
        Noisy a{trace, 'a'};
        inner(trace);
        trace += 'x';
    } catch (const std::exception&) {
        trace += '!';
    }
    return trace;
}
inline constexpr std::string_view answer1 = "?";  // such as "xyz"

// ---- Question 2 -------------------------------------------------------------
// A constructor throws. Which letters end up in `trace`?

struct Rocket {
    std::string& trace;
    Noisy engine;
    explicit Rocket(std::string& t) : trace(t), engine{t, 'e'} { throw std::runtime_error("engine too hot"); }
    ~Rocket() { trace += 'r'; }
};

inline std::string question2() {
    std::string trace;
    try {
        Rocket rocket(trace);
    } catch (const std::exception&) {
    }
    return trace;
}
inline constexpr std::string_view answer2 = "?";

// ---- Question 3 -------------------------------------------------------------
// Which of these made the promise? Answer "yes" or "no".

struct Plain {
    std::string name;
    ~Plain() {}  // the word noexcept does not appear here
};

inline constexpr std::string_view answer3a = "?";  // noexcept(numbers.push_back(1)), numbers is a std::vector<int>
inline constexpr std::string_view answer3b = "?";  // noexcept(numbers.size())
inline constexpr std::string_view answer3c = "?";  // noexcept(plain.~Plain())

// ---- Question 4 -------------------------------------------------------------
// Does the program survive each of these calls? Answer "yes" or "no".

inline void fail() { throw std::runtime_error("oops"); }

inline void promise() noexcept { fail(); }

inline void question4a() {
    try {
        promise();
    } catch (...) {
    }
}
inline constexpr std::string_view answer4a = "?";

struct Loud {
    ~Loud() noexcept(false) { fail(); }  // may throw, and says so
};

inline void question4b() {
    try {
        Loud loud;
    } catch (...) {
    }
}
inline constexpr std::string_view answer4b = "?";

inline void question4c() {
    try {
        Loud loud;
        fail();
    } catch (...) {
    }
}
inline constexpr std::string_view answer4c = "?";

// ---- Question 5 -------------------------------------------------------------
// The vector is full, so push_back needs a larger block and has to bring the
// old element along. Does it copy or move that element? Answer "copy" or "move".

template <bool Promise>
struct Parcel {
    std::string* how;
    explicit Parcel(std::string* h) : how(h) {}
    Parcel(const Parcel& other) : how(other.how) { *how = "copy"; }
    Parcel(Parcel&& other) noexcept(Promise) : how(other.how) { *how = "move"; }
};

template <bool Promise>
std::string question5() {
    std::string how, ignored;
    std::vector<Parcel<Promise>> parcels;
    parcels.emplace_back(&how);
    parcels.shrink_to_fit();
    while (parcels.size() < parcels.capacity()) parcels.emplace_back(&ignored);
    how.clear();
    parcels.emplace_back(&ignored);
    return how;
}
inline constexpr std::string_view answer5a = "?";  // question5<true>():  the move constructor is noexcept
inline constexpr std::string_view answer5b = "?";  // question5<false>(): it is not
