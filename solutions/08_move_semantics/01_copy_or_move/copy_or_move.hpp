// copy_or_move: solution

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
// `a` is an lvalue: it has a name and may be used again. So it is copied.
inline void from_a_variable() {
    Probe a;
    Probe b = a;
    (void)b;
}
inline constexpr Count answer1{1, 0};

// ---------------------------------------------------------------- question 2
// std::move casts `a` to Probe&&, and the move constructor is the better match.
inline void with_std_move() {
    Probe a;
    Probe b = std::move(a);
    (void)b;
}
inline constexpr Count answer2{0, 1};

// ---------------------------------------------------------------- question 3
// No new Probe is created, only a reference. std::move is just a cast.
inline void only_a_reference() {
    Probe a;
    Probe&& r = std::move(a);
    (void)r;
}
inline constexpr Count answer3{0, 0};

// ---------------------------------------------------------------- question 4
// const Probe&& doesn't fit Probe&&, as that could change the object. It fits
// const Probe&, so this is silently a copy! A common performance bug: don't
// make variables const if you want to move from them later.
inline void from_a_const() {
    const Probe a;
    Probe b = std::move(a);
    (void)b;
}
inline constexpr Count answer4{1, 0};

// ---------------------------------------------------------------- question 5
// "Guaranteed copy elision": `return Probe();` constructs the object directly
// in the caller's variable. There is nothing to copy or move.
inline Probe make_probe() { return Probe(); }

inline void from_a_function() {
    Probe a = make_probe();
    (void)a;
}
inline constexpr Count answer5{0, 0};

// ---------------------------------------------------------------- question 6
// take(a) copies, take(std::move(a)) moves, and take(Probe()) builds the
// temporary right in the parameter, for free.
inline void take(Probe p) { (void)p; }

inline void into_a_function() {
    Probe a;
    take(a);
    take(std::move(a));
    take(Probe());
}
inline constexpr Count answer6{1, 1};

// ---------------------------------------------------------------- question 7
// The TYPE of p is Probe&&, but the expression `p` is an lvalue, as it has a
// name. If you want to move on from it, you have to say std::move(p) again.
// That is good: otherwise the first use of p would empty it for the second.
inline void take_reference(Probe&& p) {
    Probe mine = p;
    (void)mine;
}

inline void through_a_name() {
    take_reference(Probe());
}
inline constexpr Count answer7{1, 0};
