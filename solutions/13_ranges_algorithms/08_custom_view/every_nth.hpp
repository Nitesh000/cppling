// custom_view: solution

#pragma once

#include <cstddef>
#include <iterator>
#include <ranges>
#include <stdexcept>
#include <utility>

// C++23 has this one as std::views::stride. Not every standard library has caught
// up yet, and a small view of your own is an honest way to fill such a gap.
template <std::ranges::view V>
    requires std::ranges::forward_range<V>
class EveryNthView : public std::ranges::view_interface<EveryNthView<V>> {
public:
    using Distance = std::ranges::range_difference_t<V>;

    class Iterator {
    public:
        using value_type = std::ranges::range_value_t<V>;
        using difference_type = Distance;

        Iterator() = default;
        Iterator(std::ranges::iterator_t<V> current, std::ranges::sentinel_t<V> end, Distance n)
            : current_(std::move(current)), end_(std::move(end)), n_(n) {}

        std::ranges::range_reference_t<V> operator*() const { return *current_; }

        Iterator& operator++() {
            // At most n_ steps, and it stops at end_. For a vector this is one
            // addition; for a list it walks. `current_ += n_` would compile only
            // for the first kind, and would jump over the end.
            std::ranges::advance(current_, n_, end_);
            return *this;
        }

        Iterator operator++(int) {
            Iterator old = *this;
            ++*this;
            return old;
        }

        bool operator==(const Iterator& other) const { return current_ == other.current_; }

        // The compiler also uses this for != and for the turned-around comparison.
        bool operator==(std::default_sentinel_t) const { return current_ == end_; }

    private:
        std::ranges::iterator_t<V> current_{};
        std::ranges::sentinel_t<V> end_{};
        Distance n_ = 1;
    };

    // Refusing 0 here is much kinder than an endless loop somewhere else.
    EveryNthView(V base, Distance n) : base_(std::move(base)), n_(n) {
        if (n < 1) throw std::invalid_argument("every_nth needs a step of at least 1");
    }

    Iterator begin() { return {std::ranges::begin(base_), std::ranges::end(base_), n_}; }
    std::default_sentinel_t end() { return std::default_sentinel; }

private:
    V base_;
    Distance n_;
};

struct EveryNth {
    std::ptrdiff_t n;

    // C++23's std::ranges::range_adaptor_closure writes this operator for you, and
    // it also lets you join two adaptors without a range: every_nth(2) | take(3).
    // By hand you see that there is no magic in the pipe.
    template <std::ranges::viewable_range R>
    friend auto operator|(R&& range, EveryNth adaptor) {
        using V = std::views::all_t<R>;
        // The cast: the difference type belongs to the range. It is ptrdiff_t for
        // containers, but not for every range.
        return EveryNthView<V>(std::views::all(std::forward<R>(range)),
                               static_cast<std::ranges::range_difference_t<V>>(adaptor.n));
    }
};

inline EveryNth every_nth(std::ptrdiff_t n) { return {n}; }
