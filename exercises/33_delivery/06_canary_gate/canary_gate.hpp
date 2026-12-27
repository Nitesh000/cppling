// The code under test. Don't change it: the tests are your task.
#pragma once

struct Group {
    long requests = 0;
    long errors = 0;
    double p99_ms = 0;  // 99 % of the requests were faster than this
};

enum class Verdict { Wait, Promote, RollBack };

// Compares the canary with the servers that still run the old version.
//   - fewer than 100 requests on the canary: Wait, there isn't enough data. But 10
//     errors or more are a clear sign: RollBack, however few requests there are
//   - the error rate of the canary is more than 1 percentage point above the old
//     one: RollBack. Exactly 1 point is still fine
//   - its p99 is more than 1.5 times the old one: RollBack. But a p99 of up to
//     20 ms is always fast enough
//   - otherwise: Promote
inline Verdict judge(const Group& old_version, const Group& canary) {
    if (canary.requests < 100) {
        if (canary.errors >= 10) return Verdict::RollBack;
        return Verdict::Wait;
    }
    // a/b - c/d > 1/100, without division: no rounding, and no division by zero
    const long old_requests = old_version.requests > 0 ? old_version.requests : 1;
    const long difference = canary.errors * old_requests - old_version.errors * canary.requests;
    if (difference * 100 > canary.requests * old_requests) return Verdict::RollBack;
    if (canary.p99_ms > 20 && canary.p99_ms > old_version.p99_ms * 1.5) return Verdict::RollBack;
    return Verdict::Promote;
}
