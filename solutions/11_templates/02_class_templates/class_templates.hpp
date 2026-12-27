// class_templates: solution

#pragma once

#include <cstddef>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

template <typename T>
class Stack {
public:
    // By value, then move: works for copies, temporaries and move-only types.
    // The standard containers have two overloads (const T& and T&&), which
    // saves one move. For most classes this version is good enough.
    void push(T value) { items_.push_back(std::move(value)); }

    const T& top() const {
        if (items_.empty()) throw std::out_of_range("top: the stack is empty");
        return items_.back();
    }

    std::optional<T> pop();

    std::size_t size() const { return items_.size(); }
    bool empty() const { return items_.empty(); }

    // The compiler writes a comparison of all members. For a T without == this
    // operator is simply missing, and everything else still works.
    bool operator==(const Stack& other) const = default;

private:
    // Inside of the class, `Stack` alone means Stack<T>. A vector also spares
    // us the question of how to store "no value yet" without default
    // constructors: it keeps raw memory for the elements to come.
    std::vector<T> items_;
};

template <typename T>
std::optional<T> Stack<T>::pop() {
    if (items_.empty()) return std::nullopt;
    std::optional<T> result = std::move(items_.back());
    items_.pop_back();
    return result;
}

// std::stack separates top() and pop() (which returns void). In 1998 there was
// no moving: copying the result out could throw, and the value would be lost.
