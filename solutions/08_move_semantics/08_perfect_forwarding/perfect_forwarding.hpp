// perfect_forwarding: solution

#pragma once

#include <memory>
#include <utility>
#include <vector>

#include "book.hpp"

class Shelf {
public:
    // For a variable T becomes Book&, for a temporary it becomes Book. This is
    // how std::forward knows what to do. Beware: in a class template
    // `template <class T> struct Box { void add(T&&); }` T is already fixed, and
    // then T&& is an ordinary rvalue reference and no forwarding reference.
    template <class T>
    void add(T&& book) {
        books_.push_back(std::forward<T>(book));
        // An overload pair (const Book&, Book&&), or by value and std::move,
        // would do for one known type, and gives nicer error messages.
    }

    const std::vector<Book>& books() const { return books_; }

private:
    std::vector<Book> books_;
};

// The dots expand the pattern before them for each argument, with its own type:
// std::forward<A>(a), std::forward<B>(b), ... This function is nearly all there
// is to std::make_unique.
template <class T, class... Args>
std::unique_ptr<T> build(Args&&... args) {
    return std::make_unique<T>(std::forward<Args>(args)...);
}

inline int traced_calls = 0;

// decltype(auto) keeps the exact return type, also a reference. Plain `auto`
// would copy. The return statement also works for functions returning void.
// std::invoke(std::forward<F>(function), ...) would accept member functions too.
template <class F, class... Args>
decltype(auto) traced(F&& function, Args&&... args) {
    ++traced_calls;
    return std::forward<F>(function)(std::forward<Args>(args)...);
}

// Forward each argument at most once. After std::forward it may be empty, just
// like after std::move.
