// checkpoint_resilient_client: Checkpoint: a client that survives the night
//
// Every large company has a small library like this one, and all its services use
// it to call each other. It puts the protections of this chapter around one call.
// Their order matters:
//
//     get(key)
//       |  budget: how much time is left for all of it?
//       v
//     retry loop --------> before EACH attempt: does the breaker allow it?
//       |                                       is there time left?
//       v
//     one attempt ------> metrics count what happened
//       |
//       v all failed
//     fallback: an old answer is better than none
//
// YOUR TASK: write `get`. The transport is a function that gets the key and a
// timeout. It returns a Reply, or throws std::runtime_error if there is no
// connection. Think in this order:
//
//  1. An attempt gets the timeout min(attempt_timeout, remaining budget).
//  2. Status 200 is a success: remember the body as the last good answer for this
//     key, return {body, false}.
//     Status 400 to 499, except 429: the request itself is wrong. No retry, no
//     fallback: throw BadRequest. For the breaker it's a SUCCESS, the server works.
//     Everything else, and exceptions, are failures.
//  3. After a failure wait base * 2^(n-1) before attempt n + 1, at most `attempts`
//     attempts in total. If a 429 or 503 has retry_after (more than 0 ms), wait at
//     least that long. If the wait isn't SHORTER than the remaining budget, stop.
//  4. Breaker: after `breaker_limit` failed attempts in a row, across all calls and
//     keys, no attempt is made for `cooldown`. Then a single attempt may try: if it
//     fails, the breaker is open again for `cooldown`. If the breaker is open
//     before an attempt, stop at once, don't wait.
//  5. When it stopped: if there is a last good answer for this key, return it with
//     stale = true. Otherwise throw Unavailable.
//  6. stats: attempts (calls of the transport), retries (attempts after the first
//     one of a get), stale (answers from the fallback), refused (how often the open
//     breaker ended a get).
//
// The client is used by one thread. All waiting goes through env.sleep.
//
// Check it:  ./cppling check checkpoint_resilient_client
// Stuck?     ./cppling hint checkpoint_resilient_client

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
        // TODO
        return {transport_(key, options_.attempt_timeout).body, false};
    }

    const Stats& stats() const { return stats_; }

private:
    ClientOptions options_;
    ClientEnv env_;
    Transport transport_;
    Stats stats_;
};
