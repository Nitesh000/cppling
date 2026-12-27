// class_templates: A container for anything
//
// Classes can be templates as well. std::vector is one: `std::vector<int>` and
// `std::vector<std::string>` are two different classes made from one pattern.
//
//     template <typename T>
//     class Box {
//     public:
//         explicit Box(T content) : content_(std::move(content)) {}
//         const T& look() const;
//     private:
//         T content_;
//     };
//
//     template <typename T>                     // outside of the class, both the
//     const T& Box<T>::look() const {           // template line and the <T> of
//         return content_;                      // Box<T> have to be repeated
//     }
//
// A nice detail: member functions are only generated when somebody calls them.
//
// YOUR TASK: complete Stack<T>, a pile where you put things on top and take them
// from the top.
//   push   puts a value on top. Values that can only be moved must work too.
//   top    returns a reference to the top value, throws std::out_of_range
//          when the stack is empty
//   pop    removes the top value and returns it, or std::nullopt when empty
//   size, empty
//   ==     two stacks are equal when they hold equal values in the same order
// Define `pop` outside of the class, to practise the syntax. Nothing may ask T
// for a default constructor.
//
// Check it:  ./cppling check class_templates
// Stuck?     ./cppling hint class_templates

#pragma once

#include <cstddef>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

template <typename T>
class Stack {
public:
    void push(T value) {
        (void)value;  // TODO
    }

    const T& top() const {
        // TODO
        throw std::logic_error("top: not written yet");
    }

    std::optional<T> pop() {  // TODO: only declare it here, define it below the class
        return std::nullopt;
    }

    std::size_t size() const { return 0; }  // TODO
    bool empty() const { return false; }    // TODO

    bool operator==(const Stack& other) const {
        (void)other;  // TODO: one word can replace the whole body
        return false;
    }

private:
    std::vector<T> items_;
};
