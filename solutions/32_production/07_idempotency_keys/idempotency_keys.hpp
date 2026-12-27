// idempotency_keys: solution

#pragma once

#include <chrono>
#include <cstddef>
#include <exception>
#include <functional>
#include <future>
#include <map>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

struct KeyReused : std::logic_error {
    KeyReused() : std::logic_error("this key was used for another request") {}
};

class IdempotentRunner {
public:
    using Seconds = std::chrono::seconds;

    IdempotentRunner(Seconds lifetime, std::function<Seconds()> now) : lifetime_(lifetime), now_(std::move(now)) {}

    std::string run(const std::string& key, const std::string& request, const std::function<std::string()>& action) {
        std::promise<std::string> promise;
        std::shared_future<std::string> result;
        bool mine = false;
        {
            std::scoped_lock lock(m_);
            const Seconds now = now_();
            std::erase_if(entries_, [&](auto& e) { return e.second.finished && now - *e.second.finished >= lifetime_; });

            // "Is it there?" and "then I take it" are ONE step under the lock.
            // With two steps, two threads could both find nothing.
            auto [it, is_new] = entries_.try_emplace(key);
            if (is_new) it->second = Entry{request, promise.get_future().share(), std::nullopt};
            else if (it->second.request != request) throw KeyReused();
            result = it->second.result;
            mine = is_new;
        }
        // From here on without the lock: running and waiting both take time.
        if (!mine) return result.get();

        try {
            std::string value = action();
            {
                std::scoped_lock lock(m_);
                entries_.at(key).finished = now_();
            }
            promise.set_value(std::move(value));
        } catch (...) {
            {
                // Forget the key first and wake the others second. Otherwise a
                // quick client could find the failed entry again.
                std::scoped_lock lock(m_);
                entries_.erase(key);
            }
            promise.set_exception(std::current_exception());
        }
        return result.get();  // the value, or the exception
    }

    std::size_t size() const {
        std::scoped_lock lock(m_);
        return entries_.size();
    }

private:
    struct Entry {
        std::string request;  // a hash of it would be enough
        std::shared_future<std::string> result;
        std::optional<Seconds> finished;  // empty: still running
    };

    Seconds lifetime_;
    std::function<Seconds()> now_;
    mutable std::mutex m_;
    std::map<std::string, Entry> entries_;
};

// With several servers the keys belong into the database, best in the same
// transaction as the payment, with a UNIQUE index on the key.
