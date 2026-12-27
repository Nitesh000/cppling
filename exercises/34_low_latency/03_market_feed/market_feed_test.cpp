#include "market_feed.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <new>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace {
int allocations = 0;
}
void* operator new(std::size_t n) {
    ++allocations;
    if (void* p = std::malloc(n ? n : 1)) return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }

namespace {
// Builds the bytes of a feed.
struct Feed {
    std::vector<std::byte> bytes;

    void number(std::uint64_t v, int size) {
        for (int i = size - 1; i >= 0; --i) bytes.push_back(static_cast<std::byte>(v >> (8 * i)));
    }
    void text(std::string_view s) {
        for (char c : s) bytes.push_back(static_cast<std::byte>(c));
    }
    Feed& add(std::uint64_t id, char side, std::uint32_t qty, std::string_view symbol8, std::uint32_t price,
              std::string_view extra = "") {
        number(26 + extra.size(), 2);
        text("A");
        number(id, 8);
        text(std::string_view(&side, 1));
        number(qty, 4);
        text(symbol8);
        number(price, 4);
        text(extra);
        return *this;
    }
    Feed& cancel(std::uint64_t id, std::uint32_t qty) {
        number(13, 2);
        text("X");
        number(id, 8);
        number(qty, 4);
        return *this;
    }
    Feed& time(std::uint64_t ns) {
        number(9, 2);
        text("T");
        number(ns, 8);
        return *this;
    }
    Feed& raw(std::string_view type_and_body) {
        number(type_and_body.size(), 2);
        text(type_and_body);
        return *this;
    }
};

struct Recorder {
    std::vector<AddOrder> adds;
    std::vector<CancelOrder> cancels;
    std::vector<std::uint64_t> times;
    void on_add(const AddOrder& a) { adds.push_back(a); }
    void on_cancel(const CancelOrder& c) { cancels.push_back(c); }
    void on_time(std::uint64_t t) { times.push_back(t); }
};
}  // namespace

TEST_CASE("each kind of message arrives with all its fields") {
    Feed feed;
    feed.time(34'200'000'000'000).add(0x0102030405060708, 'B', 500, "AAPL    ", 1'892'300).cancel(77, 0xFFFFFFFE);
    Recorder r;
    CHECK_MESSAGE(parse_feed(feed.bytes, r) == feed.bytes.size(), "everything is complete, so everything is used");
    CHECK(r.times == std::vector<std::uint64_t>{34'200'000'000'000});
    REQUIRE(r.adds.size() == 1);
    CHECK(r.adds[0].id == 0x0102030405060708);
    CHECK((r.adds[0].side == Side::buy));
    CHECK(r.adds[0].quantity == 500);
    CHECK(r.adds[0].symbol == "AAPL");
    CHECK(r.adds[0].price == 1'892'300);
    REQUIRE(r.cancels.size() == 1);
    CHECK(r.cancels[0].id == 77);
    CHECK_MESSAGE(r.cancels[0].quantity == 0xFFFFFFFE, "bytes above 0x7f must not become negative");
}

TEST_CASE("symbols of every length") {
    Feed feed;
    feed.add(1, 'S', 1, "LONGNAME", 1).add(2, 'S', 1, "A       ", 1).add(3, 'S', 1, "BRK B   ", 1).add(4, 'S', 1, "        ", 1);
    Recorder r;
    parse_feed(feed.bytes, r);
    REQUIRE(r.adds.size() == 4);
    CHECK((r.adds[0].side == Side::sell));
    CHECK(r.adds[0].symbol == "LONGNAME");
    CHECK(r.adds[1].symbol == "A");
    CHECK(r.adds[2].symbol == "BRK B");
    CHECK(r.adds[3].symbol == "");
}

TEST_CASE("the symbol is not a copy") {
    Feed feed;
    feed.add(1, 'B', 1, "MSFT    ", 1);
    Recorder r;
    parse_feed(feed.bytes, r);
    REQUIRE(r.adds.size() == 1);
    CHECK_MESSAGE(static_cast<const void*>(r.adds[0].symbol.data()) == static_cast<const void*>(feed.bytes.data() + 16),
                  "the string_view should point into the buffer");
}

TEST_CASE("an incomplete message stays for the next time") {
    Feed feed;
    feed.cancel(1, 10).add(2, 'B', 5, "IBM     ", 9);
    for (std::size_t n = 0; n < feed.bytes.size(); ++n) {
        CAPTURE(n);
        // Exactly n bytes on the heap, so that the sanitizer sees each byte too far.
        const auto part = std::make_unique<std::byte[]>(n + 1);
        for (std::size_t i = 0; i < n; ++i) part[i + 1] = feed.bytes[i];
        Recorder r;
        const std::size_t used = parse_feed(std::span<const std::byte>(part.get() + 1, n), r);
        CHECK(used == (n < 15 ? 0u : 15u));
        CHECK(r.cancels.size() == (n < 15 ? 0u : 1u));
        CHECK(r.adds.empty());
    }
}

TEST_CASE("messages from the future are survived") {
    Feed feed;
    feed.raw("Zwhatever").raw("Q").add(5, 'B', 6, "NVDA    ", 7, "new field").cancel(8, 9);
    Recorder r;
    CHECK(parse_feed(feed.bytes, r) == feed.bytes.size());
    REQUIRE(r.adds.size() == 1);
    CHECK(r.adds[0].price == 7);
    REQUIRE(r.cancels.size() == 1);
    CHECK(r.cancels[0].id == 8);
}

TEST_CASE("broken messages throw") {
    Recorder r;
    CHECK_THROWS_AS(parse_feed(Feed{}.raw("").bytes, r), FeedError);
    CHECK_THROWS_AS(parse_feed(Feed{}.raw("X12345678901").bytes, r), FeedError);
    CHECK_THROWS_AS(parse_feed(Feed{}.raw("T1234567").bytes, r), FeedError);
    CHECK_THROWS_AS(parse_feed(Feed{}.raw("A123").bytes, r), FeedError);
    CHECK_THROWS_AS(parse_feed(Feed{}.add(1, 'b', 1, "X       ", 1).bytes, r), FeedError);
    CHECK(r.adds.empty());
}

TEST_CASE("parsing allocates nothing") {
    struct Sum {
        std::uint64_t total = 0;
        void on_add(const AddOrder& a) { total += a.quantity; }
        void on_cancel(const CancelOrder& c) { total -= c.quantity; }
        void on_time(std::uint64_t) {}
    } sum;
    Feed feed;
    for (int i = 0; i < 1000; ++i) feed.time(1).add(1, 'B', 10, "SYMBOL  ", 1).cancel(1, 3);
    const int before = allocations;
    parse_feed(feed.bytes, sum);
    const int used = allocations - before;
    CHECK(sum.total == 7000);
    CHECK(used == 0);
}
