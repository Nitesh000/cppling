#include "gossip_members.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <memory>
#include <set>
#include <string>

namespace {

struct Cluster {
    sim::Network<Rumours> network;
    GossipConfig config;
    std::map<int, std::unique_ptr<Member>> members;

    explicit Cluster(std::uint64_t seed, GossipConfig c = {}) : network(seed), config(c) {
        network.every(100, [this] {
            for (auto& [_, member] : members) member->tick();
        });
    }
    // Everybody knows only member 0 in the beginning.
    void start(int id, std::int64_t generation) {
        members[id] = std::make_unique<Member>(id, generation, config, network);
        network.attach(id, [this, id](int, const Rumours& rumours) { members.at(id)->receive(rumours); });
        if (id != 0) members[id]->join(0);
    }
    void crash(int id) {
        network.detach(id);
        members.erase(id);
    }
    // How many members have exactly this opinion?
    int agree(const std::set<int>& expected) {
        return static_cast<int>(std::ranges::count_if(members, [&](auto& m) { return m.second->alive() == expected; }));
    }
};

std::set<int> range(int from, int to) {
    std::set<int> out;
    for (int i = from; i < to; ++i) out.insert(i);
    return out;
}

}  // namespace

TEST_CASE("a member that is alone knows itself") {
    Cluster c(1);
    c.start(0, 1);
    CHECK(c.members[0]->alive() == std::set{0});
    c.network.run_for(5000);
    CHECK(c.members[0]->alive() == std::set{0});
    CHECK_MESSAGE(c.network.sent() == 0, "there is nobody to talk to");
}

TEST_CASE("a member that was never heard of isn't alive") {
    Cluster c(1);
    c.start(1, 1);  // it was told about member 0, which never started
    c.network.run_for(1000);
    CHECK(c.members[1]->alive() == std::set{1});
}

TEST_CASE("each tick sends to `fanout` different members") {
    sim::Network<Rumours> network(5);
    Member member(0, 1, {.fanout = 3}, network);
    std::map<int, int> received;
    for (int i = 1; i <= 5; ++i) {
        member.join(i);
        network.attach(i, [&received, i](int, const Rumours& rumours) {
            ++received[i];
            CHECK_MESSAGE(rumours.contains(0), "a member should also tell about itself");
        });
    }
    network.attach(0, [](int, const Rumours&) { FAIL_CHECK("a member sent a message to itself"); });
    member.tick();
    network.run_for(100);
    CHECK_MESSAGE(received.size() == 3, "3 different members should have got a message");
    for (int i = 0; i < 100; ++i) member.tick();
    network.run_for(100);
    CHECK_MESSAGE(network.sent() == 303, "101 ticks with 3 messages each");
    for (int i = 1; i <= 5; ++i) CHECK_MESSAGE(received[i] > 30, "the choice should be random, member " << i << " got only " << received[i] << " of 303 messages");
}

TEST_CASE("20 members find each other through one of them") {
    Cluster c(2);
    for (int i = 0; i < 20; ++i) c.start(i, 1);
    c.network.run_for(3000);
    CHECK_MESSAGE(c.agree(range(0, 20)) == 20, "after 3 seconds all 20 should know all 20");
}

TEST_CASE("a crashed member is noticed by everybody, and only that one") {
    Cluster c(3);
    for (int i = 0; i < 20; ++i) c.start(i, 1);
    c.network.run_for(3000);
    c.crash(7);
    c.network.run_for(5000);
    auto rest = range(0, 20);
    rest.erase(7);
    CHECK_MESSAGE(c.agree(rest) == 19, "5 seconds after the crash. If 7 is still alive for somebody: is its entry renewed by rumours that contain nothing new?");
}

TEST_CASE("lost and repeated messages don't make healthy members look dead") {
    Cluster c(4);
    c.network.loss = 0.2;
    c.network.duplicates = 0.2;
    for (int i = 0; i < 12; ++i) c.start(i, 1);
    c.network.run_for(3000);
    for (int second = 0; second < 20; ++second) {
        c.network.run_for(1000);
        CAPTURE(second);
        CHECK(c.agree(range(0, 12)) == 12);
    }
}

TEST_CASE("a member that restarts is believed at once") {
    Cluster c(5);
    for (int i = 0; i < 8; ++i) c.start(i, 1);
    c.network.run_for(30'000);  // its counter is about 300 now
    c.crash(4);
    c.network.run_for(5000);
    CHECK_FALSE(c.members[0]->alive().contains(4));
    c.start(4, 2);  // its counter begins at 0 again, but the generation is newer
    c.network.run_for(2000);
    CHECK_MESSAGE(c.agree(range(0, 8)) == 8, "2 seconds after the restart");
}

TEST_CASE("a cut network splits the cluster, and it grows together again") {
    Cluster c(6);
    for (int i = 0; i < 10; ++i) c.start(i, 1);
    c.network.run_for(3000);
    c.network.partition({range(0, 4), range(4, 10)});
    c.network.run_for(6000);
    CHECK_MESSAGE(c.agree(range(0, 4)) == 4, "0 to 3 can only reach each other");
    CHECK_MESSAGE(c.agree(range(4, 10)) == 6, "4 to 9 can only reach each other");
    c.network.run_for(60'000);
    c.network.heal();
    c.network.run_for(3000);
    CHECK_MESSAGE(c.agree(range(0, 10)) == 10, "the network works again. Does anybody still talk to members that seemed dead?");
}
