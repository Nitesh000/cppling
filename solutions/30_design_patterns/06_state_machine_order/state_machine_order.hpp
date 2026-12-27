// state_machine_order: solution

#pragma once

#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

struct Cart { long price; };
struct Paid { long amount; };
struct Shipped { std::string tracking; };
struct Delivered {};
struct Cancelled { long refund; };
using State = std::variant<Cart, Paid, Shipped, Delivered, Cancelled>;

struct Pay { long amount; };
struct Ship { std::string tracking; };
struct Deliver {};
struct Cancel {};
using Event = std::variant<Pay, Ship, Deliver, Cancel>;

template <class... Fs>
struct overloaded : Fs... {
    using Fs::operator()...;
};

// A pure function: no members, no side effects. That makes the rules easy to
// read, to test as a table, and to compare with the picture.
inline std::optional<State> next(const State& state, const Event& event) {
    using Next = std::optional<State>;  // all lambdas must return the same type
    return std::visit(overloaded{
                          [](const Cart& c, const Pay& p) -> Next {
                              if (p.amount != c.price) return std::nullopt;
                              return Paid{p.amount};
                          },
                          [](const Cart&, const Cancel&) -> Next { return Cancelled{0}; },
                          [](const Paid&, const Ship& s) -> Next { return Shipped{s.tracking}; },
                          [](const Paid& p, const Cancel&) -> Next { return Cancelled{p.amount}; },
                          [](const Shipped&, const Deliver&) -> Next { return Delivered{}; },
                          // Here a default is right: everything that isn't
                          // listed is forbidden, also for future states.
                          [](const auto&, const auto&) -> Next { return std::nullopt; },
                      },
                      state, event);
}

inline std::string describe(const State& state) {
    // No generic lambda this time, on purpose: whoever adds a state gets a
    // compiler error here instead of a wrong text in production.
    return std::visit(overloaded{
                          [](const Cart&) { return std::string("cart"); },
                          [](const Paid& p) { return "paid " + std::to_string(p.amount); },
                          [](const Shipped& s) { return "shipped as " + s.tracking; },
                          [](const Delivered&) { return std::string("delivered"); },
                          [](const Cancelled& c) { return "cancelled, refund " + std::to_string(c.refund); },
                      },
                      state);
}

// Larger machines (nested states, timers, entry and exit actions) are often
// written with a library, for example Boost.MSM or Boost.SML.
class Order {
public:
    explicit Order(long price) : state_(Cart{price}) {}

    bool handle(const Event& event) {
        auto n = next(state_, event);
        if (!n) return false;
        state_ = std::move(*n);
        history_.push_back(describe(state_));
        return true;
    }

    const State& state() const { return state_; }
    const std::vector<std::string>& history() const { return history_; }

private:
    State state_;
    std::vector<std::string> history_;
};
