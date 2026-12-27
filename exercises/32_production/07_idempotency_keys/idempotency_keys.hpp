// idempotency_keys: Pay once, even if you ask twice
//
// The customer clicks "Pay". The server charges the card, and then the connection
// breaks before the answer arrives. The app tries again. Is the card charged twice?
//
// With an IDEMPOTENCY KEY it isn't. The client invents a random key for each
// action, and sends the SAME key with each repetition. The server remembers the
// key and the answer:
//
//     POST /payments  key 7f3a   -->  charge the card, answer "receipt 1"
//     POST /payments  key 7f3a   -->  don't charge, answer "receipt 1" again
//
// The hard case: the repetition arrives while the first request is still being
// processed. It must not start a second time, and it must not fail either. It has
// to WAIT for the result of the first. A std::shared_future can do that: any
// number of threads may wait for it.
//
//     std::promise<int> p;
//     std::shared_future<int> f = p.get_future().share();
//     p.set_value(42);           // all threads in f.get() wake up with 42
//
// YOUR TASK: write `run(key, request, action)`.
//   - the first call with a key runs the action, and returns its result
//   - further calls return the stored result, waiting for it if necessary
//   - if the action throws, everybody who is waiting gets the exception, but the key
//     is forgotten: the next call may try again
//   - the same key with a DIFFERENT request is a bug of the client: throw KeyReused,
//     without waiting
//   - results are forgotten when they are `lifetime` old, counted from the moment
//     they were finished. Remove old ones whenever run is called, or memory would
//     grow for ever. An action that is still running is never removed
//   - actions with different keys run at the same time
//
// Check it:  ./cppling check idempotency_keys
// Stuck?     ./cppling hint idempotency_keys

#pragma once

#include <chrono>
#include <cstddef>
#include <functional>
#include <future>
#include <map>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

struct KeyReused : std::logic_error {
    KeyReused() : std::logic_error("this key was used for another request") {}
};

class IdempotentRunner {
public:
    using Seconds = std::chrono::seconds;

    IdempotentRunner(Seconds lifetime, std::function<Seconds()> now) : lifetime_(lifetime), now_(std::move(now)) {}

    std::string run(const std::string& key, const std::string& request, const std::function<std::string()>& action) {
        // TODO
        return action();
    }

    // How many keys are remembered, including the running ones.
    std::size_t size() const {
        // TODO
        return 0;
    }

private:
    Seconds lifetime_;
    std::function<Seconds()> now_;
    mutable std::mutex m_;
};
