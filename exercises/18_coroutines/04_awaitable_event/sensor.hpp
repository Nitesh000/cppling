// A pretend device driver with callbacks. Nothing to change here.
#pragma once

#include <functional>
#include <optional>
#include <utility>

class Sensor {
public:
    // The callback gets the next measurement: now, if there is one already, or later.
    void request(std::function<void(int)> callback) {
        if (stored_)
            callback(*std::exchange(stored_, std::nullopt));
        else
            waiting_ = std::move(callback);
    }

    // The hardware delivers a value.
    void deliver(int value) {
        if (waiting_)
            std::exchange(waiting_, nullptr)(value);
        else
            stored_ = value;
    }

private:
    std::optional<int> stored_;
    std::function<void(int)> waiting_;
};
