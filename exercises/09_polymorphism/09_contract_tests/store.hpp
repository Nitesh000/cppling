// A key-value store as an interface, with two implementations. Don't change it.

#pragma once

#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// The contract:
//   - get returns the last value that was set for the key, or std::nullopt.
//   - set adds the key, or replaces its value.
//   - remove returns true if the key was there, and it is gone afterwards.
//   - size is the number of different keys. An empty value counts like any other.
class Store {
public:
    virtual ~Store() = default;
    virtual std::optional<std::string> get(const std::string& key) const = 0;
    virtual void set(const std::string& key, const std::string& value) = 0;
    virtual bool remove(const std::string& key) = 0;
    virtual std::size_t size() const = 0;
};

class MapStore : public Store {
public:
    std::optional<std::string> get(const std::string& key) const override {
        auto it = data_.find(key);
        if (it == data_.end()) return std::nullopt;
        return it->second;
    }
    void set(const std::string& key, const std::string& value) override { data_.insert_or_assign(key, value); }
    bool remove(const std::string& key) override { return data_.erase(key) > 0; }
    std::size_t size() const override { return data_.size(); }

private:
    std::map<std::string, std::string> data_;
};

// Only ever appends, like a log file. The newest entry for a key wins, and an
// entry without a value marks the key as removed.
class LogStore : public Store {
public:
    std::optional<std::string> get(const std::string& key) const override {
        for (auto it = log_.rbegin(); it != log_.rend(); ++it)
            if (it->first == key) return it->second;
        return std::nullopt;
    }
    void set(const std::string& key, const std::string& value) override {
        if (!get(key)) ++size_;
        log_.emplace_back(key, value);
    }
    bool remove(const std::string& key) override {
        if (!get(key)) return false;
        log_.emplace_back(key, std::nullopt);
        --size_;
        return true;
    }
    std::size_t size() const override { return size_; }

private:
    std::vector<std::pair<std::string, std::optional<std::string>>> log_;
    std::size_t size_ = 0;
};
