// checkpoint_order_service: solution

#pragma once

#include "ports.hpp"

#include <functional>
#include <stdexcept>
#include <string>
#include <utility>

enum class Placed { Ok, Invalid, Conflict, OutOfStock, PaymentRefused };

// A scope guard: does its job at the end of the scope, unless it was dismissed.
// Several guards run in reverse order, exactly what a compensation needs.
class Undo {
public:
    explicit Undo(std::function<void()> f) : undo_(std::move(f)) {}
    Undo(const Undo&) = delete;
    Undo& operator=(const Undo&) = delete;
    // An exception from a destructor would end the program. Here refund and
    // release don't throw. In a real system they can fail as well, so the open
    // compensations are stored and repeated, just like the outbox.
    ~Undo() {
        if (undo_) undo_();
    }
    void dismiss() { undo_ = nullptr; }

private:
    std::function<void()> undo_;
};

class OrderService {
public:
    OrderService(Stock& stock, Payments& payments, Store& store) : stock_(stock), payments_(payments), store_(store) {}

    Placed place(const Order& order) {
        if (order.quantity <= 0 || order.price <= 0) return Placed::Invalid;

        // Networks repeat requests. The id from the client makes that harmless.
        if (auto known = store_.find(order.id)) return *known == order ? Placed::Ok : Placed::Conflict;

        if (!stock_.reserve(order.item, order.quantity)) return Placed::OutOfStock;
        Undo unreserve([&] { stock_.release(order.item, order.quantity); });

        const long total = order.price * order.quantity;  // long * int is a long
        if (!payments_.charge(order.customer, total)) return Placed::PaymentRefused;
        Undo unpay([&] { payments_.refund(order.customer, total); });

        // No try/catch: exceptions fly on, and the guards clean up on their way.
        store_.save(order, "order placed: " + order.id);

        unpay.dismiss();
        unreserve.dismiss();
        return Placed::Ok;
    }

private:
    Stock& stock_;
    Payments& payments_;
    Store& store_;
};

// If the process dies between publish and mark_sent, the event is published a
// second time after the restart. "At least once" is the best you can get here, so
// every receiver has to ignore numbers it has seen already.
inline int relay(Store& store, Bus& bus) {
    int published = 0;
    for (auto& e : store.unsent()) {
        try {
            bus.publish(e);
        } catch (const std::runtime_error&) {
            break;  // keep the order: try this one again next time
        }
        store.mark_sent(e.number);
        ++published;
    }
    return published;
}
