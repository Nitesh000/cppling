// observer_signal: Bug hunt: the listener that had already left
//
// OBSERVER: one object announces that something happened, any number of others
// listen, and the announcer knows none of them. User interfaces, game engines
// and trading systems are full of it. Here the announcer is a Signal:
//
//     Signal<int> price_changed;
//     auto sub = price_changed.subscribe([](int cents) { redraw(cents); });
//     price_changed.emit(1299);      // calls every listener, oldest first
//
// The pattern is easy. Its LIFETIMES are not: listeners come and go, also while
// a signal is being sent. That is where most crashes of this pattern come from.
//
// `subscribe` returns a Subscription. As long as it lives, the listener is
// called. Its destructor unsubscribes.
//
// YOUR TASK: the code below works in a demo and crashes in production. Repair
// it, so that all of this is safe:
//   - moving a Subscription (the new object takes over, the old one is empty)
//   - a Subscription that lives longer than its Signal
//   - a listener that unsubscribes itself, or another one, while it is called.
//     Whoever is unsubscribed is not called any more, not even in this round
//   - a listener that subscribes a new one. The new one is called from the next
//     `emit` on
// Keep the public functions. Threads don't matter here.
//
// Check it:  ./cppling check observer_signal
// Stuck?     ./cppling hint observer_signal

#pragma once

#include <cstddef>
#include <functional>
#include <map>
#include <utility>

template <class... Args>
class Signal {
public:
    using Listener = std::function<void(Args...)>;

    class Subscription {
    public:
        Subscription() = default;
        Subscription(Signal* signal, int id) : signal_(signal), id_(id) {}
        Subscription(Subscription&& other) = default;
        Subscription& operator=(Subscription&& other) = default;
        ~Subscription() { unsubscribe(); }

        void unsubscribe() {
            if (signal_) signal_->listeners_.erase(id_);
        }

        bool active() const { return signal_ != nullptr; }

    private:
        Signal* signal_ = nullptr;
        int id_ = 0;
    };

    [[nodiscard]] Subscription subscribe(Listener listener) {
        listeners_[next_id_] = std::move(listener);
        return Subscription(this, next_id_++);
    }

    void emit(Args... args) {
        for (auto& [id, listener] : listeners_) listener(args...);
    }

    std::size_t listener_count() const { return listeners_.size(); }

private:
    std::map<int, Listener> listeners_;
    int next_id_ = 0;
};
