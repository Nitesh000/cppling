// own_hash_map: solution

#pragma once

#include <algorithm>
#include <cstddef>
#include <functional>
#include <optional>
#include <utility>
#include <vector>

template <class Key, class Value, class Hash = std::hash<Key>>
class FlatMap {
public:
    Value& operator[](const Key& key) {
        if (!slots_.empty())
            if (auto& slot = slots_[locate(key)]) return slot->value;
        // It is new. Only now is it clear that we need another slot.
        if ((size_ + 1) * 4 > slots_.size() * 3) grow();
        auto& slot = slots_[locate(key)];
        slot.emplace(key, Value{});
        ++size_;
        return slot->value;
    }

    const Value* find(const Key& key) const {
        if (slots_.empty()) return nullptr;
        const auto& slot = slots_[locate(key)];
        return slot ? &slot->value : nullptr;
    }

    bool erase(const Key& key) {
        if (slots_.empty()) return false;
        std::size_t gap = locate(key);
        if (!slots_[gap]) return false;

        for (std::size_t i = next(gap); slots_[i]; i = next(i)) {
            // How far is the element from home, and how far is the gap from here? Both measured backwards around the ring. If
            // the element has come at least as far as the gap, then the gap lies on its way, and it may move there.
            const std::size_t from_home = (i - home(slots_[i]->key)) & mask();
            const std::size_t from_gap = (i - gap) & mask();
            if (from_home >= from_gap) {
                slots_[gap] = std::move(slots_[i]);
                gap = i;
            }
        }
        slots_[gap].reset();
        --size_;
        return true;
    }

    std::size_t size() const { return size_; }
    std::size_t capacity() const { return slots_.size(); }

    // Calls f(key, value) for each element, in no particular order.
    template <class F>
    void for_each(F f) const {
        for (const auto& slot : slots_)
            if (slot) f(slot->key, slot->value);
    }

private:
    struct Entry {
        Key key;
        Value value;
        Entry(const Key& k, Value v) : key(k), value(std::move(v)) {}
    };

    // For a power of two, x & (capacity - 1) is x % capacity, but takes one cycle instead of about 25. The catch: only the
    // low bits of the hash count, so a weak hash like std::hash<int> can cause long rows. Good maps mix the hash again.
    std::size_t mask() const { return slots_.size() - 1; }
    std::size_t home(const Key& key) const { return Hash{}(key) & mask(); }
    std::size_t next(std::size_t i) const { return (i + 1) & mask(); }

    // The slot with this key, or the empty slot where it belongs. Ends for sure, because a quarter of the slots is empty.
    // With this one helper, the three public functions become simple.
    std::size_t locate(const Key& key) const {
        std::size_t i = home(key);
        while (slots_[i] && !(slots_[i]->key == key)) i = next(i);
        return i;
    }

    void grow() {
        std::vector<std::optional<Entry>> old(std::max<std::size_t>(8, slots_.size() * 2));
        old.swap(slots_);
        for (auto& slot : old)
            if (slot) slots_[locate(slot->key)] = std::move(slot);
    }

    // Fast libraries (Abseil's Swiss tables, Boost, F14) keep one extra byte per slot in a separate array: "empty", or 7 bits
    // of the hash. With SIMD they compare 16 of these bytes at once, and rarely look at a wrong key.
    // The price of all flat maps: pointers to elements become invalid when the map grows.
    std::vector<std::optional<Entry>> slots_;
    std::size_t size_ = 0;
};
