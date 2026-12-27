// own_function: One type for everything you can call
//
// Every lambda has a type of its own, even if two of them look the same. Still, a std::function<int(int)> can hold any
// of them, and function pointers too. The technique behind it is TYPE ERASURE:
//
//     struct Callable { virtual int call(int) = 0; ... };          // what we need to know: it can be called
//     template <class F> struct Holder : Callable { F f; ... };    // one class per lambda type, made by the compiler
//
// The Function has only a pointer to Callable. The concrete type is known for one moment, in the constructor. After
// that, only the virtual functions remember it.
//
// A holder on the heap for each small lambda would be a waste. Most lambdas capture one or two pointers. So Function has a
// small buffer: a small holder is created inside it, with placement new, and only large ones go to the heap.
//
// `template <class R, class... Args> class Function<R(Args...)>` is a specialisation. It takes the function type
// int(int, char) apart into the result R = int and the arguments Args = int, char.
//
// YOUR TASK: complete Function.
//   - It holds a copy of any callable object. Copying a Function copies the object, moving doesn't need copies.
//   - A call passes the arguments on and returns the result. With R = void, the result is ignored. Calling an empty
//     Function throws std::bad_function_call.
//   - Callable objects of up to 16 bytes live inside the Function, larger ones on the heap. (A holder needs 8 bytes
//     more for its vtable pointer: the buffer has 24.) Only types with a noexcept move constructor go into the buffer,
//     so that moving a Function can be noexcept.
//
// Check it:  ./cppling check own_function
// Stuck?     ./cppling hint own_function

#pragma once

#include <concepts>
#include <cstddef>
#include <functional>
#include <memory>
#include <type_traits>
#include <utility>

template <class Signature>
class Function;

template <class R, class... Args>
class Function<R(Args...)> {
public:
    Function() = default;

    // Anything that can be called like this, except another Function of the same type: that's for the copy constructor.
    template <class F>
        requires(!std::same_as<std::decay_t<F>, Function> && std::is_invocable_r_v<R, std::decay_t<F>&, Args...>)
    Function(F&& f) {
        // TODO
    }

    Function(const Function& other) {
        // TODO
    }
    Function(Function&& other) noexcept {
        // TODO
    }
    Function& operator=(Function other) noexcept {
        // TODO
        return *this;
    }
    ~Function() {
        // TODO
    }

    R operator()(Args... args) const {
        throw std::bad_function_call();  // TODO
    }

    explicit operator bool() const { return callable_ != nullptr; }

private:
    struct Callable {
        virtual ~Callable() = default;
        virtual R call(Args... args) = 0;
        // TODO: what else must a Function be able to do with an object of unknown type?
    };

    alignas(std::max_align_t) std::byte buffer_[24];
    Callable* callable_ = nullptr;  // points into buffer_, or to the heap, or nowhere
};
