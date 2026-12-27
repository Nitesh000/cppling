// observer_signal: solution

#pragma once

#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <utility>
#include <vector>

template <class... Args>
class Signal {
    // The map holds shared_ptrs, so `emit` can keep the function it is calling
    // alive, even if that function unsubscribes itself.
    using Listener_ = std::shared_ptr<std::function<void(Args...)>>;
    using Listeners = std::map<int, Listener_>;

public:
    using Listener = std::function<void(Args...)>;

    class Subscription {
    public:
        Subscription() = default;
        Subscription(std::weak_ptr<Listeners> listeners, int id) : listeners_(std::move(listeners)), id_(id) {}

        // A moved-from weak_ptr is empty, so the defaults would be right for
        // the constructor. Assignment must first end what we already own.
        Subscription(Subscription&& other) noexcept = default;
        Subscription& operator=(Subscription&& other) noexcept {
            if (this != &other) {
                unsubscribe();
                listeners_ = std::move(other.listeners_);
                id_ = other.id_;
            }
            return *this;
        }
        ~Subscription() { unsubscribe(); }

        void unsubscribe() {
            // A weak_ptr answers the question "is the signal still there?".
            // A raw pointer can't.
            if (auto l = listeners_.lock()) l->erase(id_);
            listeners_.reset();
        }

        bool active() const { return !listeners_.expired(); }

    private:
        std::weak_ptr<Listeners> listeners_;
        int id_ = 0;
    };

    [[nodiscard]] Subscription subscribe(Listener listener) {
        const int id = next_id_++;
        (*listeners_)[id] = std::make_shared<Listener>(std::move(listener));
        return Subscription(listeners_, id);
    }

    void emit(Args... args) {
        // Never iterate over a container while calling code you don't know: it
        // may change the container. Remember the ids, then look every one up
        // again right before its turn. Whoever left is skipped, whoever is new
        // isn't in the list.
        std::vector<int> round;
        round.reserve(listeners_->size());
        for (auto& [id, _] : *listeners_) round.push_back(id);

        // From here on `this` may be destroyed by a listener. The weak_ptr
        // notices, because the signal is the only owner of the map.
        std::weak_ptr<Listeners> alive = listeners_;
        for (int id : round) {
            Listener_ current;
            if (auto l = alive.lock()) {
                if (auto it = l->find(id); it != l->end()) current = it->second;
            }
            if (current) (*current)(args...);
        }
    }

    std::size_t listener_count() const { return listeners_->size(); }

private:
    std::shared_ptr<Listeners> listeners_ = std::make_shared<Listeners>();
    int next_id_ = 0;
};

// Libraries with the same idea: Boost.Signals2 (also safe for threads), Qt's
// signals and slots (QObject disconnects in its destructor), sigslot.
