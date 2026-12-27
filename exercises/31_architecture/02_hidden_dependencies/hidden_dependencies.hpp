// hidden_dependencies: Say what you need
//
// Look at the constructor below: `InvoiceService()`. It claims to need nothing.
// That is a lie. It reads a global configuration, asks the clock of the
// computer, and builds its own printer. So nobody can test it: every day it gives
// a different result, and it always prints on the real printer.
//
// DEPENDENCY INJECTION is a big name for a simple thing: whoever creates an
// object hands over what it needs. No framework is necessary.
//
//     class Kettle { Heater heater_; };                     // always the real one
//
//     class Kettle {
//         Heater& heater_;
//     public:
//         explicit Kettle(Heater& h) : heater_(h) {}         // you decide
//     };
//
// What to hand over? A VALUE for data that doesn't change (a config), a FUNCTION
// for a single action (a clock), a REFERENCE to an interface for a service. Only
// `main` knows all the real parts and puts them together: the "composition root".
//
// YOUR TASK: refactor InvoiceService, without changing what it calculates.
//   - the constructor takes, in this order: a Config, a std::function<long()>
//     that returns today's day, and a Printer&
//   - there is no constructor without parameters any more
//   - the class doesn't use Config::instance(), today() or a Printer of its own
//   - it works with the Config as it was when it was created
//   - every invoice asks for the day once. The first draft asks twice: guess what
//     happens at midnight
//   - make_real_service() is the composition root. It is the only place that may
//     use the global things
//
// Check it:  ./cppling check hidden_dependencies
// Stuck?     ./cppling hint hidden_dependencies

#pragma once

#include "world.hpp"

#include <functional>
#include <string>
#include <utility>

class InvoiceService {
public:
    InvoiceService() = default;

    // Prints an invoice and returns the price with tax, in cents.
    long invoice(const std::string& customer, long net) {
        const long tax = net * Config::instance().vat_percent / 100;
        std::string page = "Invoice " + std::to_string(today()) + "-" + std::to_string(++count_);
        page += " for " + customer + ": " + std::to_string(net + tax);
        page += ", pay until day " + std::to_string(today() + Config::instance().days_to_pay);
        printer_.print(page);
        return net + tax;
    }

private:
    Printer printer_;
    int count_ = 0;
};

inline InvoiceService make_real_service(Printer& printer) {
    (void)printer;
    return InvoiceService();
}
