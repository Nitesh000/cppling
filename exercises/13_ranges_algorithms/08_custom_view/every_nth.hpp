// custom_view: A view of your own
//
// The standard views don't cover everything, but you can add yours, and it fits
// into any pipeline. We build `every_nth(n)`, which shows elements 0, n, 2n, ...
// A chart with 1000 pixels doesn't need a million measurements.
//
//     measurements | every_nth(1000) | std::views::transform(to_pixel)
//
// Three pieces are needed:
//
//   1. an iterator that wraps the iterator of the range below it
//   2. a view class. It is small, cheap to copy, and doesn't own elements. Deriving
//      from std::ranges::view_interface adds empty(), front() and more for free
//   3. an adaptor: the object that every_nth(3) returns. It remembers the 3 until
//      operator| brings the range
//
//          range  |  every_nth(3)   ->   EveryNthView{all(range), 3}
//
// The end is a *sentinel*: any type that the iterator can be compared with. Here it
// is std::default_sentinel, an empty object that only means "are you finished?".
// The iterator knows the answer, because it knows where the range below ends.
//
// YOUR TASK: fill in the four TODOs. Never step over the end of the range below:
// moving an iterator behind the end is undefined behaviour, even without reading.
// std::ranges::advance has a version with a border.
//
// Check it:  ./cppling check custom_view
// Stuck?     ./cppling hint custom_view

#pragma once

#include <cstddef>
#include <iterator>
#include <ranges>
#include <stdexcept>
#include <utility>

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
            // TODO: n_ steps forward, but not over end_
            return *this;
        }

        Iterator operator++(int) {
            Iterator old = *this;
            ++*this;
            return old;
        }

        bool operator==(const Iterator& other) const { return current_ == other.current_; }

        bool operator==(std::default_sentinel_t) const {
            return true;  // TODO: is this iterator finished?
        }

    private:
        std::ranges::iterator_t<V> current_{};
        std::ranges::sentinel_t<V> end_{};
        Distance n_ = 1;
    };

    // TODO: an n below 1 makes no sense. Throw std::invalid_argument.
    EveryNthView(V base, Distance n) : base_(std::move(base)), n_(n) {}

    // Not const, because some views (filter, for example) can't begin() when const.
    Iterator begin() { return {std::ranges::begin(base_), std::ranges::end(base_), n_}; }
    std::default_sentinel_t end() { return std::default_sentinel; }

private:
    V base_;
    Distance n_;
};

struct EveryNth {
    std::ptrdiff_t n;

    // views::all turns any range into a view: a container becomes a reference to
    // it, and a view stays what it is.
    template <std::ranges::viewable_range R>
    friend auto operator|(R&& range, EveryNth adaptor) {
        using V = std::views::all_t<R>;
        return EveryNthView<V>(std::views::all(std::forward<R>(range)), 1);  // TODO: 1 isn't what was asked for
    }
};

inline EveryNth every_nth(std::ptrdiff_t n) { return {n}; }
