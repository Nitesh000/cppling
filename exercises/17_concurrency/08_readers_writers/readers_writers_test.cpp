#include "readers_writers.hpp"

#include <doctest/doctest.h>

#include <atomic>
#include <latch>
#include <string>
#include <thread>
#include <vector>

#include "watchdog.hpp"

TEST_CASE("one thread") {
    PriceList list;
    list.set("tea", 3);
    auto load = [](const std::string& item) { return static_cast<int>(item.size()); };
    CHECK(list.get_or_load("tea", load) == 3);
    CHECK_MESSAGE(list.get_or_load("chocolate", load) == 9, "an unknown price must be loaded");
    list.set("chocolate", 4);
    CHECK_MESSAGE(list.get_or_load("chocolate", load) == 4, "a newer price replaces the loaded one");
    int items = 0;
    list.visit([&](const PriceList::Prices& p) { items = static_cast<int>(p.size()); });
    CHECK(items == 2);
}

TEST_CASE("three visitors look at the prices at the same time") {
    Watchdog dog("each of the 3 visitors waits until all 3 are inside, so visitors must not shut each other out");
    PriceList list;
    list.set("tea", 3);
    std::latch all_inside(3);
    std::atomic<int> sum = 0;
    {
        std::vector<std::jthread> threads;
        for (int i = 0; i < 3; ++i)
            threads.emplace_back([&] {
                list.visit([&](const PriceList::Prices& p) {
                    all_inside.arrive_and_wait();
                    sum += p.at("tea");
                });
            });
    }
    CHECK(sum == 9);
}

TEST_CASE("a known price can be read while somebody visits the list") {
    Watchdog dog("get_or_load of a known price, while another thread is reading the list");
    PriceList list;
    list.set("tea", 3);
    std::latch inside(1), price_read(1);
    std::jthread visitor([&] {
        list.visit([&](const PriceList::Prices&) {
            inside.count_down();
            price_read.wait();
        });
    });
    inside.wait();
    CHECK(list.get_or_load("tea", [](const std::string&) { return -1; }) == 3);
    price_read.count_down();
}

TEST_CASE("a new price is loaded once, even if four threads want it") {
    Watchdog dog("4 threads ask for the same new items");
    PriceList list;
    std::atomic<int> loads = 0, wrong = 0;
    {
        std::latch start(4);
        std::vector<std::jthread> threads;
        for (int t = 0; t < 4; ++t)
            threads.emplace_back([&] {
                start.arrive_and_wait();
                for (int i = 0; i < 300; ++i) {
                    int price = list.get_or_load("item " + std::to_string(i), [&, i](const std::string&) {
                        ++loads;
                        std::this_thread::yield();
                        return i;
                    });
                    if (price != i) ++wrong;
                }
            });
    }
    CHECK(wrong == 0);
    CHECK_MESSAGE(loads == 300, "300 items need 300 loads. What can happen between looking and loading?");
}

TEST_CASE("prices change while others read them") {
    Watchdog dog("one thread sets prices, two read them");
    PriceList list;
    std::atomic<int> wrong = 0;
    {
        std::vector<std::jthread> threads;
        threads.emplace_back([&] {
            for (int i = 0; i < 500; ++i) list.set("item " + std::to_string(i % 50), i);
        });
        for (int t = 0; t < 2; ++t)
            threads.emplace_back([&] {
                for (int i = 0; i < 200; ++i)
                    list.visit([&](const PriceList::Prices& p) {
                        for (auto& [name, price] : p)
                            if (name != "item " + std::to_string(price % 50)) ++wrong;
                    });
            });
    }
    CHECK(wrong == 0);
}
