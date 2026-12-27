// publish_safely: solution

#pragma once

#include <atomic>
#include <string>
#include <utility>
#include <vector>

// Written once by one thread, read by many.
class Announcement {
public:
    void publish(std::vector<std::string> lines) {
        lines_ = std::move(lines);
        // Nothing written above this line can become visible after it.
        ready_.store(true, std::memory_order_release);
    }

    // The lines, or nullptr as long as nothing was published.
    const std::vector<std::string>* read() const {
        // On x86, acquire and release cost nothing extra: they are normal instructions, and only the compiler is held back.
        // On ARM they are a bit slower than relaxed. seq_cst stores are clearly more expensive on both.
        if (!ready_.load(std::memory_order_acquire)) return nullptr;
        return &lines_;
    }

private:
    std::vector<std::string> lines_;
    std::atomic<bool> ready_ = false;
};

// Content with several users, as in a std::shared_ptr. Starts with one user.
template <class T>
class Shared {
public:
    explicit Shared(T* content) : content_(content) {}

    // Only somebody who is a user already may add another one.
    // Relaxed is right here. The caller has access already, so there is nothing to synchronise with.
    void add_user() { users_.fetch_add(1, std::memory_order_relaxed); }

    void remove_user() {
        // Release: my work on the content is done before I leave. Acquire: if I am the last one, I see the work of all others
        // before I delete. Every std::shared_ptr does the same. Some libraries write a release here and an acquire fence
        // inside the if, which saves a little on ARM. ThreadSanitizer doesn't understand fences, though.
        if (users_.fetch_sub(1, std::memory_order_acq_rel) == 1) delete std::exchange(content_, nullptr);
    }

    T& content() { return *content_; }

private:
    T* content_;
    std::atomic<int> users_ = 1;
};
