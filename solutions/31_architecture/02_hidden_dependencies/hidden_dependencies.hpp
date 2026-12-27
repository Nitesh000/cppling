// hidden_dependencies: solution

#pragma once

#include "world.hpp"

#include <functional>
#include <string>
#include <utility>

class InvoiceService {
public:
    // The constructor is honest now. If it ever needs nine parameters, that is no
    // problem of dependency injection: the class does too much, and you can see it.
    InvoiceService(Config config, std::function<long()> day, Printer& printer)
        : config_(config), day_(std::move(day)), printer_(printer) {}

    long invoice(const std::string& customer, long net) {
        const long day = day_();  // asked once, so both dates always match
        const long tax = net * config_.vat_percent / 100;
        std::string page = "Invoice " + std::to_string(day) + "-" + std::to_string(++count_);
        page += " for " + customer + ": " + std::to_string(net + tax);
        page += ", pay until day " + std::to_string(day + config_.days_to_pay);
        printer_.print(page);
        return net + tax;
    }

private:
    Config config_;               // a value: nobody can change it behind our back
    std::function<long()> day_;   // one function doesn't need an interface
    // A reference says "I use it, but I don't own it": the printer must live
    // longer than the service. A std::unique_ptr would say "it's mine now".
    Printer& printer_;
    int count_ = 0;
};

// The composition root. In a program this code is in or near main, and it is the
// only code that knows everything.
inline InvoiceService make_real_service(Printer& printer) {
    return InvoiceService(Config::instance(), today, printer);
}
