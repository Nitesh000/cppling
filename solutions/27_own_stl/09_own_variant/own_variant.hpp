// own_variant: solution

#pragma once

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <functional>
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

    // The position of T in the list. The && stops the fold at the first match, and up to there each step adds one.
    template <class T>
    static constexpr std::size_t index_of = [] {
        std::size_t i = 0;
        static_cast<void>(((!std::same_as<T, Ts> && (++i, true)) && ...));
        return i;
    }();

public:
    Variant() { create<First>(); }

    template <class T>
        requires is_alternative<std::decay_t<T>>
    Variant(T&& value) {
        create<std::decay_t<T>>(std::forward<T>(value));
    }

    // visit does all the work: inside the lambda, the type is known again.
    Variant(const Variant& other) {
        const_cast<Variant&>(other).visit([this](auto& value) { create<std::decay_t<decltype(value)>>(std::as_const(value)); });
    }
    Variant(Variant&& other) noexcept { take(other); }

    // The new value arrives in `other`, finished. All that could throw has already happened, and what remains is a move, which
    // can't. This is also why `v = 7` and `v = "text"s` need no operator= of their own.
    //
    // std::variant can't demand noexcept moves from all types. If a move throws there after the old value was destroyed,
    // nothing is left: the variant is then "valueless_by_exception".
    Variant& operator=(Variant other) noexcept {
        destroy();
        take(other);
        return *this;
    }
    ~Variant() { destroy(); }

    std::size_t index() const { return index_; }

    template <class T>
        requires is_alternative<T>
    bool holds() const {
        return index_ == index_of<T>;
    }

    template <class T>
        requires is_alternative<T>
    T* get_if() {
        return holds<T>() ? as<T>() : nullptr;
    }

    template <class T>
        requires is_alternative<T>
    T& get() {
        if (!holds<T>()) throw BadAccess();
        return *as<T>();
    }

    template <class F>
    std::invoke_result_t<F&, First&> visit(F f) {
        using R = std::invoke_result_t<F&, First&>;
        using Call = R (*)(F&, Variant&);
        // One small function per type. A lambda without captures converts to a function pointer. Because the table lists all
        // types, f must accept each of them: a forgotten case is a compiler error. That's the great advantage of variants.
        static constexpr Call table[] = {[](F& g, Variant& v) -> R { return std::invoke(g, *v.template as<Ts>()); }...};
        return table[index_](f, *this);
    }

private:
    template <class T>
    T* as() {
        return reinterpret_cast<T*>(memory_);
    }

    template <class T, class... Args>
    void create(Args&&... args) {
        std::construct_at(as<T>(), std::forward<Args>(args)...);
        index_ = index_of<T>;
    }

    void take(Variant& other) noexcept {
        other.visit([this](auto& value) { create<std::decay_t<decltype(value)>>(std::move(value)); });
    }

    void destroy() noexcept {
        visit([](auto& value) { std::destroy_at(&value); });
    }

    alignas(Ts...) std::byte memory_[std::max({sizeof(Ts)...})];
    std::size_t index_ = 0;
};
