// A store with many events. It behaves like a table in a database. You don't edit this file.
#pragma once

#include <algorithm>
#include <mutex>
#include <string>
#include <vector>

struct Event {
    long id = 0;
    std::string text;
};

class EventStore {
public:
    void add(long id, std::string text) {
        std::scoped_lock lock(mutex_);
        events_.push_back({id, std::move(text)});
        std::ranges::sort(events_, {}, &Event::id);
    }

    // At most `limit` events with an id greater than `after`, ordered by id.
    std::vector<Event> read(long after, std::size_t limit) const {
        std::scoped_lock lock(mutex_);
        largest_read_ = std::max(largest_read_, limit);
        ++reads_;
        auto first = std::ranges::upper_bound(events_, after, {}, &Event::id);
        auto n = std::min(limit, static_cast<std::size_t>(events_.end() - first));
        return {first, first + static_cast<std::ptrdiff_t>(n)};
    }

    // For the tests: how was the store used?
    std::size_t largest_read() const {
        std::scoped_lock lock(mutex_);
        return largest_read_;
    }
    int reads() const {
        std::scoped_lock lock(mutex_);
        return reads_;
    }

private:
    mutable std::mutex mutex_;
    std::vector<Event> events_;
    mutable std::size_t largest_read_ = 0;
    mutable int reads_ = 0;
};
