// readers_writers: solution

#pragma once

#include <functional>
#include <map>
#include <mutex>
#include <shared_mutex>
#include <string>

class PriceList {
public:
    using Prices = std::map<std::string, int>;

    void set(const std::string& item, int price) {
        std::unique_lock lock(mutex_);  // exclusive. std::lock_guard would do the same
        prices_[item] = price;
    }

    // Lets `visitor` look at all prices. They don't change while it does.
    void visit(const std::function<void(const Prices&)>& visitor) const {
        std::shared_lock lock(mutex_);
        visitor(prices_);
    }

    // The price of an item. If it isn't known yet, load(item) finds it out, and it is stored.
    int get_or_load(const std::string& item, const std::function<int(const std::string&)>& load) {
        {
            // The fast path, nearly always enough. find(), not prices_[item]: operator[] may insert, and that is
            // writing. A shared lock is only safe if everybody who holds it really only reads.
            std::shared_lock lock(mutex_);
            if (auto it = prices_.find(item); it != prices_.end()) return it->second;
        }
        std::unique_lock lock(mutex_);
        // Look again! While we held no lock, another thread may have loaded this item.
        auto it = prices_.find(item);
        if (it == prices_.end()) it = prices_.emplace(item, load(item)).first;
        return it->second;
        // Loading under the exclusive lock blocks all readers meanwhile. If load() asks a slow server, professionals
        // store a std::shared_future<int> per item instead: put it in under the lock, load outside of it.
    }

private:
    mutable std::shared_mutex mutex_;
    Prices prices_;
};
