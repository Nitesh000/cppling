// own_function: solution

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

    // Without the `requires`, this template would also catch `Function b = a;` for a non-const a, and wrap a Function into a
    // Function. The second half lets the compiler complain at the right place if somebody passes nonsense.
    template <class F>
        requires(!std::same_as<std::decay_t<F>, Function> && std::is_invocable_r_v<R, std::decay_t<F>&, Args...>)
    Function(F&& f) {
        using H = Holder<std::decay_t<F>>;  // decay turns a function into a function pointer
        if constexpr (fits<H>)
            callable_ = std::construct_at(reinterpret_cast<H*>(buffer_), std::forward<F>(f));
        else
            callable_ = new H(std::forward<F>(f));
    }

    Function(const Function& other) {
        if (other.callable_) callable_ = other.callable_->copy_to(buffer_);
    }
    Function(Function&& other) noexcept { take(other); }
    Function& operator=(Function other) noexcept {
        destroy();
        take(other);
        return *this;
    }
    ~Function() { destroy(); }

    // const, although the object inside may change: std::function has the same (much discussed) flaw. C++23 has
    // std::move_only_function, which takes const seriously and also accepts objects that can't be copied.
    R operator()(Args... args) const {
        if (!callable_) throw std::bad_function_call();
        return callable_->call(std::forward<Args>(args)...);
    }

    explicit operator bool() const { return callable_ != nullptr; }

private:
    struct Callable {
        virtual ~Callable() = default;
        virtual R call(Args... args) = 0;
        virtual Callable* copy_to(std::byte* buffer) const = 0;       // uses the buffer or the heap, like the original
        virtual Callable* move_to(std::byte* buffer) noexcept = 0;  // only for objects in a buffer
    };

    template <class F>
    struct Holder final : Callable {
        template <class G>
        explicit Holder(G&& g) : f(std::forward<G>(g)) {}

        R call(Args... args) override {
            if constexpr (std::is_void_v<R>)
                std::invoke(f, std::forward<Args>(args)...);
            else
                return std::invoke(f, std::forward<Args>(args)...);
        }
        Callable* copy_to(std::byte* buffer) const override {
            if constexpr (fits<Holder>)
                return std::construct_at(reinterpret_cast<Holder*>(buffer), f);
            else
                return new Holder(f);
        }
        Callable* move_to(std::byte* buffer) noexcept override {
            if constexpr (fits<Holder>)
                return std::construct_at(reinterpret_cast<Holder*>(buffer), std::move(f));
            else
                return this;
        }

        F f;
    };

    template <class H>
    static constexpr bool fits =
        sizeof(H) <= 24 && alignof(H) <= alignof(std::max_align_t) && std::is_nothrow_move_constructible_v<decltype(H::f)>;

    bool is_small() const { return static_cast<const void*>(callable_) == buffer_; }

    void destroy() noexcept {
        if (is_small())
            std::destroy_at(callable_);  // the virtual destructor finds the right type
        else
            delete callable_;
        callable_ = nullptr;
    }

    void take(Function& other) noexcept {
        if (other.is_small()) {
            callable_ = other.callable_->move_to(buffer_);
            other.destroy();
        } else {
            callable_ = std::exchange(other.callable_, nullptr);
        }
    }

    // Real libraries avoid the class hierarchy. They store plain function pointers next to the buffer: one for calling, and
    // one that manages copying and destroying. That saves one jump per call, the principle is the same.
    alignas(std::max_align_t) std::byte buffer_[24];
    Callable* callable_ = nullptr;  // points into buffer_, or to the heap, or nowhere
};
