#include "hidden_dependencies.hpp"

#include <doctest/doctest.h>

#include <functional>
#include <string>
#include <type_traits>

using Day = std::function<long()>;

// The tests are templates, so that they compile before the refactoring as well.
template <class Service, class Test>
static void with_injection(Test test) {
    if constexpr (std::is_constructible_v<Service, Config, Day, Printer&>) test.template operator()<Service>();
    else FAIL("InvoiceService can't be created from (Config, std::function<long()>, Printer&) yet");
}

TEST_CASE("the constructor says what the service needs") {
    CHECK_MESSAGE((std::is_constructible_v<InvoiceService, Config, Day, Printer&>), "needed: InvoiceService(Config, std::function<long()>, Printer&)");
    CHECK_MESSAGE(!std::is_default_constructible_v<InvoiceService>, "InvoiceService() hides what the class needs");
}

TEST_CASE("the invoice is printed on the printer that was handed over") {
    with_injection<InvoiceService>([]<class S>() {
        Printer printer;
        const int before = Printer::printers_created;
        S s(Config{.vat_percent = 10, .days_to_pay = 30}, [] { return 500L; }, printer);
        CHECK(s.invoice("Ada", 1000) == 1100);
        CHECK(s.invoice("Bob", 99) == 108);
        REQUIRE(printer.pages.size() == 2);
        CHECK(printer.pages[0] == "Invoice 500-1 for Ada: 1100, pay until day 530");
        CHECK(printer.pages[1] == "Invoice 500-2 for Bob: 108, pay until day 530");
        CHECK_MESSAGE(Printer::printers_created == before, "the service must not create a Printer of its own");
    });
}

TEST_CASE("the global configuration has no influence") {
    with_injection<InvoiceService>([]<class S>() {
        Printer printer;
        Config mine{.vat_percent = 7, .days_to_pay = 1};
        S s(mine, [] { return 1L; }, printer);
        const Config saved = Config::instance();
        Config::instance().vat_percent = 50;
        mine.vat_percent = 80;
        CHECK(s.invoice("Ada", 100) == 107);
        Config::instance() = saved;
    });
}

TEST_CASE("an invoice at midnight has one date") {
    with_injection<InvoiceService>([]<class S>() {
        Printer printer;
        long day = 100;
        S s(Config{}, [&] { return day++; }, printer);
        s.invoice("Ada", 100);
        REQUIRE(printer.pages.size() == 1);
        CHECK(printer.pages[0] == "Invoice 100-1 for Ada: 119, pay until day 114");
        CHECK_MESSAGE(day == 101, "ask for the day once for each invoice");
    });
}

TEST_CASE("the composition root connects the real parts") {
    Printer printer;
    const Config saved = Config::instance();
    Config::instance() = Config{.vat_percent = 20, .days_to_pay = 0};
    auto s = make_real_service(printer);
    const long before = today();
    CHECK(s.invoice("Eve", 100) == 120);
    const long after = today();
    Config::instance() = saved;
    REQUIRE_MESSAGE(printer.pages.size() == 1, "make_real_service must use the printer it was given");
    const bool right_day = printer.pages[0].starts_with("Invoice " + std::to_string(before) + "-1 ") ||
                           printer.pages[0].starts_with("Invoice " + std::to_string(after) + "-1 ");
    CAPTURE(printer.pages[0]);
    CHECK_MESSAGE(right_day, "the real service uses today()");
}
