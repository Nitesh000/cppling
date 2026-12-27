#include "always_open_store.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace {

std::string text(const std::vector<Version>& siblings) {
    std::vector<std::string> values;
    for (const auto& s : siblings) values.push_back(s.value);
    std::ranges::sort(values);
    std::string out;
    for (const auto& v : values) out += (out.empty() ? "" : " | ") + v;
    return out.empty() ? "(none)" : out;
}

struct World {
    sim::Network<Message> network;
    Config config;
    std::vector<std::unique_ptr<Node>> nodes;

    explicit World(std::uint64_t seed, Config c = {}, bool syncing = false) : network(seed), config(c) {
        for (int id = 0; id < config.nodes; ++id) {
            nodes.push_back(std::make_unique<Node>(id, config, network));
            start(id);
        }
        if (syncing)
            network.every(200, [this] {
                for (int id = 0; id < config.nodes; ++id)
                    if (!down.contains(id)) nodes[static_cast<std::size_t>(id)]->sync();
            });
    }
    std::set<int> down;
    void start(int id) {
        down.erase(id);
        network.attach(id, [this, id](int from, const Message& m) { nodes[static_cast<std::size_t>(id)]->receive(from, m); });
    }
    void stop(int id) {
        down.insert(id);
        network.detach(id);
    }
    Node& node(int id) { return *nodes[static_cast<std::size_t>(id)]; }

    std::string put(int at, const std::string& key, const std::string& value, const Clock& context = {}) {
        int calls = 0;
        std::string result = "no answer";
        node(at).put(key, value, context, [&](bool ok) {
            ++calls;
            result = ok ? "ok" : "failed";
        });
        network.run_for(300);
        return calls > 1 ? "answered " + std::to_string(calls) + " times" : result;
    }
    std::string get(int at, const std::string& key, Clock* context = nullptr) {
        int calls = 0;
        std::string result = "no answer";
        node(at).get(key, [&](std::optional<std::vector<Version>> siblings) {
            ++calls;
            result = siblings ? text(*siblings) : "failed";
            if (siblings && context)
                for (const auto& s : *siblings)
                    for (auto [n, count] : s.clock) (*context)[n] = std::max((*context)[n], count);
        });
        network.run_for(300);
        return calls > 1 ? "answered " + std::to_string(calls) + " times" : result;
    }
    // A node that has no copy of the key.
    int outsider(const std::string& key) const {
        const auto replicas = replicas_for(key, config);
        for (int id = 0; id < config.nodes; ++id)
            if (!std::ranges::contains(replicas, id)) return id;
        return -1;
    }
};

}  // namespace

TEST_CASE("part 1: one clock can be older than another") {
    CHECK(older({{1, 1}}, {{1, 2}}));
    CHECK(older({}, {{1, 1}}));
    CHECK(older({{1, 1}}, {{1, 1}, {2, 1}}));
    CHECK_FALSE(older({{1, 2}}, {{1, 1}}));
    CHECK_FALSE_MESSAGE(older({{1, 1}}, {{1, 1}}), "equal isn't older");
    CHECK_FALSE_MESSAGE(older({{1, 1}, {2, 0}}, {{1, 1}}), "a counter of 0 is the same as none");
    CHECK_FALSE_MESSAGE(older({{1, 1}}, {{2, 1}}), "neither knows of the other");
    CHECK_FALSE(older({{1, 1}, {2, 3}}, {{1, 2}, {2, 1}}));
}

TEST_CASE("part 1: siblings are versions that don't know of each other") {
    std::vector<Version> s;
    add_version(s, {{{1, 1}}, "a"});
    CHECK(text(s) == "a");
    add_version(s, {{{1, 2}}, "b"});
    CHECK_MESSAGE(text(s) == "b", "b was written by somebody who had seen a");
    add_version(s, {{{1, 1}}, "a"});
    CHECK_MESSAGE(text(s) == "b", "an old copy of a arrived late");
    add_version(s, {{{1, 2}}, "b"});
    CHECK_MESSAGE(text(s) == "b", "the same version again");
    add_version(s, {{{1, 1}, {2, 1}}, "c"});
    add_version(s, {{{3, 1}}, "d"});
    CHECK(text(s) == "b | c | d");
    add_version(s, {{{1, 2}, {2, 1}}, "e"});
    CHECK_MESSAGE(text(s) == "d | e", "e has seen b and c, but not d");
}

TEST_CASE("part 2: a replica stores versions and gives them back") {
    sim::Network<Message> network(1);
    Node node(0, {}, network);
    std::vector<Message> received;
    network.attach(9, [&](int, const Message& m) { received.push_back(m); });
    node.receive(9, ReplicaPut{7, "k", {{{{1, 1}}, "a"}, {{{2, 1}}, "b"}}});
    network.run_for(50);
    REQUIRE_MESSAGE(received.size() == 1, "a ReplicaPut should be answered");
    REQUIRE(std::holds_alternative<ReplicaPutAck>(received[0]));
    CHECK(std::get<ReplicaPutAck>(received[0]).request == 7);
    CHECK(text(node.stored("k")) == "a | b");
    node.receive(9, ReplicaGet{8, "k"});
    network.run_for(50);
    node.receive(9, ReplicaGet{9, "unknown"});
    network.run_for(50);
    REQUIRE_MESSAGE(received.size() == 3, "each ReplicaGet should be answered, also for an unknown key");
    REQUIRE(std::holds_alternative<ReplicaGetReply>(received[1]));
    CHECK(std::get<ReplicaGetReply>(received[1]).request == 8);
    CHECK(text(std::get<ReplicaGetReply>(received[1]).versions) == "a | b");
    CHECK(text(std::get<ReplicaGetReply>(received[2]).versions) == "(none)");
}

TEST_CASE("part 3: every node takes requests for every key") {
    World w(1);
    CHECK(w.get(0, "cart") == "(none)");
    for (int id = 0; id < 5; ++id) {
        CAPTURE(id);
        const std::string key = "key" + std::to_string(id);
        CHECK(w.put(id, key, "v") == "ok");
        CHECK(w.get((id + 1) % 5, key) == "v");
        for (int n = 0; n < 5; ++n) {
            const bool responsible = std::ranges::contains(replicas_for(key, w.config), n);
            CHECK_MESSAGE((w.node(n).stored(key).size() == 1) == responsible, "node " << n << " is " << (responsible ? "" : "not ") << "responsible for " << key);
        }
    }
}

TEST_CASE("part 3: a client that has seen the old value replaces it") {
    World w(2);
    CHECK(w.put(0, "cart", "milk") == "ok");
    for (int id = 0; id < 5; ++id) {
        Clock context;
        w.get(id, "cart", &context);
        CHECK(w.put(id, "cart", "from " + std::to_string(id), context) == "ok");
        CHECK(w.get(0, "cart") == "from " + std::to_string(id));
    }
}

TEST_CASE("part 3: counters are never used twice, also not after a write without context") {
    World w(3);
    CHECK(w.put(1, "a", "one") == "ok");
    CHECK(w.put(1, "a", "two", {{1, 5}}) == "ok");
    CHECK(w.put(1, "b", "three") == "ok");
    std::set<Clock> clocks;
    for (const auto& key : {"a", "b"})
        for (const auto& v : w.node(replicas_for(key, w.config)[0]).stored(key)) clocks.insert(v.clock);
    CHECK_MESSAGE(clocks.contains(Clock{{1, 6}}), "the context had 5 for node 1, so the next number is 6");
    CHECK_MESSAGE(clocks.contains(Clock{{1, 7}}), "node 1 has already used 6");
}

TEST_CASE("part 3: quorums decide between yes and no, exactly once") {
    World w(4);
    const auto replicas = replicas_for("k", w.config);
    const int client = w.outsider("k");
    CHECK(w.put(client, "k", "v") == "ok");
    w.stop(replicas[0]);
    Clock context;
    CHECK_MESSAGE(w.get(client, "k", &context) == "v", "2 of 3 replicas are there");
    CHECK(w.put(client, "k", "w", context) == "ok");
    w.stop(replicas[1]);
    CHECK_MESSAGE(w.get(client, "k") == "failed", "only 1 of 3 is left, but R is 2");
    CHECK_MESSAGE(w.put(client, "k", "x", context) == "failed", "only 1 of 3 is left, but W is 2");
}

TEST_CASE("part 3: repeated answers from one replica don't make a quorum") {
    World w(5);
    w.network.duplicates = 1;
    const auto replicas = replicas_for("k", w.config);
    w.stop(replicas[0]);
    w.stop(replicas[1]);
    const int client = w.outsider("k");
    CHECK(w.put(client, "k", "v") == "failed");
    CHECK(w.get(client, "k") == "failed");
}

TEST_CASE("part 3: a new request can be started from inside `done`") {
    World w(6);
    std::string result;
    w.node(0).put("k", "v", {}, [&](bool) {
        w.node(0).get("k", [&](std::optional<std::vector<Version>> s) { result = s ? text(*s) : "failed"; });
    });
    w.network.run_for(500);
    CHECK(result == "v");
}

TEST_CASE("part 4: nodes that missed something catch up") {
    World w(7, {}, true);
    const auto replicas = replicas_for("k", w.config);
    const int client = w.outsider("k");
    w.stop(replicas[0]);
    CHECK(w.put(client, "k", "v") == "ok");
    w.start(replicas[0]);
    CHECK(w.node(replicas[0]).stored("k").empty());
    w.network.run_for(10'000);
    CHECK_MESSAGE(text(w.node(replicas[0]).stored("k")) == "v", "it was down during the write, but 10 seconds of sync should have fixed that");
    for (int id = 0; id < 5; ++id)
        if (!std::ranges::contains(replicas, id)) CHECK_MESSAGE(w.node(id).stored("k").empty(), "node " << id << " isn't responsible for this key");
}

TEST_CASE("the whole story: a shopping cart in a split network") {
    // One copy everywhere, one confirmation is enough: always open.
    World w(8, {.nodes = 4, .copies = 4, .write_quorum = 1, .read_quorum = 1}, true);
    CHECK(w.put(0, "cart", "milk") == "ok");
    w.network.run_for(5000);
    Clock seen_by_ada, seen_by_bob;
    CHECK(w.get(1, "cart", &seen_by_ada) == "milk");
    CHECK(w.get(3, "cart", &seen_by_bob) == "milk");

    w.network.partition({{0, 1}, {2, 3}});
    CHECK_MESSAGE(w.put(1, "cart", "milk, bread", seen_by_ada) == "ok", "the shop is open on this side of the split");
    CHECK_MESSAGE(w.put(3, "cart", "milk, tea", seen_by_bob) == "ok", "and on the other side");
    w.network.run_for(5000);
    CHECK(w.get(0, "cart") == "milk, bread");
    CHECK(w.get(2, "cart") == "milk, tea");

    w.network.heal();
    w.network.run_for(10'000);
    Clock both;
    CHECK_MESSAGE(w.get(0, "cart", &both) == "milk, bread | milk, tea", "neither edit knew of the other, so both must survive");
    CHECK(w.put(0, "cart", "milk, bread, tea", both) == "ok");
    w.network.run_for(10'000);
    for (int id = 0; id < 4; ++id) CHECK_MESSAGE(w.get(id, "cart") == "milk, bread, tea", "asked node " << id);
}

TEST_CASE("chaos: in the end all copies are equal, and no confirmed value is lost") {
    for (std::uint64_t seed = 20; seed < 35; ++seed) {
        CAPTURE(seed);
        World w(seed, {}, true);
        w.network.loss = 0.1;
        w.network.duplicates = 0.1;
        w.network.max_delay = 80;
        auto& random = w.network.random();
        const std::vector<std::string> keys{"a", "b", "c"};
        std::map<std::string, std::vector<Version>> confirmed;
        for (int i = 0; i < 40; ++i) {
            const int id = static_cast<int>(random.between(0, 4));
            if (random.chance(0.2)) w.down.contains(id) ? w.start(id) : w.stop(id);
            const int at = static_cast<int>(random.between(0, 4));
            const auto& key = keys[static_cast<std::size_t>(random.between(0, 2))];
            Clock context;
            w.get(at, key, &context);
            const std::string value = "v" + std::to_string(i);
            if (w.put(at, key, value, context) != "ok") continue;
            Version written;
            for (int n = 0; n < 5; ++n)
                for (const auto& v : w.node(n).stored(key))
                    if (v.value == value) written = v;
            REQUIRE_MESSAGE(written.value == value, "put said ok, but no node has the value");
            confirmed[key].push_back(written);
        }
        w.network.loss = 0;
        for (int id = 0; id < 5; ++id) w.start(id);
        w.network.run_for(20'000);
        for (const auto& key : keys) {
            CAPTURE(key);
            const auto replicas = replicas_for(key, w.config);
            const auto expected = text(w.node(replicas[0]).stored(key));
            for (int r : replicas) CHECK_MESSAGE(text(w.node(r).stored(key)) == expected, "the replicas still differ after 20 quiet seconds");
            for (const auto& v : confirmed[key]) {
                const auto now = w.node(replicas[0]).stored(key);
                CHECK_MESSAGE(std::ranges::any_of(now, [&](const Version& n) { return n.clock == v.clock || older(v.clock, n.clock); }),
                              v.value << " was confirmed, but it's gone and nothing newer replaced it");
            }
        }
    }
}
