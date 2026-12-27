#include "typed_event_bus.hpp"

#include <doctest/doctest.h>

#include <memory>
#include <stdexcept>
#include <string>

namespace {
struct OrderPlaced { int id; };
struct StockLow { std::string item; };
struct Tick { int left; };
}  // namespace

TEST_CASE("the type of the event decides who hears it") {
    EventBus bus;
    std::string log;
    bus.on<OrderPlaced>([&](const OrderPlaced& e) { log += "mail" + std::to_string(e.id) + " "; });
    bus.on<StockLow>([&](const StockLow& e) { log += "buy:" + e.item + " "; });
    bus.on<OrderPlaced>([&](const OrderPlaced& e) { log += "pack" + std::to_string(e.id) + " "; });
    bus.publish(OrderPlaced{7});
    bus.publish(StockLow{"tea"});
    CHECK(log == "mail7 pack7 buy:tea ");
}

TEST_CASE("an event without handlers is fine") {
    EventBus bus;
    bus.publish(OrderPlaced{1});
    CHECK(bus.errors().empty());
}

TEST_CASE("events published by a handler wait for their turn") {
    EventBus bus;
    std::string log;
    bus.on<OrderPlaced>([&](const OrderPlaced&) {
        log += "A1 ";
        bus.publish(StockLow{"x"});
        log += "A2 ";
    });
    bus.on<OrderPlaced>([&](const OrderPlaced&) { log += "B "; });
    bus.on<StockLow>([&](const StockLow&) { log += "S "; });
    bus.publish(OrderPlaced{1});
    CHECK_MESSAGE(log == "A1 A2 B S ", "all handlers see OrderPlaced before anybody sees StockLow; got ", log);
}

TEST_CASE("a long chain of events doesn't fill the stack") {
    EventBus bus;
    int count = 0;
    bus.on<Tick>([&](const Tick& t) {
        ++count;
        if (t.left > 0) bus.publish(Tick{t.left - 1});
    });
    bus.publish(Tick{50'000});
    CHECK(count == 50'001);
}

TEST_CASE("one broken handler doesn't stop the others") {
    EventBus bus;
    int good = 0;
    bus.on<OrderPlaced>([](const OrderPlaced&) { throw std::runtime_error("mail server is down"); });
    bus.on<OrderPlaced>([&](const OrderPlaced&) { ++good; });
    bus.publish(OrderPlaced{1});
    bus.publish(OrderPlaced{2});
    CHECK(good == 2);
    REQUIRE(bus.errors().size() == 2);
    CHECK(bus.errors()[0] == "mail server is down");
}

TEST_CASE("the bus still works after something that isn't a std::exception") {
    EventBus bus;
    int ticks = 0;
    bus.on<OrderPlaced>([](const OrderPlaced&) { throw 42; });
    bus.on<Tick>([&](const Tick&) { ++ticks; });
    CHECK_THROWS_AS(bus.publish(OrderPlaced{1}), int);
    bus.publish(Tick{0});
    CHECK_MESSAGE(ticks == 1, "the bus must not believe forever that it is still delivering");
}

TEST_CASE("handlers can be registered while an event is delivered") {
    EventBus bus;
    int late = 0;
    bus.on<Tick>([&](const Tick& t) {
        if (t.left != 1) return;
        for (int i = 0; i < 40; ++i) bus.on<Tick>([&](const Tick&) { ++late; });
        bus.publish(Tick{0});
    });
    bus.publish(Tick{1});
    CHECK_MESSAGE(late == 40, "the new handlers get the second event, but not the current one");
}
