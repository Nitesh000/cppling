#include "checkpoint_order_service.hpp"

#include <doctest/doctest.h>

#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

struct World : Stock, Payments, Store, Bus {
    std::map<std::string, int> items{{"tea", 10}};
    std::map<std::string, long> money{{"ada", 10'000}};
    std::map<std::string, Order> orders;
    std::vector<Event> events;
    std::map<long, bool> sent;
    std::string log;                 // every call that changes something
    std::vector<std::string> heard;  // what arrived on the bus
    bool payments_down = false, store_down = false;
    long bus_breaks_at = 0;  // number of the event that can't be published

    bool reserve(const std::string& item, int q) override {
        log += "reserve ";
        if (items[item] < q) return false;
        items[item] -= q;
        return true;
    }
    void release(const std::string& item, int q) override { log += "release "; items[item] += q; }
    bool charge(const std::string& c, long cents) override {
        log += "charge ";
        if (payments_down) throw std::runtime_error("payments are down");
        if (money[c] < cents) return false;
        money[c] -= cents;
        return true;
    }
    void refund(const std::string& c, long cents) override { log += "refund "; money[c] += cents; }
    std::optional<Order> find(const std::string& id) const override {
        auto it = orders.find(id);
        return it == orders.end() ? std::nullopt : std::optional(it->second);
    }
    void save(const Order& o, const std::string& e) override {
        log += "save ";
        if (store_down) throw std::runtime_error("disk full");
        orders[o.id] = o;
        events.push_back({static_cast<long>(events.size()) + 1, e});
    }
    std::vector<Event> unsent() const override {
        std::vector<Event> out;
        for (auto& e : events)
            if (!sent.contains(e.number)) out.push_back(e);
        return out;
    }
    void mark_sent(long n) override { log += "sent" + std::to_string(n) + " "; sent[n] = true; }
    void publish(const Event& e) override {
        log += "publish" + std::to_string(e.number) + " ";
        if (e.number == bus_breaks_at) throw std::runtime_error("no connection");
        heard.push_back(e.text);
    }
    OrderService service{*this, *this, *this};
};

const Order tea{"o1", "ada", "tea", 3, 500};

std::string error_of(World& w, const Order& o) {
    try {
        (void)w.service.place(o);
    } catch (const std::runtime_error& e) {
        return e.what();
    }
    return "(no exception)";
}

}  // namespace

TEST_CASE("place: a good order takes stock and money, and is saved") {
    World w;
    CHECK((w.service.place(tea) == Placed::Ok));
    CHECK(w.log == "reserve charge save ");
    CHECK(w.items["tea"] == 7);
    CHECK_MESSAGE(w.money["ada"] == 8'500, "3 pieces for 5.00 each");
    CHECK(w.orders.contains("o1"));
    REQUIRE(w.events.size() == 1);
    CHECK(w.events[0].text == "order placed: o1");
}

TEST_CASE("place: big orders don't overflow") {
    World w;
    w.items["gold"] = 2'000'000;
    w.money["ada"] = 9'000'000'000'000;
    CHECK((w.service.place({"g", "ada", "gold", 1'000'000, 5'000'000}) == Placed::Ok));
    CHECK(w.money["ada"] == 4'000'000'000'000);
}

TEST_CASE("place: nonsense is refused before anything happens") {
    World w;
    CHECK((w.service.place({"o", "ada", "tea", 0, 500}) == Placed::Invalid));
    CHECK((w.service.place({"o", "ada", "tea", -1, 500}) == Placed::Invalid));
    CHECK((w.service.place({"o", "ada", "tea", 1, 0}) == Placed::Invalid));
    CHECK(w.log == "");
}

TEST_CASE("place: the same order twice is one order") {
    World w;
    w.service.place(tea);
    w.log.clear();
    CHECK((w.service.place(tea) == Placed::Ok));
    CHECK_MESSAGE(w.log == "", "the second request must not reserve, charge or save");
    Order other = tea;
    other.quantity = 1;
    CHECK((w.service.place(other) == Placed::Conflict));
    CHECK(w.log == "");
}

TEST_CASE("place: without stock nobody pays") {
    World w;
    CHECK((w.service.place({"o", "ada", "tea", 11, 1}) == Placed::OutOfStock));
    CHECK(w.log == "reserve ");
    CHECK(w.items["tea"] == 10);
}

TEST_CASE("place: a refused payment gives the stock back") {
    World w;
    CHECK((w.service.place({"o", "ada", "tea", 5, 5'000}) == Placed::PaymentRefused));
    CHECK(w.log == "reserve charge release ");
    CHECK(w.items["tea"] == 10);
    CHECK(w.orders.empty());
}

TEST_CASE("place: a payment service that is down gives the stock back too") {
    World w;
    w.payments_down = true;
    CHECK(error_of(w, tea) == "payments are down");
    CHECK_MESSAGE(w.log == "reserve charge release ", "nothing was charged, so nothing is refunded");
    CHECK(w.items["tea"] == 10);
}

TEST_CASE("place: if saving fails, everything is undone in reverse order") {
    World w;
    w.store_down = true;
    CHECK(error_of(w, tea) == "disk full");
    CHECK(w.log == "reserve charge save refund release ");
    CHECK(w.items["tea"] == 10);
    CHECK(w.money["ada"] == 10'000);
}

TEST_CASE("relay: events arrive in order, each once") {
    World w;
    for (const char* id : {"a", "b", "c"}) w.service.place({id, "ada", "tea", 1, 1});
    w.log.clear();
    CHECK(relay(w, w) == 3);
    CHECK_MESSAGE(w.log == "publish1 sent1 publish2 sent2 publish3 sent3 ", "mark an event only after it was published");
    CHECK(relay(w, w) == 0);
    CHECK(w.heard == std::vector<std::string>{"order placed: a", "order placed: b", "order placed: c"});
}

TEST_CASE("relay: a problem stops it, and the next run goes on there") {
    World w;
    for (const char* id : {"a", "b", "c"}) w.service.place({id, "ada", "tea", 1, 1});
    w.log.clear();
    w.bus_breaks_at = 2;
    int n = -1;
    CHECK_NOTHROW(n = relay(w, w));
    CHECK(n == 1);
    CHECK_MESSAGE(w.log == "publish1 sent1 publish2 ", "event 3 must not overtake event 2");
    w.bus_breaks_at = 0;
    CHECK(relay(w, w) == 2);
    CHECK(w.heard == std::vector<std::string>{"order placed: a", "order placed: b", "order placed: c"});
}
