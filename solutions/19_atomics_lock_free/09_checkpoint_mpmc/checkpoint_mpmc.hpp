// checkpoint_mpmc: solution

#pragma once

#include <atomic>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

template <class T>
class MpmcQueue {
public:
    // The capacity must be at least 2: with a single slot, "filled" and "free one round later" would be the same number.
    explicit MpmcQueue(std::size_t capacity) : slots_(capacity) {
        // Relaxed: no other thread knows the queue yet. Whoever hands it to them has to synchronise.
        for (std::size_t i = 0; i < capacity; ++i) slots_[i].sequence.store(i, std::memory_order_relaxed);
    }

    bool try_push(T&& value) {
        auto position = push_position_.load(std::memory_order_relaxed);
        while (true) {
            Slot& slot = slots_[position % slots_.size()];
            // Acquire: if the slot is free, the consumer who emptied it has finished with the value.
            const auto sequence = slot.sequence.load(std::memory_order_acquire);
            if (sequence == position) {
                // The CAS only distributes the numbers. The value is handed over through the sequence of the slot, so relaxed
                // is enough here. A failure has put the current position into `position`, and we go round again.
                if (push_position_.compare_exchange_weak(position, position + 1, std::memory_order_relaxed)) {
                    slot.value = std::move(value);
                    slot.sequence.store(position + 1, std::memory_order_release);
                    return true;
                }
            } else if (sequence < position) {
                refused_.fetch_add(1, std::memory_order_relaxed);
                return false;
            } else {
                position = push_position_.load(std::memory_order_relaxed);
            }
        }
    }

    std::optional<T> try_pop() {
        auto position = pop_position_.load(std::memory_order_relaxed);
        while (true) {
            Slot& slot = slots_[position % slots_.size()];
            const auto sequence = slot.sequence.load(std::memory_order_acquire);
            if (sequence == position + 1) {
                if (pop_position_.compare_exchange_weak(position, position + 1, std::memory_order_relaxed)) {
                    std::optional<T> value(std::move(slot.value));
                    slot.sequence.store(position + slots_.size(), std::memory_order_release);  // free for the next round
                    return value;
                }
            } else if (sequence < position + 1) {
                return std::nullopt;  // not filled yet
            } else {
                position = pop_position_.load(std::memory_order_relaxed);
            }
        }
    }

    // Every successful push has moved the position by one, so there is no need to count again.
    std::size_t accepted() const { return push_position_.load(std::memory_order_relaxed); }
    std::size_t refused() const { return refused_.load(std::memory_order_relaxed); }

private:
    struct Slot {
        std::atomic<std::size_t> sequence;
        T value;
    };

    std::vector<Slot> slots_;
    alignas(64) std::atomic<std::size_t> push_position_ = 0;
    alignas(64) std::atomic<std::size_t> pop_position_ = 0;
    alignas(64) std::atomic<std::size_t> refused_ = 0;

    // Strictly speaking this queue has no lock, but isn't "lock-free": if a producer is paused between the CAS and the last store,
    // consumers can't get past its slot. In practice that is rarely a problem.
    //
    // It never waits. To sleep on an empty queue, combine it with a std::counting_semaphore: release() after a push, acquire()
    // before a pop. And before you put your own queue into production, look at moodycamel::ConcurrentQueue (in the chapter
    // about libraries), and measure against a simple mutex. The mutex wins more often than people think.
};
