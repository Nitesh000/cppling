#include "raft_kv.hpp"

#include <algorithm>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "stages.hpp"

namespace {

// What Cluster and ServerCluster have in common: nodes that start, stop and send.
template <class Node>
struct Base {
    sim::Network<Message> network;
    int size;
    std::map<int, Disk> disks;
    std::map<int, std::unique_ptr<Node>> nodes;
    std::map<Term, int> leaders;

    Base(std::uint64_t seed, int n) : network(seed), size(n) {}
    virtual ~Base() = default;
    virtual std::unique_ptr<Node> make(int id, sim::Random random) = 0;
    virtual const Raft& raft(int id) const = 0;

    void begin() {
        for (int id = 0; id < size; ++id) start(id);
        network.every(10, [this] {
            for (auto& [id, node] : nodes) node->tick(network.now());
            for (auto& [id, node] : nodes) {
                if (!raft(id).is_leader()) continue;
                auto [it, is_new] = leaders.emplace(raft(id).term(), id);
                REQUIRE_MESSAGE((is_new || it->second == id), "term " << raft(id).term() << " has two leaders: " << it->second << " and " << id);
            }
        });
    }
    Send sender(int id) {
        return [this, id](int to, const Message& m) { network.send(id, to, m); };
    }
    void start(int id) {
        nodes[id] = make(id, sim::Random(network.random().next()));
        network.attach(id, [this, id](int from, const Message& m) { nodes.at(id)->receive(from, m, network.now()); });
    }
    void stop(int id) {
        network.detach(id);
        nodes.erase(id);
    }
    // The leader with the highest term, or -1.
    int leader() const {
        int best = -1;
        for (auto& [id, node] : nodes)
            if (raft(id).is_leader() && (best < 0 || raft(id).term() > raft(best).term())) best = id;
        return best;
    }
    int wait_for_leader() {
        for (int i = 0; i < 300; ++i) {
            network.run_for(10);
            const int id = leader();
            if (id < 0) continue;
            int followers = 0;
            for (auto& [other, node] : nodes) followers += raft(other).leader() == id;
            if (followers * 2 > size) return id;
        }
        return -1;
    }
    // One of the usual accidents.
    void accident() {
        auto& random = network.random();
        const int id = static_cast<int>(random.between(0, size - 1));
        if (random.chance(0.3)) nodes.contains(id) ? stop(id) : start(id);
        if (random.chance(0.15)) {
            std::vector<std::set<int>> groups(2);
            for (int i = 0; i < size; ++i) groups[random.chance(0.5)].insert(i);
            network.partition(groups);
        }
        if (random.chance(0.25)) network.heal();
    }
    void repair() {
        network.loss = network.duplicates = 0;
        network.max_delay = 10;
        network.heal();
        for (int id = 0; id < size; ++id)
            if (!nodes.contains(id)) start(id);
    }
};

// Raft without a store: it only records what is applied.
struct Cluster : Base<Raft> {
    std::map<Index, std::string> truth;                 // index -> the command that anybody applied there
    std::map<int, std::vector<std::string>> applied;    // by the current life of each node
    std::map<int, Index> last;

    Cluster(std::uint64_t seed, int n) : Base(seed, n) { begin(); }
    const Raft& raft(int id) const override { return *nodes.at(id); }
    std::unique_ptr<Raft> make(int id, sim::Random random) override {
        applied[id].clear();
        last[id] = 0;
        auto apply = [this, id](Index index, const std::string& command) {
            REQUIRE_MESSAGE(index > last[id], "node " << id << " applied entry " << index << " after entry " << last[id]);
            last[id] = index;
            REQUIRE_MESSAGE(!command.empty(), "empty commands shouldn't be applied");
            auto [it, is_new] = truth.emplace(index, command);
            REQUIRE_MESSAGE(it->second == command, "entry " << index << " is '" << command << "' on node " << id << ", but another node applied '" << it->second << "' there");
            applied[id].push_back(command);
        };
        return std::make_unique<Raft>(id, size, disks[id], Raft::Callbacks{sender(id), apply, [](const std::string&) {}}, random, network.now());
    }
    bool propose(const std::string& command) {
        const int id = leader();
        return id >= 0 && nodes[id]->propose(command, network.now()).has_value();
    }
    std::string history(int id) const {
        std::string out;
        for (const auto& c : applied.at(id)) out += c + " ";
        return out;
    }
};

struct ServerCluster : Base<Server> {
    ServerCluster(std::uint64_t seed, int n) : Base(seed, n) { begin(); }
    const Raft& raft(int id) const override { return nodes.at(id)->raft(); }
    std::unique_ptr<Server> make(int id, sim::Random random) override {
        return std::make_unique<Server>(id, size, disks[id], sender(id), random, network.now());
    }
};

// Sends one command after the other, and repeats each until somebody says ok.
struct Client {
    ServerCluster& cluster;
    int id;
    std::uint64_t sequence = 0;
    int target = 0;
    bool busy = false;
    int attempts = 0;
    std::string result = {};
    std::function<void(const std::string&)> finished = {};

    void start(Operation op, const std::string& key, const std::string& value, std::function<void(const std::string&)> then = {}) {
        busy = true;
        finished = std::move(then);
        attempt({id, ++sequence, op, key, value});
    }
    void attempt(const Command& command) {
        if (!busy || command.sequence != sequence) return;
        ++attempts;
        if (cluster.nodes.contains(target)) {
            cluster.nodes[target]->request(command, [this, command](const Reply& reply) {
                if (!busy || command.sequence != sequence || reply.status != Reply::ok) return;
                busy = false;
                result = reply.value;
                if (finished) finished(result);
            }, cluster.network.now());
        }
        if (!busy) return;
        // No good answer in 400 ms: ask the next one.
        cluster.network.after(400, [this, command] {
            if (!busy || command.sequence != sequence) return;
            target = (target + 1) % cluster.size;
            attempt(command);
        });
    }
    std::string run(Operation op, const std::string& key, const std::string& value = "") {
        start(op, key, value);
        for (int i = 0; i < 1000 && busy; ++i) cluster.network.run_for(10);
        return busy ? "(no answer in 10 seconds)" : result;
    }
};

}  // namespace

STAGE(1, "a cluster elects one leader and keeps it") {
    for (std::uint64_t seed = 1; seed <= 5; ++seed) {
        CAPTURE(seed);
        Cluster c(seed, 5);
        const int leader = c.wait_for_leader();
        REQUIRE_MESSAGE(leader >= 0, "after 3 seconds a majority should follow one leader");
        const Term term = c.raft(leader).term();
        c.network.run_for(5000);
        CHECK_MESSAGE((c.leader() == leader && c.raft(leader).term() == term), "nothing was wrong, so the leader should stay");
        for (auto& [id, node] : c.nodes) CHECK(node->leader() == leader);
    }
}

STAGE(1, "a new leader after a crash, but none without a majority") {
    Cluster c(3, 5);
    const int first = c.wait_for_leader();
    REQUIRE(first >= 0);
    c.stop(first);
    c.network.run_for(1000);
    const int second = c.wait_for_leader();
    REQUIRE(second >= 0);
    c.stop(second);
    c.network.run_for(1000);
    const int third = c.wait_for_leader();
    REQUIRE(third >= 0);
    c.stop(third);
    c.network.run_for(3000);
    CHECK_MESSAGE(c.leader() == -1, "only 2 of 5 are left");
    c.start(first);
    c.network.run_for(1000);
    CHECK(c.wait_for_leader() >= 0);
}

STAGE(1, "votes follow the rules") {
    Disk disk;
    disk.term = 4;
    disk.log = {{1, "a"}, {3, "b"}};
    std::string answer;
    Raft node(0, 3, disk, {[&](int, const Message& m) {
        if (auto* reply = std::get_if<VoteReply>(&m)) {
            answer = reply->granted ? "yes" : "no";
            if (reply->granted) CHECK_MESSAGE(disk.voted_for.has_value(), "the vote must be on disk before it's sent");
        }
    }, [](Index, const std::string&) {}, [](const std::string&) {}}, sim::Random(1), 0);
    auto ask = [&](int from, Term term, Index last_index, Term last_term) {
        node.receive(from, VoteRequest{term, last_index, last_term}, 1);
        return answer;
    };
    CHECK_MESSAGE(ask(1, 3, 9, 3) == "no", "term 3 is over");
    CHECK_MESSAGE(ask(1, 5, 9, 2) == "no", "its last entry is from an older term");
    CHECK_MESSAGE(ask(1, 5, 1, 3) == "no", "its log is shorter");
    CHECK(ask(2, 5, 2, 3) == "yes");
    CHECK_MESSAGE(ask(1, 5, 9, 9) == "no", "the vote of term 5 is given away");
    CHECK(ask(2, 5, 2, 3) == "yes");
    CHECK(ask(1, 6, 9, 9) == "yes");
}

STAGE(2, "commands are applied everywhere in the same order") {
    Cluster c(1, 5);
    const int leader = c.wait_for_leader();
    REQUIRE(leader >= 0);
    for (auto& [id, node] : c.nodes)
        if (id != leader) CHECK_FALSE_MESSAGE(node->propose("x", c.network.now()).has_value(), "only the leader accepts commands");
    for (const std::string command : {"a", "b", "c"}) CHECK(c.propose(command));
    c.network.run_for(500);
    for (int id = 0; id < 5; ++id) CHECK_MESSAGE(c.history(id) == "a b c ", "node " << id);
}

STAGE(2, "a cluster of one works alone") {
    Cluster c(1, 1);
    REQUIRE(c.wait_for_leader() == 0);
    CHECK(c.propose("a"));
    c.network.run_for(20);
    CHECK(c.history(0) == "a ");
}

STAGE(2, "a leader without a majority commits nothing, and its entries are replaced") {
    Cluster c(2, 5);
    const int old = c.wait_for_leader();
    REQUIRE(old >= 0);
    CHECK(c.propose("before"));
    c.network.run_for(300);
    const int friend_of_old = (old + 1) % 5;
    std::set<int> rest;
    for (int id = 0; id < 5; ++id)
        if (id != old && id != friend_of_old) rest.insert(id);
    c.network.partition({{old, friend_of_old}, rest});
    for (int i = 0; i < 5; ++i) c.nodes[old]->propose("lost" + std::to_string(i), c.network.now());
    c.network.run_for(2000);
    CHECK(c.history(old) == "before ");
    const int now = c.leader();
    REQUIRE_MESSAGE((now >= 0 && rest.contains(now)), "the three others should have a new leader");
    CHECK(c.propose("after"));
    c.network.run_for(500);
    c.network.heal();
    c.network.run_for(2000);
    for (int id = 0; id < 5; ++id) CHECK_MESSAGE(c.history(id) == "before after ", "node " << id);
}

STAGE(2, "a new leader brings older entries to an end") {
    // Entry 1 is on a majority, but its leader is gone. No client sends anything new.
    Cluster c(4, 3);
    for (int id = 0; id < 3; ++id) c.stop(id);
    for (int id = 0; id < 2; ++id) {
        c.disks[id].term = 1;
        c.disks[id].log = {{1, "old"}};
    }
    for (int id = 0; id < 3; ++id) c.start(id);
    REQUIRE(c.wait_for_leader() >= 0);
    c.network.run_for(500);
    for (int id = 0; id < 3; ++id) CHECK_MESSAGE(c.history(id) == "old ", "node " << id << ". Did the new leader add its empty entry?");
}

STAGE(3, "the whole cluster restarts") {
    Cluster c(5, 3);
    REQUIRE(c.wait_for_leader() >= 0);
    std::string expected;
    for (int i = 0; i < 20; ++i) {
        CHECK(c.propose("c" + std::to_string(i)));
        expected += "c" + std::to_string(i) + " ";
        c.network.run_for(30);
    }
    c.network.run_for(300);
    for (int id = 0; id < 3; ++id) c.stop(id);
    c.network.run_for(1000);
    for (int id = 0; id < 3; ++id) c.start(id);
    REQUIRE(c.wait_for_leader() >= 0);
    c.network.run_for(500);
    for (int id = 0; id < 3; ++id) CHECK_MESSAGE(c.history(id) == expected, "node " << id << " should apply everything again after a restart");
}

STAGE(3, "entries are on disk before they are confirmed") {
    Disk disk;
    Index confirmed = 0;
    Raft node(0, 3, disk, {[&](int, const Message& m) {
        if (auto* reply = std::get_if<AppendReply>(&m); reply && reply->ok) {
            confirmed = reply->match;
            CHECK_MESSAGE(disk.log.size() >= reply->match, "it confirmed entries that would be lost in a crash right now");
            CHECK(disk.term == reply->term);
        }
    }, [](Index, const std::string&) {}, [](const std::string&) {}}, sim::Random(1), 0);
    node.receive(1, AppendRequest{2, 0, 0, {{1, "a"}, {2, "b"}}, 0}, 1);
    CHECK(confirmed == 2);
    node.receive(1, AppendRequest{2, 0, 0, {{1, "a"}}, 0}, 2);
    CHECK_MESSAGE(disk.log.size() == 2, "a late copy of an old request must not shorten the log");
}

STAGE(3, "chaos: nodes never disagree about an entry") {
    std::size_t total = 0;
    for (std::uint64_t seed = 1; seed <= 8; ++seed) {
        CAPTURE(seed);
        Cluster c(seed, 5);
        c.network.loss = 0.1;
        c.network.duplicates = 0.1;
        c.network.max_delay = 50;
        for (int i = 0; i < 60; ++i) {
            c.accident();
            for (int k = 0; k < 3; ++k) {
                for (auto& [id, node] : c.nodes) node->propose(std::to_string(i) + "." + std::to_string(k) + "@" + std::to_string(id), c.network.now());
                c.network.run_for(c.network.random().between(1, 100));
            }
        }
        c.repair();
        c.network.run_for(3000);
        for (int id = 1; id < 5; ++id) CHECK_MESSAGE(c.history(id) == c.history(0), "3 quiet seconds later, nodes 0 and " << id << " still differ");
        CHECK(c.applied[0].size() == c.truth.size());
        total += c.truth.size();
    }
    CHECK_MESSAGE(total > 150, "only " << total << " commands were applied in 8 runs");
}

STAGE(4, "the store executes each command once") {
    Store s;
    CHECK(s.apply({1, 1, Operation::get, "k", ""}) == "");
    s.apply({1, 2, Operation::put, "k", "a"});
    s.apply({2, 1, Operation::append, "k", "b"});
    CHECK(s.apply({1, 3, Operation::get, "k", ""}) == "ab");
    s.apply({2, 1, Operation::append, "k", "b"});
    CHECK_MESSAGE(s.apply({1, 4, Operation::get, "k", ""}) == "ab", "client 2 sent its first command twice");
    s.apply({2, 2, Operation::append, "k", "c"});
    s.apply({2, 1, Operation::append, "k", "b"});
    CHECK_MESSAGE(s.apply({1, 4, Operation::get, "k", ""}) == "ab", "a repeated get returns the same answer as the first time");
    CHECK(s.apply({1, 5, Operation::get, "k", ""}) == "abc");
    s.apply({1, 6, Operation::remove, "k", ""});
    CHECK(s.apply({1, 7, Operation::get, "k", ""}) == "");
    s.apply({1, 8, Operation::append, "new", "x"});
    CHECK(s.apply({1, 9, Operation::get, "new", ""}) == "x");
}

STAGE(5, "clients get answers") {
    ServerCluster c(1, 5);
    Client client{c, 1};
    CHECK(client.run(Operation::put, "name", "ada") == "");
    CHECK(client.run(Operation::get, "name") == "ada");
    client.run(Operation::append, "name", " lovelace");
    CHECK(client.run(Operation::get, "name") == "ada lovelace");
    Client other{c, 2};
    CHECK(other.run(Operation::get, "name") == "ada lovelace");
    for (int i = 0; i < 2; ++i) {
        const int leader = c.wait_for_leader();
        REQUIRE(leader >= 0);
        c.stop(leader);
        CHECK_MESSAGE(client.run(Operation::get, "name") == "ada lovelace", "after " << i + 1 << " of 5 nodes crashed");
    }
}

STAGE(5, "followers send clients on") {
    ServerCluster c(2, 3);
    const int leader = c.wait_for_leader();
    REQUIRE(leader >= 0);
    c.network.run_for(200);
    for (int id = 0; id < 3; ++id) {
        if (id == leader) continue;
        int calls = 0;
        c.nodes[id]->request({1, 1, Operation::get, "k", ""}, [&](const Reply& r) {
            ++calls;
            CHECK(r.status == Reply::not_leader);
            CHECK_MESSAGE(r.leader == leader, "the reply should say who the leader is");
        }, c.network.now());
        CHECK_MESSAGE(calls == 1, "this answer needs no waiting");
    }
}

STAGE(5, "a leader that is cut off never answers with old data") {
    ServerCluster c(3, 5);
    const int old = c.wait_for_leader();
    REQUIRE(old >= 0);
    Client client{c, 1};
    client.target = old;
    client.run(Operation::put, "k", "old");
    std::set<int> rest;
    for (int id = 0; id < 5; ++id)
        if (id != old) rest.insert(id);
    c.network.partition({{old}, rest});
    int answers = 0;
    Reply answer;
    auto done = [&](const Reply& r) {
        ++answers;
        answer = r;
    };
    c.nodes[old]->request({7, 1, Operation::get, "k", ""}, done, c.network.now());
    client.target = (old + 1) % 5;
    client.run(Operation::put, "k", "new");
    c.network.run_for(1000);
    CHECK_MESSAGE((answers == 0 || answer.status != Reply::ok), "it answered '" << answer.value << "', but the value is 'new' now");
    c.network.heal();
    c.network.run_for(1000);
    CHECK_MESSAGE(answers == 1, "when it learns that it isn't the leader any more, it should tell the client, once");
    CHECK(answer.status == Reply::not_leader);
    CHECK(client.run(Operation::get, "k") == "new");
}

STAGE(6, "snapshots contain everything that matters") {
    Store a;
    a.apply({1, 1, Operation::put, "x;:", "1"});
    a.apply({1, 2, Operation::put, "", "empty key"});
    a.apply({2, 1, Operation::append, "y", "y"});
    a.apply({3, 1, Operation::get, "x;:", ""});
    Store b;
    b.apply({9, 9, Operation::put, "other", "state"});
    b.restore(a.snapshot());
    CHECK(b.snapshot() == a.snapshot());
    CHECK(b.apply({1, 3, Operation::get, "", ""}) == "empty key");
    CHECK(b.apply({1, 4, Operation::get, "other", ""}) == "");
    b.apply({2, 1, Operation::append, "y", "y"});
    CHECK_MESSAGE(b.apply({1, 5, Operation::get, "y", ""}) == "y", "client 2 repeated a command from before the snapshot");
    CHECK(b.apply({3, 1, Operation::get, "x;:", ""}) == "1");
}

STAGE(6, "the log stays short") {
    ServerCluster c(1, 3);
    Client client{c, 1};
    for (int i = 0; i < 400; ++i) REQUIRE(client.run(Operation::append, "k", "x") == "");
    c.network.run_for(500);
    for (int id = 0; id < 3; ++id) {
        CAPTURE(id);
        CHECK_MESSAGE(c.disks[id].log.size() <= 2 * Server::snapshot_after, "after 400 commands there are still " << c.disks[id].log.size() << " entries on disk");
        CHECK(c.disks[id].snapshot.index > 200);
    }
    for (int id = 0; id < 3; ++id) c.stop(id);
    for (int id = 0; id < 3; ++id) c.start(id);
    CHECK_MESSAGE(client.run(Operation::get, "k") == std::string(400, 'x'), "after all nodes restarted from their snapshots");
}

STAGE(6, "a node that missed too much gets a snapshot") {
    ServerCluster c(2, 3);
    Client client{c, 1};
    client.run(Operation::put, "k", "");
    const int leader = c.wait_for_leader();
    REQUIRE(leader >= 0);
    const int sleeper = (leader + 1) % 3, third = (leader + 2) % 3;
    c.stop(sleeper);
    for (int i = 0; i < 300; ++i) REQUIRE(client.run(Operation::append, "k", "x") == "");
    c.start(sleeper);
    c.network.run_for(1000);
    CHECK_MESSAGE(c.nodes[sleeper]->store().snapshot() == c.nodes[leader]->store().snapshot(), "it was away for 300 commands, and the leader doesn't have these entries any more");
    c.stop(third);  // now the sleeper is needed for a majority
    CHECK(client.run(Operation::append, "k", "y") == "");
    CHECK(client.run(Operation::get, "k") == std::string(300, 'x') + "y");
}

STAGE(7, "chaos: clients can't tell that five computers are failing all the time") {
    int total = 0;
    for (std::uint64_t seed = 1; seed <= 6; ++seed) {
        CAPTURE(seed);
        ServerCluster c(seed, 5);
        c.network.loss = 0.08;
        c.network.duplicates = 0.08;
        c.network.max_delay = 40;
        // Clients append words to one text, or read it. Each word is unique, so
        // the text itself shows the order in which everything happened.
        std::vector<std::unique_ptr<Client>> clients;
        for (int id = 0; id < 4; ++id) clients.push_back(std::make_unique<Client>(Client{c, id, 0, id}));
        std::vector<std::string> confirmed, reads;
        std::string longest;
        for (int i = 0; i < 250; ++i) {
            if (i % 3 == 0) c.accident();
            for (auto& client : clients) {
                if (client->busy) continue;
                if (c.network.random().chance(0.5)) {
                    const std::string word = "<" + std::to_string(client->id) + "." + std::to_string(client->sequence) + ">";
                    client->start(Operation::append, "text", word, [&confirmed, word](const std::string&) { confirmed.push_back(word); });
                } else {
                    // All this was confirmed before the read began, so it must be in the answer.
                    client->start(Operation::get, "text", "", [&reads, &longest, before = confirmed, seen = longest](const std::string& text) {
                        for (const auto& word : before) REQUIRE_MESSAGE(text.contains(word), word << " was confirmed, but a later read doesn't show it");
                        REQUIRE_MESSAGE(text.starts_with(seen), "a read shows less than an earlier one");
                        if (text.size() > longest.size()) longest = text;
                        reads.push_back(text);
                    });
                }
            }
            c.network.run_for(c.network.random().between(1, 60));
        }
        c.repair();
        for (int i = 0; i < 100; ++i) c.network.run_for(100);
        for (auto& client : clients) CHECK_MESSAGE(!client->busy, "all is repaired, but client " << client->id << " gets no answer");
        const std::string text = clients[0]->run(Operation::get, "text");
        for (const auto& word : confirmed) {
            const auto at = text.find(word);
            CHECK_MESSAGE(at != std::string::npos, word << " was confirmed and got lost");
            if (at != std::string::npos) CHECK_MESSAGE(text.find(word, at + 1) == std::string::npos, word << " was executed twice");
        }
        for (const auto& read : reads) CHECK_MESSAGE(text.starts_with(read), "a client read something that never was the truth");
        c.network.run_for(500);
        for (int id = 1; id < 5; ++id) CHECK_MESSAGE(c.nodes[id]->store().snapshot() == c.nodes[0]->store().snapshot(), "nodes 0 and " << id << " have different data");
        total += static_cast<int>(confirmed.size() + reads.size());
    }
    CHECK_MESSAGE(total > 150, "only " << total << " commands were answered in 6 runs");
}
