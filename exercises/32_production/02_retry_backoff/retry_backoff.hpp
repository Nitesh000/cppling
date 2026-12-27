// retry_backoff: Try again, but politely
//
// Networks lose packets, servers restart. Many errors are gone a moment later, so
// trying again is a good idea. But if a server is overloaded, and 1000 clients
// all try again at once, they keep it on the ground. Three rules make retries safe:
//
//   EXPONENTIAL BACKOFF  wait longer each time:  100 ms, 200 ms, 400 ms, ...
//                        but never longer than a maximum
//   JITTER               choose a random time between 0 and that value, so that the
//                        clients spread out instead of coming back together
//   A LIMIT              give up after some attempts, or when time is up
//
// Waiting and random numbers come from outside. So the tests never really wait:
//
//     Env env;
//     env.sleep = [&](milliseconds t) { fake_time += t; };
//
// YOUR TASK: write `retry(policy, env, action)`. It returns what action returns.
//   - before attempt n + 1 (n = 1, 2, ...) wait env.random() * min(max, base * 2^(n-1)),
//     rounded down to whole milliseconds. env.random() gives a number in [0, 1)
//   - an exception of type Permanent goes on at once: "wrong password" doesn't get
//     better. Every other exception is tried again, up to `attempts` attempts in
//     total. Then the LAST exception goes to the caller, with its own type
//   - if the time since the start plus the next wait would be more than `budget`,
//     give up immediately, without that wait
//   - attempts can be 1000, and base * 2^999 must not overflow
//
// Check it:  ./cppling check retry_backoff
// Stuck?     ./cppling hint retry_backoff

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
    // TODO
    (void)policy;
    (void)env;
    return action();
}
