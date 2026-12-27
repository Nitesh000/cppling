#include "raft_election.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace {

std::string text(const Message& m) {
    struct Printer {
        std::string operator()(const VoteRequest& r) const { return "vote? term " + std::to_string(r.term); }
        std::string operator()(const VoteReply& r) const { return std::string(r.granted ? "yes" : "no") + " term " + std::to_string(r.term); }
        std::string operator()(const Heartbeat& h) const { return "heartbeat term " + std::to_string(h.term); }
        std::string operator()(const HeartbeatReply& h) const { return "heard term " + std::to_string(h.term); }
    };
    return std::visit(Printer{}, m);
}

// One node on a table. Everything it sends is collected in `sent`.
struct Desk {
    Disk disk;
    std::vector<std::pair<int, Message>> sent;
    std::unique_ptr<Node> node;
    sim::Time now = 0;

    explicit Desk(int cluster_size = 3, Disk d = {}) : disk(d) { restart(cluster_size); }
    void restart(int cluster_size = 3) {
        node = std::make_unique<Node>(0, cluster_size, disk, [this](int to, const Message& m) { sent.emplace_back(to, m); }, sim::Random(7), now);
    }
    // Returns the messages as "1: yes term 3; 2: ..."
    std::string take() {
        std::string out;
        for (auto& [to, m] : sent) out += (out.empty() ? "" : "; ") + std::to_string(to) + ": " + text(m);
        sent.clear();
        return out;
    }
    std::string tell(int from, const Message& m) {
        sent.clear();
        node->receive(from, m, now);
        return take();
    }
    std::string pass(sim::Time ms) {
        sent.clear();
        for (sim::Time end = now + ms; now < end;) node->tick(now += 10);
        return take();
    }
    void become_candidate() {
        for (int i = 0; i < 40 && node->role() == Role::follower; ++i) pass(10);
        REQUIRE_MESSAGE(node->role() == Role::candidate, "a follower that hears nothing for 400 ms should become a candidate");
    }
};

struct Cluster {
    sim::Network<Message> network;
    int size;
    std::map<int, Disk> disks;
    std::map<int, std::unique_ptr<Node>> nodes;
    std::map<Term, int> leaders;  // every leader ever seen
    int starts = 0;

    Cluster(std::uint64_t seed, int n) : network(seed), size(n) {
        for (int id = 0; id < n; ++id) start(id);
        network.every(10, [this] {
            for (auto& [id, node] : nodes) node->tick(network.now());
            check_safety();
        });
    }
    void start(int id) {
        const sim::Random random(network.random().next() + static_cast<std::uint64_t>(++starts));
        nodes[id] = std::make_unique<Node>(id, size, disks[id], [this, id](int to, const Message& m) { network.send(id, to, m); }, random, network.now());
        network.attach(id, [this, id](int from, const Message& m) { nodes.at(id)->receive(from, m, network.now()); });
    }
    void stop(int id) {
        network.detach(id);
        nodes.erase(id);
    }
    void check_safety() {
        for (auto& [id, node] : nodes) {
            if (node->role() != Role::leader) continue;
            auto [it, is_new] = leaders.emplace(node->term(), id);
            REQUIRE_MESSAGE((is_new || it->second == id), "term " << node->term() << " has two leaders: " << it->second << " and " << id);
        }
    }
    std::vector<int> current_leaders() const {
        std::vector<int> out;
        for (auto& [id, node] : nodes)
            if (node->role() == Role::leader) out.push_back(id);
        return out;
    }
    // The one leader that all these nodes agree on, or -1.
    int agreed_leader(const std::vector<int>& ids) const {
        std::optional<int> leader;
        for (int id : ids) {
            auto opinion = nodes.at(id)->leader();
            if (!opinion || (leader && *leader != *opinion)) return -1;
            leader = opinion;
        }
        return leader && std::ranges::find(ids, *leader) != ids.end() && nodes.at(*leader)->role() == Role::leader ? *leader : -1;
    }
};

}  // namespace

TEST_CASE("a follower that hears nothing asks for votes") {
    Desk d;
    CHECK(d.node->role() == Role::follower);
    CHECK_MESSAGE(d.pass(140) == "", "the shortest timeout is 150 ms");
    d.become_candidate();
    CHECK(d.node->term() == 1);
    CHECK_MESSAGE(d.disk.voted_for == 0, "a candidate votes for itself, and that is on disk");
}

TEST_CASE("the vote request goes to all others with the new term") {
    Desk d;
    CHECK(d.pass(310) == "1: vote? term 1; 2: vote? term 1");
}

TEST_CASE("a majority makes a leader, which sends heartbeats") {
    Desk d(5);
    d.become_candidate();
    CHECK(d.tell(1, VoteReply{1, true}) == "");
    CHECK_MESSAGE(d.tell(1, VoteReply{1, true}) == "", "the same vote arrived twice, that's still 2 of 5");
    CHECK(d.tell(3, VoteReply{1, false}) == "");
    CHECK(d.node->role() == Role::candidate);
    CHECK_MESSAGE(d.tell(2, VoteReply{1, true}) == "1: heartbeat term 1; 2: heartbeat term 1; 3: heartbeat term 1; 4: heartbeat term 1",
                  "3 of 5 votes: it's the leader, and should tell everybody at once");
    CHECK(d.node->role() == Role::leader);
    CHECK(d.node->leader() == 0);
    CHECK(d.tell(4, VoteReply{1, true}) == "");
    d.pass(500);
    CHECK_MESSAGE(d.node->role() == Role::leader, "a leader has no election timeout");
    CHECK(d.node->term() == 1);
    CHECK(d.pass(40) == "");
    CHECK_FALSE_MESSAGE(d.pass(20) == "", "heartbeats should go out every 50 ms");
}

TEST_CASE("a cluster of one elects itself") {
    Desk d(1);
    d.pass(400);
    CHECK(d.node->role() == Role::leader);
}

TEST_CASE("an election without a winner is repeated in a new term") {
    Desk d;
    d.become_candidate();
    d.pass(310);
    CHECK(d.node->role() == Role::candidate);
    CHECK(d.node->term() >= 2);
    CHECK(d.node->term() <= 3);
    const Term old = d.node->term() - 1;
    d.tell(1, VoteReply{old, true});
    CHECK_MESSAGE(d.node->role() == Role::candidate, "this vote was for the term before");
}

TEST_CASE("one vote per term") {
    Desk d;
    CHECK(d.tell(1, VoteRequest{1, {}}) == "1: yes term 1");
    CHECK_MESSAGE(d.tell(2, VoteRequest{1, {}}) == "2: no term 1", "node 1 already has the vote for term 1");
    CHECK_MESSAGE(d.tell(1, VoteRequest{1, {}}) == "1: yes term 1", "the first answer may have got lost");
    CHECK_MESSAGE(d.tell(2, VoteRequest{2, {}}) == "2: yes term 2", "a new term, a new vote");
    CHECK_MESSAGE(d.tell(1, VoteRequest{1, {}}) == "1: no term 2", "term 1 is over");
}

TEST_CASE("a vote survives a crash") {
    Desk d;
    CHECK(d.tell(1, VoteRequest{5, {}}) == "1: yes term 5");
    d.restart();
    CHECK(d.node->term() == 5);
    CHECK_MESSAGE(d.tell(2, VoteRequest{5, {}}) == "2: no term 5", "it voted for node 1 before the crash");
}

TEST_CASE("the vote is on disk before the answer is sent") {
    Disk disk;
    Node node(0, 3, disk, [&](int to, const Message& m) {
        if (auto* reply = std::get_if<VoteReply>(&m); reply && reply->granted) {
            CHECK_MESSAGE(disk.voted_for == to, "it said yes, but a crash right now would make it forget that");
            CHECK(disk.term == reply->term);
        }
    }, sim::Random(1), 0);
    node.receive(1, VoteRequest{3, {}}, 5);
}

TEST_CASE("nobody votes for a candidate with an older log") {
    Disk disk;
    disk.term = 4;
    disk.last_log = {3, 10};
    Desk d(3, disk);
    CHECK_MESSAGE(d.tell(1, VoteRequest{5, {3, 9}}) == "1: no term 5", "its log is shorter");
    CHECK_MESSAGE(d.tell(1, VoteRequest{5, {2, 50}}) == "1: no term 5", "its last entry is from an older term, the length doesn't matter then");
    CHECK_MESSAGE(d.tell(2, VoteRequest{5, {3, 10}}) == "2: yes term 5", "equal is good enough, and saying no before didn't use up the vote");
}

TEST_CASE("heartbeats keep followers quiet") {
    Desk d;
    d.now = 100;
    CHECK(d.tell(2, Heartbeat{3}) == "2: heard term 3");
    CHECK(d.node->term() == 3);
    CHECK(d.node->leader() == 2);
    for (int i = 0; i < 20; ++i) {
        CHECK(d.pass(100) == "");
        d.tell(2, Heartbeat{3});
    }
    CHECK(d.node->role() == Role::follower);
    CHECK_MESSAGE(d.tell(1, Heartbeat{2}) == "1: heard term 3", "a leader from the past must learn that it's over");
    CHECK_MESSAGE(d.node->leader() == 2, "the old leader has no say any more");
}

TEST_CASE("a heartbeat with an old term doesn't stop an election") {
    Desk d;
    d.tell(2, Heartbeat{3});
    for (int i = 0; i < 40; ++i) {
        d.pass(10);
        d.tell(1, Heartbeat{2});
    }
    CHECK_MESSAGE(d.node->term() > 3, "the leader of term 3 has been silent for 400 ms, only an outdated one was heard");
}

TEST_CASE("candidates and leaders give up when they see that they lost") {
    Desk d;
    d.become_candidate();
    CHECK(d.tell(1, Heartbeat{1}) == "1: heard term 1");
    CHECK_MESSAGE(d.node->role() == Role::follower, "somebody else won term 1");
    CHECK(d.node->leader() == 1);

    Desk e;
    e.become_candidate();
    e.tell(1, VoteReply{1, true});
    REQUIRE(e.node->role() == Role::leader);
    e.tell(2, HeartbeatReply{9});
    CHECK_MESSAGE(e.node->role() == Role::follower, "node 2 is already in term 9");
    CHECK(e.node->term() == 9);
    CHECK_FALSE(e.node->leader().has_value());
    CHECK_FALSE(e.disk.voted_for.has_value());
}

TEST_CASE("a healthy cluster elects one leader and keeps it") {
    for (std::uint64_t seed = 1; seed <= 10; ++seed) {
        CAPTURE(seed);
        Cluster c(seed, 5);
        c.network.run_for(2000);
        const int leader = c.agreed_leader({0, 1, 2, 3, 4});
        CHECK_MESSAGE(leader != -1, "after 2 seconds all five should follow the same leader");
        const auto terms = c.leaders.size();
        c.network.run_for(10'000);
        CHECK_MESSAGE(c.leaders.size() == terms, "nothing was wrong with the leader, so why a new one?");
        CHECK(c.agreed_leader({0, 1, 2, 3, 4}) == leader);
    }
}

TEST_CASE("if the leader crashes, the others elect a new one") {
    Cluster c(11, 5);
    c.network.run_for(2000);
    const int first = c.agreed_leader({0, 1, 2, 3, 4});
    REQUIRE(first != -1);
    c.stop(first);
    c.network.run_for(2000);
    std::vector<int> rest;
    for (int i = 0; i < 5; ++i)
        if (i != first) rest.push_back(i);
    CHECK(c.agreed_leader(rest) != -1);
    c.start(first);
    c.network.run_for(1000);
    CHECK_MESSAGE(c.agreed_leader({0, 1, 2, 3, 4}) != first, "the old leader comes back as a follower");
}

TEST_CASE("without a majority there is no new leader") {
    Cluster c(12, 5);
    c.network.run_for(2000);
    const int first = c.agreed_leader({0, 1, 2, 3, 4});
    REQUIRE(first != -1);
    c.stop(first);
    c.stop((first + 1) % 5);
    c.stop((first + 2) % 5);
    c.network.run_for(5000);
    CHECK_MESSAGE(c.current_leaders().empty(), "only 2 of 5 are left");
    c.start(first);
    c.network.run_for(3000);
    CHECK_MESSAGE(c.current_leaders().size() == 1, "now 3 of 5 are there again");
}

TEST_CASE("chaos: a term never has two leaders, whatever breaks") {
    for (std::uint64_t seed = 100; seed < 125; ++seed) {
        CAPTURE(seed);
        Cluster c(seed, 5);
        c.network.loss = 0.1;
        c.network.duplicates = 0.1;
        c.network.max_delay = 60;
        auto& random = c.network.random();
        for (int round = 0; round < 40; ++round) {
            const int id = static_cast<int>(random.between(0, 4));
            if (random.chance(0.3)) c.nodes.contains(id) ? c.stop(id) : c.start(id);
            if (random.chance(0.2)) {
                std::vector<std::set<int>> groups(2);
                for (int i = 0; i < 5; ++i) groups[random.chance(0.5)].insert(i);
                c.network.partition(groups);
            }
            if (random.chance(0.2)) c.network.heal();
            c.network.run_for(random.between(1, 400));
        }
        c.network.loss = 0;
        c.network.max_delay = 10;
        c.network.heal();
        for (int id = 0; id < 5; ++id)
            if (!c.nodes.contains(id)) c.start(id);
        c.network.run_for(3000);
        CHECK_MESSAGE(c.agreed_leader({0, 1, 2, 3, 4}) != -1, "everything works again for 3 seconds, so there should be one leader");
    }
}
