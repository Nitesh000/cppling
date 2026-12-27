// Four data types that can be changed on many devices at the same time and
// always merge without conflicts. You don't edit this file, you test it.
#pragma once

#include <algorithm>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <utility>

// Counts up. One number per device, and only that device changes it.
class GrowCounter {
public:
    void add(const std::string& device, std::uint64_t amount = 1) { counts_[device] += amount; }

    std::uint64_t value() const {
        std::uint64_t sum = 0;
        for (const auto& [device, count] : counts_) sum += count;
        return sum;
    }

    void merge(const GrowCounter& other) {
        for (const auto& [device, count] : other.counts_) counts_[device] = std::max(counts_[device], count);
    }

private:
    std::map<std::string, std::uint64_t> counts_;
};

// Counts up and down: two counters that only grow.
class Counter {
public:
    void add(const std::string& device, std::int64_t amount) {
        if (amount >= 0)
            up_.add(device, static_cast<std::uint64_t>(amount));
        else
            down_.add(device, static_cast<std::uint64_t>(-amount));
    }

    std::int64_t value() const { return static_cast<std::int64_t>(up_.value()) - static_cast<std::int64_t>(down_.value()); }

    void merge(const Counter& other) {
        up_.merge(other.up_);
        down_.merge(other.down_);
    }

private:
    GrowCounter up_, down_;
};

// One value; the last writer wins. If two devices write at the same time, the
// device with the larger name wins, so that everybody agrees.
class Register {
public:
    void set(std::string value, std::int64_t time, const std::string& device) {
        const std::pair stamp(time, device);
        if (stamp > stamp_) {
            stamp_ = stamp;
            value_ = std::move(value);
        }
    }

    const std::string& value() const { return value_; }

    void merge(const Register& other) { set(other.value_, other.stamp_.first, other.stamp_.second); }

private:
    std::pair<std::int64_t, std::string> stamp_{-1, ""};
    std::string value_;
};

// A set. Every add gets its own mark, and remove deletes only the marks that
// this device has seen. So if one device removes an item while another one adds
// it again, the item stays: "add wins".
class ItemSet {
public:
    void add(const std::string& item, const std::string& device) {
        marks_[item].insert(device + ":" + std::to_string(++clock_[device]));
    }

    void remove(const std::string& item) {
        for (const auto& mark : marks_[item]) removed_.insert(mark);
        marks_.erase(item);
    }

    bool contains(const std::string& item) const { return marks_.contains(item); }

    std::set<std::string> items() const {
        std::set<std::string> out;
        for (const auto& [item, marks] : marks_) out.insert(item);
        return out;
    }

    void merge(const ItemSet& other) {
        removed_.insert(other.removed_.begin(), other.removed_.end());
        for (const auto& [item, marks] : other.marks_) marks_[item].insert(marks.begin(), marks.end());
        for (const auto& [device, count] : other.clock_) clock_[device] = std::max(clock_[device], count);
        std::erase_if(marks_, [this](auto& entry) {
            std::erase_if(entry.second, [this](const std::string& mark) { return removed_.contains(mark); });
            return entry.second.empty();
        });
    }

private:
    std::map<std::string, std::set<std::string>> marks_;
    std::set<std::string> removed_;
    std::map<std::string, std::uint64_t> clock_;
};
