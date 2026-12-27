// feature_rollout: solution

#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

struct User {
    std::string id;
    std::string country;
};

struct Flag {
    int percent = 0;
    bool killed = false;
    std::set<std::string> allow = {}, deny = {};  // ids of users
    std::set<std::string> countries = {};
};

using FlagMap = std::map<std::string, Flag>;

inline std::uint64_t fnv1a(std::string_view text) {
    std::uint64_t h = 14695981039346656037ULL;
    // unsigned char: a negative char would set all the upper bits as well.
    // The multiplication wraps around, which is well defined for unsigned types.
    for (unsigned char b : text) h = (h ^ b) * 1099511628211ULL;
    return h;
}

inline int bucket(std::string_view flag, std::string_view user) {
    return static_cast<int>(fnv1a(std::string(flag) + "/" + std::string(user)) % 100);
}

class Flags {
public:
    void update(FlagMap flags) {
        for (auto& [name, f] : flags)
            if (f.percent < 0 || f.percent > 100) throw std::invalid_argument(name + ": the percentage must be 0 to 100");
        // Build the new state completely, then swap one pointer.
        auto next = std::make_shared<const FlagMap>(std::move(flags));
        std::scoped_lock lock(m_);
        flags_.swap(next);
    }  // the old state is freed when its last reader is done

    bool enabled(const std::string& flag, const User& user) const {
        const auto flags = snapshot();
        const auto it = flags->find(flag);
        if (it == flags->end()) return false;
        const Flag& f = it->second;
        // Early returns read like the list in the task, from top to bottom.
        if (f.killed) return false;
        if (f.deny.contains(user.id)) return false;
        if (f.allow.contains(user.id)) return true;
        if (!f.countries.empty() && !f.countries.contains(user.country)) return false;
        return bucket(flag, user.id) < f.percent;
    }

private:
    // The lock is held only while a pointer is copied. After that the reader owns
    // a snapshot that nobody changes. std::atomic<std::shared_ptr> would do the
    // same, but not every standard library has it yet.
    std::shared_ptr<const FlagMap> snapshot() const {
        std::scoped_lock lock(m_);
        return flags_;
    }

    mutable std::mutex m_;
    std::shared_ptr<const FlagMap> flags_ = std::make_shared<const FlagMap>();
};

// Flags are debts: each one doubles the number of ways through your program. Give
// each flag an owner and an end date, and delete it when it has reached 100 %.
