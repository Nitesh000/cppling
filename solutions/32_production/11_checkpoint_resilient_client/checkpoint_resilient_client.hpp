// checkpoint_resilient_client: solution

#pragma once

#include <algorithm>
#include <chrono>
#include <functional>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

using std::chrono::milliseconds;

struct Reply {
    int status = 200;
    std::string body;
    milliseconds retry_after{0};
};
using Transport = std::function<Reply(const std::string& key, milliseconds timeout)>;

struct ClientOptions {
    int attempts = 3;
    milliseconds base{100};
    milliseconds attempt_timeout{500};
    milliseconds budget{2000};
    int breaker_limit = 5;
    milliseconds cooldown{10'000};
};

struct ClientEnv {
    std::function<milliseconds()> now;
    std::function<void(milliseconds)> sleep;
};

struct BadRequest : std::runtime_error {
    using std::runtime_error::runtime_error;
};
struct Unavailable : std::runtime_error {
    using std::runtime_error::runtime_error;
};

struct Answer {
    std::string body;
    bool stale = false;
};

struct Stats {
    int attempts = 0, retries = 0, stale = 0, refused = 0;
    bool operator==(const Stats&) const = default;
};

class ResilientClient {
public:
    ResilientClient(ClientOptions options, ClientEnv env, Transport transport)
        : options_(options), env_(std::move(env)), transport_(std::move(transport)) {}

    Answer get(const std::string& key) {
        const milliseconds end = env_.now() + options_.budget;
        milliseconds backoff = options_.base;

        for (int attempt = 1; attempt <= options_.attempts; ++attempt) {
            if (breaker_open()) {
                ++stats_.refused;
                break;
            }
            const milliseconds left = end - env_.now();
            if (left <= milliseconds(0)) break;

            const Reply reply = try_once(key, std::min(options_.attempt_timeout, left), attempt > 1);
            if (reply.status == 200) {
                last_good_[key] = reply.body;
                return {reply.body, false};
            }
            if (is_client_error(reply.status)) throw BadRequest("status " + std::to_string(reply.status));

            // Asking the breaker again BEFORE the wait: sleeping only to be
            // refused afterwards helps nobody. The loop counts it as refused.
            if (attempt == options_.attempts || breaker_open()) continue;
            const milliseconds wait = std::max(backoff, reply.retry_after);
            if (wait >= end - env_.now()) break;
            env_.sleep(wait);  // production code adds jitter here
            backoff *= 2;
        }

        // The reader has to know that the data is old. So the answer says it, and
        // a metric counts it.
        if (auto it = last_good_.find(key); it != last_good_.end()) {
            ++stats_.stale;
            return {it->second, true};
        }
        throw Unavailable("no answer for " + key);
    }

    const Stats& stats() const { return stats_; }

private:
    // 429 means "too many requests": the request is fine, just not now.
    static bool is_client_error(int status) { return status >= 400 && status < 500 && status != 429; }

    // One attempt with its bookkeeping. No connection becomes status 0, so there
    // is a single way to look at failures.
    Reply try_once(const std::string& key, milliseconds timeout, bool is_retry) {
        ++stats_.attempts;
        if (is_retry) ++stats_.retries;
        Reply reply;
        try {
            reply = transport_(key, timeout);
        } catch (const std::runtime_error&) {
            reply = Reply{0, "", milliseconds(0)};
        }
        const bool works = reply.status == 200 || is_client_error(reply.status);
        if (works) {
            failures_ = 0;
            open_until_.reset();
        } else if (++failures_ >= options_.breaker_limit) {
            // failures_ isn't reset here. So after the cooldown one more failure
            // is enough, and "half-open" needs no state of its own. That works
            // because only one thread uses the client.
            open_until_ = env_.now() + options_.cooldown;
        }
        return reply;
    }

    bool breaker_open() const { return open_until_ && env_.now() < *open_until_; }

    ClientOptions options_;
    ClientEnv env_;
    Transport transport_;
    Stats stats_;
    std::map<std::string, std::string> last_good_;  // a real one has a size limit
    int failures_ = 0;
    std::optional<milliseconds> open_until_;
};
