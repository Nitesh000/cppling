// own_variant: One of many types
//
// A Variant<int, std::string> holds an int OR a string, and always knows which. Its memory has the size of the largest
// alternative, plus a number that says which one is there:
//
//     [ raw memory, big enough and aligned for each of the types ][ index ]
//
// The difficulty: the index is known while the program RUNS, but types exist only while it is COMPILED. A table of
// functions connects the two worlds. From the parameter pack Ts, the compiler makes one function per type:
//
//     using Print = void (*)(const std::byte*);
//     static constexpr Print table[] = { &print_as<Ts>... };      // print_as<int>, print_as<std::string>
//     table[index](memory);                                       // the index picks the right one
//
// That is how std::visit works, and also the destructor, the copy constructor and the move constructor.
//
// YOUR TASK: complete Variant. All types in Ts are different.
//   - A new Variant holds a default value of the first type. Variant(T) and operator=(T) hold a T; T must be one of Ts.
//   - holds<T>(), get_if<T>() (a pointer or nullptr), get<T>() (throws BadAccess if another type is there).
//   - visit(f) calls f with the value and returns its result. All results have the same type as the one for the first type.
//   - Copying, moving, assigning, and destroying. If creating the new value throws during an assignment, the variant keeps
//     its old value. You may rely on all types having move constructors that don't throw.
//   - A moved-from variant still holds a (moved-from) value of the same type.
//
// Check it:  ./cppling check own_variant
// Stuck?     ./cppling hint own_variant

#pragma once

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <utility>

struct BadAccess : std::logic_error {
    BadAccess() : std::logic_error("the variant holds another type") {}
};

template <class... Ts>
class Variant {
    static_assert(sizeof...(Ts) > 0 && (std::is_nothrow_move_constructible_v<Ts> && ...));
    using First = std::tuple_element_t<0, std::tuple<Ts...>>;

    template <class T>
    static constexpr bool is_alternative = (std::same_as<T, Ts> || ...);

public:
    Variant() {
        // TODO
    }

    template <class T>
        requires is_alternative<std::decay_t<T>>
    Variant(T&& value) {
        // TODO
    }

    Variant(const Variant& other) {
        // TODO
    }
    Variant(Variant&& other) noexcept {
        // TODO
    }
    Variant& operator=(Variant other) noexcept {
        // TODO: `other` already contains the new value
        return *this;
    }
    ~Variant() {
        // TODO
    }

    std::size_t index() const { return index_; }

    template <class T>
        requires is_alternative<T>
    bool holds() const {
        return false;  // TODO
    }

    template <class T>
        requires is_alternative<T>
    T* get_if() {
        return nullptr;  // TODO
    }

    template <class T>
        requires is_alternative<T>
    T& get() {
        throw BadAccess();  // TODO
    }

    template <class F>
    std::invoke_result_t<F&, First&> visit(F f) {
        throw std::logic_error("visit isn't written yet");  // TODO
    }

private:
    alignas(Ts...) std::byte memory_[std::max({sizeof(Ts)...})];
    std::size_t index_ = 0;
};
