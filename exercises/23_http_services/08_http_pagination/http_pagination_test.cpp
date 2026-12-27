#include "http_pagination.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>
#include <sstream>
#include <string>
#include <vector>

#include "running.hpp"

using nlohmann::json;

namespace {
json get(httplib::Client& c, const std::string& path, int expected = 200) {
    auto r = c.Get(path);
    REQUIRE_MESSAGE(static_cast<bool>(r), "no answer for " << path);
    INFO("the body: " << r->body.substr(0, 200));
    REQUIRE_MESSAGE(r->status == expected, "GET " << path);
    CHECK(r->get_header_value("Content-Type") == "application/json");
    auto j = json::parse(r->body, nullptr, false);
    REQUIRE_MESSAGE(j.is_object(), "expected a JSON object");
    return j;
}
std::vector<long> ids(const json& page) {
    std::vector<long> v;
    for (auto& e : page.at("events")) v.push_back(e.at("id").get<long>());
    return v;
}
// ids 10, 20, 30, ...
void fill(EventStore& store, int n) {
    for (int i = 1; i <= n; ++i) store.add(i * 10, "event " + std::to_string(i));
}
using Longs = std::vector<long>;
}  // namespace

TEST_CASE("the first page, the next one, and the end") {
    EventStore store;
    fill(store, 5);
    Running server([&](httplib::Server& s) { add_routes(s, store); });
    auto c = server.client();
    auto page = get(c, "/events?limit=2");
    CHECK(page["events"][0] == json{{"id", 10}, {"text", "event 1"}});
    CHECK(ids(page) == Longs{10, 20});
    CHECK(page["next"] == "20");
    page = get(c, "/events?limit=2&after=20");
    CHECK(ids(page) == Longs{30, 40});
    page = get(c, "/events?limit=2&after=40");
    CHECK(ids(page) == Longs{50});
    CHECK(page["next"] == nullptr);
}

TEST_CASE("a last page that is exactly full has no next one") {
    EventStore store;
    fill(store, 4);
    Running server([&](httplib::Server& s) { add_routes(s, store); });
    auto c = server.client();
    auto page = get(c, "/events?limit=2&after=20");
    CHECK(ids(page) == Longs{30, 40});
    CHECK_MESSAGE(page["next"] == nullptr, "the next page would be empty");
    page = get(c, "/events?after=40");
    CHECK_MESSAGE(page["events"] == json::array(), "no events is an empty list, not null");
    CHECK(page["next"] == nullptr);
}

TEST_CASE("nothing comes twice when events are deleted or added while reading") {
    EventStore store;
    fill(store, 4);
    Running server([&](httplib::Server& s) { add_routes(s, store); });
    auto c = server.client();
    auto page = get(c, "/events?limit=2");
    store.add(5, "a late one at the start");
    CHECK(ids(get(c, "/events?limit=2&after=" + page["next"].get<std::string>())) == Longs{30, 40});
    CHECK_MESSAGE((ids(get(c, "/events?after=25")) == Longs{30, 40}), "the event of the cursor may have been deleted");
}

TEST_CASE("the size of a page") {
    EventStore store;
    fill(store, 250);
    Running server([&](httplib::Server& s) { add_routes(s, store); });
    auto c = server.client();
    CHECK(ids(get(c, "/events")).size() == 20);
    CHECK(ids(get(c, "/events?limit=1")).size() == 1);
    CHECK(ids(get(c, "/events?limit=100")).size() == 100);
    CHECK_MESSAGE(ids(get(c, "/events?limit=1000000")).size() == 100, "larger numbers count as 100");
    CHECK_MESSAGE(store.largest_read() <= 101, "a page needs at most 101 events, but one read asked for " << store.largest_read());
}

TEST_CASE("nonsense in the parameters") {
    EventStore store;
    Running server([&](httplib::Server& s) { add_routes(s, store); });
    auto c = server.client();
    for (std::string query : {"limit=0", "limit=-1", "limit=x", "limit=2x", "limit=", "after=-1", "after=abc", "after=", "after=99999999999999999999999"}) {
        CAPTURE(query);
        CHECK(get(c, "/events?" + query, 400).contains("error"));
    }
}

TEST_CASE("the export contains everything and is read in pieces") {
    for (int n : {0, 1, 100, 1234}) {
        CAPTURE(n);
        EventStore store;
        fill(store, n);
        Running server([&](httplib::Server& s) { add_routes(s, store); });
        auto r = server.client().Get("/export");
        REQUIRE(static_cast<bool>(r));
        CHECK(r->status == 200);
        CHECK(r->get_header_value("Content-Type") == "application/x-ndjson");
        CHECK_MESSAGE(r->get_header_value("Transfer-Encoding") == "chunked", "the export should be streamed");
        std::istringstream in(r->body);
        int count = 0;
        bool in_order = true;
        for (std::string line; std::getline(in, line);) {
            auto e = json::parse(line, nullptr, false);
            ++count;
            in_order = in_order && e.is_object() && e.value("id", 0) == count * 10 && e.value("text", "") == "event " + std::to_string(count);
        }
        CHECK(count == n);
        CHECK(in_order);
        CHECK_MESSAGE(store.largest_read() <= 100, "read at most 100 events at once");
        CHECK_MESSAGE(store.reads() <= n / 100 + 2, "that many reads were not necessary");
    }
}

TEST_CASE("two exports at the same time don't disturb each other") {
    EventStore store;
    fill(store, 500);
    Running server([&](httplib::Server& s) { add_routes(s, store); });
    std::string a, b;
    {
        std::thread other([&] {
            if (auto r = server.client().Get("/export")) a = r->body;
        });
        if (auto r = server.client().Get("/export")) b = r->body;
        other.join();
    }
    CHECK(!a.empty());
    CHECK(a == b);
}
