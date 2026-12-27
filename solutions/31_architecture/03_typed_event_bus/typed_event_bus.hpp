// typed_event_bus: solution

#pragma once

#include <cstddef>
#include <deque>
#include <exception>
#include <functional>
#include <map>
#include <string>
#include <typeindex>
#include <typeinfo>
#include <utility>
#include <vector>

class EventBus {
public:
    template <class E>
    void on(std::function<void(const E&)> handler) {
        // Type erasure: all handlers are stored as functions that take a
        // const void*. The cast is safe, because the key of the map makes sure
        // that only events of type E ever arrive here.
        handlers_[typeid(E)].push_back([h = std::move(handler)](const void* e) { h(*static_cast<const E*>(e)); });
    }

    template <class E>
    void publish(E event) {
        // The waiting event is a function that owns the event. E is gone from the
        // type, so events of all kinds share one queue.
        waiting_.push_back([this, event = std::move(event)] { deliver(typeid(E), &event); });
        if (delivering_) return;  // the loop further up will get to it

        // RAII, so the flag is also reset if something unusual is thrown.
        struct Guard {
            EventBus& bus;
            explicit Guard(EventBus& b) : bus(b) { bus.delivering_ = true; }
            ~Guard() {
                bus.delivering_ = false;
                bus.waiting_.clear();
            }
        } guard(*this);

        while (!waiting_.empty()) {
            auto next = std::move(waiting_.front());
            waiting_.pop_front();
            next();
        }
    }

    const std::vector<std::string>& errors() const { return errors_; }

private:
    void deliver(std::type_index type, const void* event) {
        auto it = handlers_.find(type);
        if (it == handlers_.end()) return;
        // The number is fixed now, so new handlers don't get this event. And we
        // call a copy: push_back may move the functions while one is running.
        const std::size_t n = it->second.size();
        for (std::size_t i = 0; i < n; ++i) {
            const auto handler = it->second[i];
            try {
                handler(event);
            } catch (const std::exception& e) {
                errors_.push_back(e.what());
            }
        }
    }

    std::map<std::type_index, std::vector<std::function<void(const void*)>>> handlers_;
    std::deque<std::function<void()>> waiting_;
    std::vector<std::string> errors_;
    bool delivering_ = false;
};

// The dark side of events: "what happens when an order is placed?" can't be
// answered by reading one function any more. Use events BETWEEN modules, and
// normal function calls inside of one.
