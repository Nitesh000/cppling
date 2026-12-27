// use_after_move: Bug hunt: the empty letters
//
// After `std::move(x)` was handed to somebody, x is "valid but unspecified".
// You may destroy it or give it a new value. Its old value is probably gone:
//
//     std::string a = "a long letter to my grandmother";
//     std::string b = std::move(a);
//     std::cout << a;          // compiles, but prints nothing useful
//     a = "a new letter";      // fine again
//
// The compiler doesn't warn about it, so this bug is common even in good teams.
//
// The mail program below was made faster by adding std::move in many places.
// Since then people receive empty letters, and the log is full of blanks.
//
// YOUR TASK: find and fix the bugs. There are three.
//   - Every public function does what its comment says.
//   - Keep the moves that are right. Copy only where the data is needed again.
//
// Check it:  ./cppling check use_after_move
// Stuck?     ./cppling hint use_after_move

#pragma once

#include <cstddef>
#include <functional>
#include <string>
#include <utility>
#include <vector>

struct Mail {
    std::string to;
    std::string body;
};

// Delivers a mail and says whether it worked.
using Server = std::function<bool(Mail)>;

class Outbox {
public:
    explicit Outbox(Server server) : server_(std::move(server)) {}

    // Puts a mail into the queue and writes "queued: <to>" into the log.
    void add(Mail mail) {
        queue_.push_back(std::move(mail));
        log_.push_back("queued: " + mail.to);
    }

    // Queues one mail with this body for each recipient.
    void add_for_all(const std::vector<std::string>& recipients, std::string body) {
        for (const auto& to : recipients) add(Mail{to, std::move(body)});
    }

    // Tries to send each queued mail once, in order. Those that fail stay in
    // the queue, unchanged, for the next time. Returns how many were sent.
    std::size_t send() {
        std::vector<Mail> failed;
        std::size_t sent = 0;
        for (auto& mail : queue_) {
            if (server_(std::move(mail)))
                ++sent;
            else
                failed.push_back(std::move(mail));
        }
        queue_ = std::move(failed);
        return sent;
    }

    std::size_t waiting() const { return queue_.size(); }
    const std::vector<std::string>& log() const { return log_; }

private:
    Server server_;
    std::vector<Mail> queue_;
    std::vector<std::string> log_;
};
