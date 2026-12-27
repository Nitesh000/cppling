// noexcept_quiz: solution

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
inline constexpr std::string_view answer1 = "cba!";
// Local objects are destroyed in reverse order, function by function, before
// the handler runs. `d` was never created, and 'x' was skipped.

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
inline constexpr std::string_view answer2 = "e";
// The destructor only runs for objects whose constructor has finished. The
// member was complete, the rocket was not. That is why a class should keep each
// resource in a member of its own instead of cleaning up in its destructor.

// ---- Question 3 -------------------------------------------------------------
// Which of these made the promise? Answer "yes" or "no".

struct Plain {
    std::string name;
    ~Plain() {}  // the word noexcept does not appear here
};

inline constexpr std::string_view answer3a = "no";   // noexcept(numbers.push_back(1)), numbers is a std::vector<int>
inline constexpr std::string_view answer3b = "yes";  // noexcept(numbers.size())
inline constexpr std::string_view answer3c = "yes";  // noexcept(plain.~Plain())
// push_back may need memory. Destructors are noexcept unless you say otherwise
// (or a member's destructor isn't).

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
inline constexpr std::string_view answer4a = "no";
// The exception hits the border of `promise`, and std::terminate ends the
// program. No handler outside can change that.

struct Loud {
    ~Loud() noexcept(false) { fail(); }  // may throw, and says so
};

inline void question4b() {
    try {
        Loud loud;
    } catch (...) {
    }
}
inline constexpr std::string_view answer4b = "yes";
// Allowed, because of noexcept(false). Still, never do it: see 4c.

inline void question4c() {
    try {
        Loud loud;
        fail();
    } catch (...) {
    }
}
inline constexpr std::string_view answer4c = "no";
// Two exceptions at the same time are not possible: std::terminate. So
// destructors must not throw. If closing can fail, offer a close() function.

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
inline constexpr std::string_view answer5a = "move";  // question5<true>():  the move constructor is noexcept
inline constexpr std::string_view answer5b = "copy";  // question5<false>(): it is not
// vector::push_back promises: if it fails, nothing has changed. A move that
// throws halfway would break that, so it copies instead. In practice: always
// mark move constructors and move assignments noexcept, or pay for copies.
