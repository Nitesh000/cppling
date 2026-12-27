// typed_event_bus: Modules that don't know each other
//
// When an order is placed, the warehouse must pack it, a mail must go out and
// the statistics must count it. If the order module calls all of them, it depends
// on everything. With an EVENT BUS it only says what happened:
//
//     orders --publish(OrderPlaced)--> [ bus ] --> warehouse
//                                              --> mail
//                                              --> statistics
//
// An event is a plain struct, named in the past tense: it is a fact. The type of
// the struct decides who gets it. How can one bus store handlers for types it has
// never heard of? `typeid` gives a key for every type, and `std::type_index`
// makes it usable in a map:
//
//     std::map<std::type_index, std::string> names;
//     names[typeid(int)] = "a whole number";
//
// YOUR TASK:
//   - on<E>(handler): the handler is called with a const E& for every event of
//     exactly this type, in the order of registration
//   - publish(event): calls the handlers. If a handler publishes another event,
//     that one WAITS until all handlers have seen the current one. So everybody
//     sees the events in the same order. The outermost publish returns when all
//     waiting events are done
//   - a handler that throws a std::exception doesn't stop the others. The bus
//     collects what() in errors(), and goes on
//   - a handler may register new handlers. They get events that are delivered
//     after the current one
//
// Threads don't matter here.
//
// Check it:  ./cppling check typed_event_bus
// Stuck?     ./cppling hint typed_event_bus

#pragma once

#include <exception>
#include <functional>
#include <map>
#include <string>
#include <typeindex>
#include <typeinfo>
#include <utility>
#include <vector>

class EventBus {
public:
    template <class E>
    void on(std::function<void(const E&)> handler) {
        // TODO
    }

    template <class E>
    void publish(E event) {
        // TODO
    }

    const std::vector<std::string>& errors() const { return errors_; }

private:
    std::vector<std::string> errors_;
};
