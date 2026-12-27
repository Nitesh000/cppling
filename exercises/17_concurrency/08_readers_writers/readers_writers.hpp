// readers_writers: Library rules
//
// Many people can read the same newspaper on the wall at once. Only when somebody replaces it, everyone has to step
// aside. A std::shared_mutex works like that. It can be locked in two ways:
//
//     std::shared_mutex wall;
//     std::shared_lock reading(wall);     // many threads can hold this at the same time
//     std::unique_lock writing(wall);     // only one thread, and no readers
//
// It costs more than a plain mutex, so it pays off when there are many readers, few writers, and the reading takes
// some time. Price lists, configurations and caches are the typical cases.
//
// There is no way to upgrade a shared lock. You have to let go, and take the other one. In between anything can
// happen, so check again.
//
// YOUR TASK: this price list is correct but slow: only one customer can look at a time. Let readers work side by
// side. Rules for get_or_load:
//   - A price that is known is read without shutting out other readers.
//   - `load` is expensive: it runs once per item, even when several threads ask for a new item together.
//
// Check it:  ./cppling check readers_writers
// Stuck?     ./cppling hint readers_writers

#pragma once

#include <functional>
#include <map>
#include <mutex>
#include <string>

class PriceList {
public:
    using Prices = std::map<std::string, int>;

    void set(const std::string& item, int price) {
        std::lock_guard lock(mutex_);
        prices_[item] = price;
    }

    // Lets `visitor` look at all prices. They don't change while it does.
    void visit(const std::function<void(const Prices&)>& visitor) const {
        std::lock_guard lock(mutex_);
        visitor(prices_);
    }

    // The price of an item. If it isn't known yet, load(item) finds it out, and it is stored.
    int get_or_load(const std::string& item, const std::function<int(const std::string&)>& load) {
        std::lock_guard lock(mutex_);
        auto it = prices_.find(item);
        if (it == prices_.end()) it = prices_.emplace(item, load(item)).first;
        return it->second;
    }

private:
    mutable std::mutex mutex_;
    Prices prices_;
};
