// circuit_breaker: solution

#pragma once

#include <chrono>
#include <functional>
#include <mutex>
#include <stdexcept>
#include <type_traits>
#include <utility>

struct CircuitOpen : std::runtime_error {
    CircuitOpen() : std::runtime_error("the circuit breaker is open") {}
};

class CircuitBreaker {
public:
    using Duration = std::chrono::milliseconds;
    using Now = std::function<Duration()>;

    CircuitBreaker(int limit, Duration cooldown, Now now) : limit_(limit), cooldown_(cooldown), now_(std::move(now)) {}

    // Three small steps: ask for permission, run WITHOUT the lock, report.
    template <class Action>
    auto call(Action action) -> decltype(action()) {
        // The report happens in a destructor. That way there is one code path for
        // values, void and exceptions.
        struct Report {
            CircuitBreaker& breaker;
            long phase;
            bool ok = false;
            ~Report() { breaker.after(phase, ok); }
        } report{*this, before()};

        if constexpr (std::is_void_v<decltype(action())>) {
            action();
            report.ok = true;
        } else {
            decltype(auto) result = action();
            report.ok = true;
            return result;
        }
    }

private:
    enum class State { Closed, Open, HalfOpen };

    long before() {
        std::scoped_lock lock(m_);
        if (state_ == State::Open && now_() - opened_at_ >= cooldown_) {
            enter(State::HalfOpen);
            return phase_;  // this caller has the trial
        }
        if (state_ != State::Closed) throw CircuitOpen();
        return phase_;
    }

    void after(long phase, bool ok) {
        std::scoped_lock lock(m_);
        // Every change of the state starts a new phase. A result from an older
        // phase tells us nothing about the present.
        if (phase != phase_) return;
        if (state_ == State::HalfOpen) enter(ok ? State::Closed : State::Open);
        else if (ok) failures_ = 0;
        else if (++failures_ >= limit_) enter(State::Open);
    }

    void enter(State s) {
        state_ = s;
        ++phase_;
        failures_ = 0;
        if (s == State::Open) opened_at_ = now_();
    }

    int limit_;
    Duration cooldown_;
    Now now_;
    std::mutex m_;
    State state_ = State::Closed;
    int failures_ = 0;
    long phase_ = 0;
    Duration opened_at_{};
};

// In real systems the limit is often a rate ("half of the last 100 calls"), and
// errors that are the fault of the caller (HTTP 400) don't count as failures.
