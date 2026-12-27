// use_after_move: solution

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
        // Only the order was wrong. Make the move the LAST use of a variable:
        // with that habit most of these bugs never happen.
        log_.push_back("queued: " + mail.to);
        queue_.push_back(std::move(mail));
    }

    // Queues one mail with this body for each recipient.
    void add_for_all(const std::vector<std::string>& recipients, const std::string& body) {
        // A move inside a loop is suspicious: the second round finds the
        // variable empty. Each mail needs its own text, so each gets a copy.
        // As we only read `body` now, a const reference is enough.
        for (const auto& to : recipients) add(Mail{to, body});
    }

    // Tries to send each queued mail once, in order. Those that fail stay in
    // the queue, unchanged, for the next time. Returns how many were sent.
    std::size_t send() {
        std::vector<Mail> failed;
        std::size_t sent = 0;
        for (auto& mail : queue_) {
            // The server takes the mail by value, so with std::move it would be
            // gone even when the delivery fails. We may need it again: copy.
            // (If we could change Server, `const Mail&` would save this copy.)
            if (server_(mail))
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

// clang-tidy finds such bugs with its check bugprone-use-after-move. Many teams
// run it on every pull request.
