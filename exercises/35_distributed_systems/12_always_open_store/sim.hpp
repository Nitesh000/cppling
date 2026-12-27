// A whole network inside one thread. You don't edit this file, but do read it.
//
// Real networks are slow, lose messages, deliver them twice and in the wrong
// order. This one does all of that too, with one difference: time is a number
// and chance comes from a seed, so every run is the same. A bug that shows up
// with seed 17 shows up every time you use seed 17. Real databases such as
// FoundationDB and TigerBeetle are tested in exactly this way.
#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <set>
#include <utility>
#include <vector>

namespace sim {

using Time = std::int64_t;  // milliseconds since the start of the simulation

// The splitmix64 generator. The ones in <random> would do, but the
// distributions there give different numbers on different platforms.
class Random {
public:
    explicit Random(std::uint64_t seed) : state_(seed) {}

    std::uint64_t next() {
        std::uint64_t z = (state_ += 0x9e3779b97f4a7c15ULL);
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
        return z ^ (z >> 31);
    }
    // A number from low to high, both included.
    std::int64_t between(std::int64_t low, std::int64_t high) {
        return low + static_cast<std::int64_t>(next() % static_cast<std::uint64_t>(high - low + 1));
    }
    bool chance(double probability) { return static_cast<double>(next() >> 11) * 0x1.0p-53 < probability; }

private:
    std::uint64_t state_;
};

template <class Message>
class Network {
public:
    using Handler = std::function<void(int from, const Message& message)>;

    Time min_delay = 1;  // each message takes a random time in this range,
    Time max_delay = 10; // so a later one can overtake an earlier one
    double loss = 0;       // how often a message disappears
    double duplicates = 0; // how often a message arrives twice

    explicit Network(std::uint64_t seed) : random_(seed) {}

    Time now() const { return now_; }
    Random& random() { return random_; }
    int sent() const { return sent_; }

    // Messages to `node` go to this function from now on.
    void attach(int node, Handler handler) { handlers_[node] = std::move(handler); }
    // A crashed computer: whatever arrives for it is lost.
    void detach(int node) { handlers_.erase(node); }

    void send(int from, int to, Message message) {
        ++sent_;
        if (random_.chance(loss)) return;
        const int copies = random_.chance(duplicates) ? 2 : 1;
        for (int i = 0; i < copies; ++i)
            after(random_.between(min_delay, max_delay), [this, from, to, message] {
                if (!connected(from, to)) return;
                if (auto it = handlers_.find(to); it != handlers_.end()) {
                    Handler handler = it->second;  // a copy: it may detach itself
                    handler(from, message);
                }
            });
    }

    // Calls `action` once, `delay` milliseconds from now.
    void after(Time delay, std::function<void()> action) {
        events_.emplace(std::pair(now_ + delay, order_++), std::move(action));
    }

    // Calls `action` every `interval` milliseconds, for ever.
    void every(Time interval, std::function<void()> action) {
        after(interval, [this, interval, action] {
            action();
            every(interval, action);
        });
    }

    // Lets time pass, and with it everything that is planned for that time.
    void run_for(Time duration) {
        const Time end = now_ + duration;
        while (!events_.empty() && events_.begin()->first.first <= end) {
            auto event = events_.extract(events_.begin());
            now_ = event.key().first;
            event.mapped()();
        }
        now_ = end;
    }

    // Cuts the network: only nodes in the same group can talk. Nodes that are
    // in no group are on their own.
    void partition(const std::vector<std::set<int>>& groups) {
        group_.clear();
        int number = 1;
        for (const auto& group : groups) {
            for (int node : group) group_[node] = number;
            ++number;
        }
        cut_ = true;
    }
    void heal() { cut_ = false; }

    bool connected(int a, int b) const {
        if (!cut_ || a == b) return true;
        auto x = group_.find(a), y = group_.find(b);
        return x != group_.end() && y != group_.end() && x->second == y->second;
    }

private:
    Random random_;
    Time now_ = 0;
    std::uint64_t order_ = 0;  // events at the same time happen in this order
    int sent_ = 0;
    bool cut_ = false;
    std::map<int, int> group_;
    std::map<int, Handler> handlers_;
    std::map<std::pair<Time, std::uint64_t>, std::function<void()>> events_;
};

}  // namespace sim
