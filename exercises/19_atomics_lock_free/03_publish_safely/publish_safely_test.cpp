#include "publish_safely.hpp"

#include <doctest/doctest.h>

#include <atomic>
#include <cstddef>
#include <fstream>
#include <iterator>
#include <string>
#include <thread>
#include <vector>

#include "watchdog.hpp"

namespace {
std::atomic<int> deleted = 0;
struct Board {
    int marks[4] = {};
    ~Board() { ++deleted; }
};
}  // namespace

TEST_CASE("one thread publishes, two read") {
    Watchdog dog("readers wait for the announcement");
    for (int round = 0; round < 50; ++round) {
        Announcement a;
        CHECK(a.read() == nullptr);
        std::vector<std::size_t> sizes(2);
        {
            std::vector<std::jthread> readers;
            for (int i = 0; i < 2; ++i)
                readers.emplace_back([&, i] {
                    const std::vector<std::string>* lines = nullptr;
                    while (!(lines = a.read())) std::this_thread::yield();
                    for (auto& l : *lines) sizes[i] += l.size();
                });
            a.publish({"The library opens at nine,", "and tea is served at four."});
        }
        REQUIRE(sizes[0] == 52);
        REQUIRE(sizes[1] == 52);
    }
}

TEST_CASE("the last user deletes the content") {
    deleted = 0;
    Shared<Board> s(new Board);
    s.add_user();
    s.remove_user();
    CHECK(deleted == 0);
    s.remove_user();
    CHECK(deleted == 1);
}

TEST_CASE("users in different threads") {
    Watchdog dog("4 threads use the content and leave");
    deleted = 0;
    for (int round = 0; round < 100; ++round) {
        Shared<Board> s(new Board);
        std::vector<std::jthread> threads;
        for (int i = 0; i < 4; ++i) {
            s.add_user();
            threads.emplace_back([&, i] {
                s.content().marks[i] = round;
                s.remove_user();
            });
        }
        s.remove_user();
    }
    CHECK_MESSAGE(deleted == 100, "the content must be deleted once per round");
}

TEST_CASE("no stronger memory order than necessary") {
    std::string path = __FILE__;
    path = path.substr(0, path.rfind("publish_safely_test.cpp")) + "publish_safely.hpp";
    std::ifstream in(path);
    REQUIRE(in.good());
    std::string code(std::istreambuf_iterator<char>(in), {}), without_comments;
    for (std::size_t i = 0; i < code.size(); ++i) {
        if (code.compare(i, 2, "//") == 0)
            while (i < code.size() && code[i] != '\n') ++i;
        if (i < code.size()) without_comments += code[i];
    }
    CHECK_MESSAGE(!without_comments.contains("seq_cst"), "seq_cst is stronger than needed here");
    int orders = 0;
    for (std::size_t p = 0; (p = without_comments.find("memory_order", p)) != std::string::npos; ++p) ++orders;
    CHECK_MESSAGE(orders >= 4, "all four atomic operations should name their memory order. Without one you get seq_cst");
    CHECK_MESSAGE(without_comments.contains("fetch_add(1, std::memory_order_relaxed)"), "adding a user needs no more than relaxed");
}
