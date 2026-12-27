// checkpoint_order_service: Checkpoint: an order service that keeps its word
//
// The core of a shop, with everything from this chapter: ports, injected
// dependencies, expected errors as values, unexpected ones at the border, and
// events. The interesting question is: what if it fails in the MIDDLE?
//
//     reserve stock --> charge money --> save order + event
//          |                 |                  |
//          |              fails:             fails:
//          |              release            refund, release
//
// Every step that is already done has to be undone in reverse order. This is
// called COMPENSATION (or a "saga" between services).
//
// Then the event "order placed" must reach the other modules. If you save the
// order and then publish, a crash in between loses the event for ever. So the
// event is stored in the same transaction as the order: the TRANSACTIONAL OUTBOX.
// Somebody else delivers it later, again and again until it worked.
//
// YOUR TASK:
//   place(order)
//     - quantity and price must be positive, otherwise Invalid
//     - an id that is already stored: if the order is exactly the same, the answer
//       is Ok, but nothing happens (the client just asked twice). If it's a
//       different order, the answer is Conflict
//     - no stock: OutOfStock. Payment refused: PaymentRefused
//     - an exception from a port: compensate, then the SAME exception goes on to
//       the caller
//     - after a failure everything is as before, and nothing was saved
//     - the text of the event: "order placed: <id>"
//   relay(store, bus)
//     - publishes the unsent events, oldest first, and marks each one as sent
//       AFTER it was published
//     - if publish throws, it stops: later events must not overtake. No exception
//       gets out. It returns how many were published
//
// Check it:  ./cppling check checkpoint_order_service
// Stuck?     ./cppling hint checkpoint_order_service

#pragma once

#include "ports.hpp"

#include <functional>
#include <stdexcept>
#include <string>
#include <utility>

enum class Placed { Ok, Invalid, Conflict, OutOfStock, PaymentRefused };

class OrderService {
public:
    OrderService(Stock& stock, Payments& payments, Store& store) : stock_(stock), payments_(payments), store_(store) {}

    Placed place(const Order& order) {
        // TODO
        return Placed::Ok;
    }

private:
    Stock& stock_;
    Payments& payments_;
    Store& store_;
};

inline int relay(Store& store, Bus& bus) {
    // TODO
    return -1;
}
