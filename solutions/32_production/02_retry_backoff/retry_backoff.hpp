// retry_backoff: solution

#pragma once

#include <algorithm>
#include <chrono>
#include <functional>
#include <stdexcept>

using std::chrono::milliseconds;

struct Permanent : std::runtime_error {
    using std::runtime_error::runtime_error;
};

struct RetryPolicy {
    int attempts = 5;
    milliseconds base{100};
    milliseconds max{10'000};
    milliseconds budget{60'000};
};

struct Env {
    std::function<milliseconds()> now;
    std::function<void(milliseconds)> sleep;
    std::function<double()> random;
};

template <class Action>
auto retry(const RetryPolicy& policy, const Env& env, Action action) -> decltype(action()) {
    const milliseconds start = env.now();
    // Doubling a value that is limited each time can't overflow. A shift like
    // base << attempt is undefined behaviour sooner than you think.
    milliseconds limit = std::min(policy.base, policy.max);
    for (int attempt = 1;; ++attempt) {
        milliseconds wait{};
        try {
            return action();  // works for void as well
        } catch (const Permanent&) {
            throw;
        } catch (...) {
            // `throw;` sends the original exception on, with its real type.
            // `throw e;` would copy it, and cut it down to the type of `e`.
            if (attempt >= policy.attempts) throw;
            wait = milliseconds(static_cast<long>(env.random() * static_cast<double>(limit.count())));
            if (env.now() - start + wait > policy.budget) throw;
        }
        // Outside of the catch block, so the old exception is already freed.
        env.sleep(wait);
        limit = std::min(limit * 2, policy.max);
    }
}

// Retry only what may happen twice. Reading is safe, "transfer 100 euros" is not,
// unless the request has an idempotency key (see the exercise idempotency_keys).
