// publish_safely: Bug hunt: the parcel arrives before its content
//
// One thread prepares something big, then tells the others that it is ready. No lock, just a flag:
//
//     writer                                     reader
//     write the report  (normal memory)          if (the flag is set)
//     set the flag      (atomic)                     read the report  (normal memory)
//
// This is only correct if seeing the flag guarantees seeing the report. The pair release (store) and acquire (load) gives
// that guarantee: "synchronises with" is the official name. With relaxed operations there is none, and reading the report is
// a data race. An operation that reads AND writes, such as fetch_sub, can be both at once: std::memory_order_acq_rel.
//
//     box.store(1, std::memory_order_release);        int n = box.load(std::memory_order_acquire);
//
// The second class counts its users. The last one that leaves destroys the content. Think about it: other threads have
// used the content, and one thread deletes it. Everything the others did must be finished, and visible, by then.
//
// YOUR TASK: somebody read that relaxed is the fastest and used it everywhere. Repair both classes. Use exactly the memory
// orders that are needed: relaxed where it is enough, and no seq_cst.
//
// Check it:  ./cppling check publish_safely
// Stuck?     ./cppling hint publish_safely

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
        ready_.store(true, std::memory_order_relaxed);
    }

    // The lines, or nullptr as long as nothing was published.
    const std::vector<std::string>* read() const {
        if (!ready_.load(std::memory_order_relaxed)) return nullptr;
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
    void add_user() { users_.fetch_add(1, std::memory_order_relaxed); }

    void remove_user() {
        if (users_.fetch_sub(1, std::memory_order_relaxed) == 1) delete std::exchange(content_, nullptr);
    }

    T& content() { return *content_; }

private:
    T* content_;
    std::atomic<int> users_ = 1;
};
