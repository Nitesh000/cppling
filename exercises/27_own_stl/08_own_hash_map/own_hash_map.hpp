// own_hash_map: A flat hash map
//
// std::unordered_map allocates a node for each element, and each search follows pointers through memory. Modern hash maps
// are FLAT: all elements lie in one array. This is called open addressing.
//
// The hash of a key tells its home slot. If somebody else is there already, take the next free slot behind it ("linear
// probing"). At the end of the array, continue at the beginning. Here a, b and c all have the home slot 2:
//
//     slot     0     1     2     3     4     5     6     7
//            [   ] [   ] [ a ] [ b ] [ c ] [ d ] [   ] [   ]
//
// A search starts at the home slot and walks on until it finds the key or an EMPTY slot. That works as long as there are
// enough gaps, so the array grows when it is 3/4 full. Then every key gets a new home.
//
// Erasing is the tricky part. If you simply empty slot 3, a search for c starts at 2, meets the gap at 3 and gives up, though
// c is still there. The remedy is the backward shift: walk on behind the gap, and move an element back into it if the
// gap lies between its home and its present slot. The slot it leaves is the new gap. Stop at the first empty slot.
//
// YOUR TASK: complete FlatMap.
//   - The capacity is 0 at first, and then a power of two, at least 8. After each insertion, at most 3/4 of the slots are
//     used. The home slot is hash % capacity.
//   - map[key] finds the value, or inserts a default one. A key that is present must never make the map grow.
//   - find returns a pointer to the value, or nullptr. erase says whether there was something to erase.
//   - Erased elements leave no traces: a map in which elements come and go must not grow, and searches stay short.
//
// Check it:  ./cppling check own_hash_map
// Stuck?     ./cppling hint own_hash_map

#pragma once

#include <cstddef>
#include <functional>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

template <class Key, class Value, class Hash = std::hash<Key>>
class FlatMap {
public:
    Value& operator[](const Key& key) {
        throw std::logic_error("operator[] isn't written yet");  // TODO
    }

    const Value* find(const Key& key) const {
        return nullptr;  // TODO
    }

    bool erase(const Key& key) {
        return false;  // TODO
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
    };

    std::vector<std::optional<Entry>> slots_;
    std::size_t size_ = 0;
};
