// perfect_forwarding: Pass it on, untouched
//
// Some functions only pass their arguments on: emplace_back, make_unique,
// wrappers that log or measure. They should be invisible. What came in as a
// variable goes on as a variable, and what came in as a temporary goes on as
// something that may be moved.
//
// In a TEMPLATE, `T&&` is special. It is called a forwarding reference and
// accepts everything, and T remembers what it was. std::forward<T> gives the
// argument on exactly as it came:
//
//     template <class T>
//     void hand_over(T&& gift) {               // a template: any type T
//         receive(std::forward<T>(gift));      // copy or move, as it arrived
//     }
//
// std::move would be wrong here: it would rob the caller's variables. And
// without anything, `gift` has a name, so it would always be copied.
//
// For any number of arguments you put three dots at the right places:
//
//     template <class... Args>
//     void hand_over_all(Args&&... gifts) {
//         receive(std::forward<Args>(gifts)...);
//     }
//
// YOUR TASK: the three templates below work, but they copy. Make them forward.
//   1. Shelf::add puts a book on the shelf.
//   2. build creates a T on the heap from any constructor arguments.
//   3. traced calls any function with any arguments, counts the call, and
//      returns what the function returned, also when that is a reference. Its
//      return type `decltype(auto)` is ready for that.
//
// Check it:  ./cppling check perfect_forwarding
// Stuck?     ./cppling hint perfect_forwarding

#pragma once

#include <memory>
#include <utility>
#include <vector>

#include "book.hpp"

class Shelf {
public:
    template <class T>
    void add(T book) {
        books_.push_back(book);
    }

    const std::vector<Book>& books() const { return books_; }

private:
    std::vector<Book> books_;
};

template <class T, class... Args>
std::unique_ptr<T> build(Args... args) {
    return std::make_unique<T>(args...);
}

inline int traced_calls = 0;

template <class F, class... Args>
decltype(auto) traced(F function, Args... args) {
    ++traced_calls;
    return function(args...);
}
