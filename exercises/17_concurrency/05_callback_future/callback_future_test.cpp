#include "callback_future.hpp"

#include <doctest/doctest.h>

#include <latch>
#include <stdexcept>
#include <string>
#include <vector>

#include "watchdog.hpp"

TEST_CASE("the sum of all prices") {
    auto length = [](const std::string& s) { return static_cast<int>(s.size()); };
    CHECK(total_price({"tea", "milk", "jam"}, length) == 10);
    CHECK(total_price({}, length) == 0);
}

TEST_CASE("all prices are requested at the same time") {
    Watchdog dog("each of the 4 requests waits until all 4 have started");
    std::latch all_here(4);
    auto price = [&](const std::string&) {
        all_here.arrive_and_wait();
        return 5;
    };
    CHECK(total_price({"a", "b", "c", "d"}, price) == 20);
}

TEST_CASE("a failed request reaches the caller") {
    auto price = [](const std::string& item) -> int {
        if (item == "unicorn") throw std::out_of_range("we don't sell unicorns");
        return 1;
    };
    CHECK_THROWS_AS(total_price({"tea", "unicorn", "jam"}, price), std::out_of_range);
}

TEST_CASE("a successful download") {
    Watchdog dog("get() on the future of a download");
    Downloader net({{"/hello", "Hello, world"}, {"/empty", ""}});
    auto hello = download(net, "/hello");
    auto empty = download(net, "/empty");
    REQUIRE(hello.valid());
    CHECK(empty.get() == "");
    CHECK(hello.get() == "Hello, world");
}

TEST_CASE("a failed download") {
    Watchdog dog("get() on the future of a failed download");
    Downloader net({});
    auto f = download(net, "/missing");
    int status = 0;
    try {
        f.get();
    } catch (const DownloadError& e) {
        status = e.status;
    }
    CHECK_MESSAGE(status == 404, "get() should throw a DownloadError with the status from the callback");
}
