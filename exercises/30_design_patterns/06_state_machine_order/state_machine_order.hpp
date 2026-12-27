// state_machine_order: States that can't lie
//
// This struct can describe an order, but also a lot of nonsense:
//
//     struct Order { bool paid; bool shipped; std::string tracking; ... };
//
// What is an order that is shipped, not paid, and has no tracking number? With
// a STATE MACHINE every state is a type of its own, which holds exactly the
// data that exists in that state. A std::variant says "one of these". Nonsense
// can't be written down any more: "make illegal states unrepresentable".
//
//     Cart --Pay--> Paid --Ship--> Shipped --Deliver--> Delivered
//      |             |
//      +---Cancel----+--------> Cancelled
//
// All rules live in one function: old state + event -> new state. std::visit
// can take two variants and picks the function for the pair. `overloaded` builds
// one visitor from several lambdas. A generic lambda (`auto`) is only chosen if
// no other one fits exactly:
//
//     std::visit(overloaded{
//         [](const Cat&, const Dog&) { return "run"; },
//         [](const auto&, const auto&) { return "sniff"; },
//     }, first, second);
//
// YOUR TASK: write `next`, `describe` and Order::handle.
//   - Pay needs the exact price, otherwise it isn't allowed. Paid remembers the
//     amount
//   - Cancel: from Cart the refund is 0, from Paid it is the amount paid. After
//     shipping an order can't be cancelled
//   - everything the picture doesn't show gives std::nullopt
//   - describe: "cart", "paid 1200", "shipped as TR-1", "delivered",
//     "cancelled, refund 1200"
//   - handle returns false and changes nothing if the event isn't allowed.
//     Otherwise it takes the new state and adds describe(state) to the history
//
// Check it:  ./cppling check state_machine_order
// Stuck?     ./cppling hint state_machine_order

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

inline std::optional<State> next(const State& state, const Event& event) {
    // TODO
    return state;
}

inline std::string describe(const State& state) {
    // TODO
    return "?";
}

class Order {
public:
    explicit Order(long price) : state_(Cart{price}) {}

    bool handle(const Event& event) {
        // TODO
        return false;
    }

    const State& state() const { return state_; }
    const std::vector<std::string>& history() const { return history_; }

private:
    State state_;
    std::vector<std::string> history_;
};
