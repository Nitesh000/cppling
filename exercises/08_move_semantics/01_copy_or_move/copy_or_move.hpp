// copy_or_move: Quiz: copy or move?
//
// Copying a book means printing it again. Moving it means handing it over: fast,
// but now you don't have it any more. C++ knows both for objects. A class can
// have a copy constructor and a move constructor:
//
//     Book(const Book& other);    // copy: `other` stays as it is
//     Book(Book&& other);         // move: may take everything out of `other`
//
// `Book&&` is an "rvalue reference". It accepts objects that are about to go
// away: temporaries, and objects you mark with std::move. And here is the
// surprise: std::move moves NOTHING. It is only a label, "you may take this".
// The constructor that is chosen because of the label does the work.
//
// YOUR TASK: a Probe counts how often it is copied and moved. For each function
// below, write down how many copies and moves happen during one call. Change
// only the answers.
//
// Check it:  ./cppling check copy_or_move
// Stuck?     ./cppling hint copy_or_move

#pragma once

#include <utility>

struct Count {
    int copies;
    int moves;
    bool operator==(const Count&) const = default;
};
inline Count counted{0, 0};

struct Probe {
    Probe() = default;
    Probe(const Probe&) { ++counted.copies; }
    Probe(Probe&&) noexcept { ++counted.moves; }
};

// ---------------------------------------------------------------- question 1
inline void from_a_variable() {
    Probe a;
    Probe b = a;
    (void)b;
}
inline constexpr Count answer1{-1, -1};

// ---------------------------------------------------------------- question 2
inline void with_std_move() {
    Probe a;
    Probe b = std::move(a);
    (void)b;
}
inline constexpr Count answer2{-1, -1};

// ---------------------------------------------------------------- question 3
inline void only_a_reference() {
    Probe a;
    Probe&& r = std::move(a);
    (void)r;
}
inline constexpr Count answer3{-1, -1};

// ---------------------------------------------------------------- question 4
inline void from_a_const() {
    const Probe a;
    Probe b = std::move(a);
    (void)b;
}
inline constexpr Count answer4{-1, -1};

// ---------------------------------------------------------------- question 5
inline Probe make_probe() { return Probe(); }

inline void from_a_function() {
    Probe a = make_probe();
    (void)a;
}
inline constexpr Count answer5{-1, -1};

// ---------------------------------------------------------------- question 6
inline void take(Probe p) { (void)p; }

inline void into_a_function() {
    Probe a;
    take(a);
    take(std::move(a));
    take(Probe());
}
inline constexpr Count answer6{-1, -1};

// ---------------------------------------------------------------- question 7
inline void take_reference(Probe&& p) {
    Probe mine = p;
    (void)mine;
}

inline void through_a_name() {
    take_reference(Probe());
}
inline constexpr Count answer7{-1, -1};
