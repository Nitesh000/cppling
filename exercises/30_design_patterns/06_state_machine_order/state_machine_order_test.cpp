#include "state_machine_order.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <string>
#include <variant>
#include <vector>

static std::string after(const State& s, const Event& e) {
    auto n = next(s, e);
    return n ? describe(*n) : "not allowed";
}

TEST_CASE("every state can be described") {
    CHECK(describe(Cart{5}) == "cart");
    CHECK(describe(Paid{1200}) == "paid 1200");
    CHECK(describe(Shipped{"TR-1"}) == "shipped as TR-1");
    CHECK(describe(Delivered{}) == "delivered");
    CHECK(describe(Cancelled{1200}) == "cancelled, refund 1200");
}

TEST_CASE("the whole table of states and events") {
    const std::vector<State> states{Cart{100}, Paid{100}, Shipped{"T"}, Delivered{}, Cancelled{0}};
    const std::vector<Event> events{Pay{100}, Ship{"X"}, Deliver{}, Cancel{}};
    const char* expected[5][4] = {
        {"paid 100", "not allowed", "not allowed", "cancelled, refund 0"},
        {"not allowed", "shipped as X", "not allowed", "cancelled, refund 100"},
        {"not allowed", "not allowed", "delivered", "not allowed"},
        {"not allowed", "not allowed", "not allowed", "not allowed"},
        {"not allowed", "not allowed", "not allowed", "not allowed"},
    };
    const char* event_names[] = {"Pay", "Ship", "Deliver", "Cancel"};
    for (std::size_t s = 0; s < states.size(); ++s)
        for (std::size_t e = 0; e < events.size(); ++e) {
            CAPTURE(describe(states[s]));
            CAPTURE(event_names[e]);
            CHECK(after(states[s], events[e]) == expected[s][e]);
        }
}

TEST_CASE("only the exact price is accepted") {
    CHECK(after(Cart{100}, Pay{99}) == "not allowed");
    CHECK(after(Cart{100}, Pay{101}) == "not allowed");
    CHECK(after(Cart{0}, Pay{0}) == "paid 0");
}

TEST_CASE("an order goes its way and remembers it") {
    Order o(700);
    CHECK_FALSE(o.handle(Ship{"early"}));
    CHECK(std::holds_alternative<Cart>(o.state()));
    CHECK(o.history().empty());

    CHECK(o.handle(Pay{700}));
    CHECK(o.handle(Ship{"TR-9"}));
    CHECK_FALSE(o.handle(Cancel{}));
    CHECK(o.handle(Deliver{}));
    CHECK(std::holds_alternative<Delivered>(o.state()));
    REQUIRE(o.history().size() == 3);
    CHECK(o.history()[0] == "paid 700");
    CHECK(o.history()[1] == "shipped as TR-9");
    CHECK(o.history()[2] == "delivered");
}

TEST_CASE("a paid order that is cancelled gives the money back") {
    Order o(700);
    o.handle(Pay{700});
    CHECK(o.handle(Cancel{}));
    REQUIRE(std::holds_alternative<Cancelled>(o.state()));
    CHECK(std::get<Cancelled>(o.state()).refund == 700);
    CHECK_FALSE(o.handle(Pay{700}));
}
