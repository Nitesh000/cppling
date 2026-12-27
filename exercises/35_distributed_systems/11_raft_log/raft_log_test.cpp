#include "raft_log.hpp"

#include <doctest/doctest.h>

#include <random>
#include <string>
#include <vector>

namespace {

using Log = std::vector<Entry>;

// "1a 1b 3c" is a log with terms 1, 1, 3 and the commands a, b, c.
Log log(const std::string& text) {
    Log out;
    for (std::size_t i = 0; i + 1 < text.size(); i += 3) out.push_back({static_cast<Term>(text[i] - '0'), std::string(1, text[i + 1])});
    return out;
}

std::string text(const Log& log) {
    std::string out;
    for (const auto& e : log) out += (out.empty() ? "" : " ") + std::to_string(e.term) + e.command;
    return out;
}

// Sends requests to one follower until it has the whole log.
int synchronise(Leader& leader, std::size_t number, Follower& follower) {
    for (int round = 1; round <= 50; ++round) {
        const auto reply = follower.receive(leader.request_for(number));
        leader.receive(number, reply);
        if (reply.ok) return round;
    }
    return -1;
}

}  // namespace

TEST_CASE("a follower appends entries that fit") {
    Follower f;
    const auto reply = f.receive({1, 0, 0, log("1a 1b"), 0});
    CHECK(reply.ok);
    CHECK(reply.term == 1);
    CHECK(reply.match == 2);
    CHECK(text(f.log()) == "1a 1b");
    CHECK(f.receive({1, 2, 1, log("1c"), 0}).match == 3);
    CHECK(text(f.log()) == "1a 1b 1c");
}

TEST_CASE("a follower refuses a leader from the past") {
    Follower f(3, log("1a"));
    const auto reply = f.receive({2, 1, 1, log("2b"), 1});
    CHECK_FALSE(reply.ok);
    CHECK_MESSAGE(reply.term == 3, "the old leader learns from the reply that its time is over");
    CHECK(text(f.log()) == "1a");
    CHECK(f.commit_index() == 0);
}

TEST_CASE("a follower refuses entries that don't connect to its log") {
    Follower f(1, log("1a"));
    CHECK_FALSE_MESSAGE(f.receive({2, 2, 1, log("2c"), 0}).ok, "entry 2 is missing, this would leave a gap");
    CHECK(f.term() == 2);
    CHECK_FALSE_MESSAGE(f.receive({2, 1, 2, log("2c"), 1}).ok, "entry 1 has term 1 here, not 2");
    CHECK(text(f.log()) == "1a");
    CHECK_MESSAGE(f.commit_index() == 0, "a refused request confirms nothing");
}

TEST_CASE("a follower replaces entries that contradict the leader") {
    Follower f(2, log("1a 1b 2x 2y 2z"));
    const auto reply = f.receive({3, 2, 1, log("3c"), 0});
    CHECK(reply.ok);
    CHECK(reply.match == 3);
    CHECK(text(f.log()) == "1a 1b 3c");
}

TEST_CASE("a late copy of an old request doesn't shorten the log") {
    Follower f;
    f.receive({1, 0, 0, log("1a"), 0});
    f.receive({1, 1, 1, log("1b 1c"), 0});
    const auto reply = f.receive({1, 0, 0, log("1a"), 0});
    CHECK(reply.ok);
    CHECK_MESSAGE(reply.match == 1, "this request only confirms entry 1");
    CHECK_MESSAGE(text(f.log()) == "1a 1b 1c", "the leader already counts on b and c being here");
    f.receive({1, 1, 1, {}, 0});
    CHECK_MESSAGE(text(f.log()) == "1a 1b 1c", "a heartbeat has no entries, so it contradicts nothing");
}

TEST_CASE("a follower commits only what the leader has confirmed") {
    Follower f(1, log("1a 1b 1x"));
    f.receive({2, 2, 1, {}, 3});
    CHECK_MESSAGE(f.commit_index() == 2, "the leader has committed 3 entries, but this request only shows that 1 and 2 are equal. 1x may be wrong");
    f.receive({2, 2, 1, log("2c 2d"), 3});
    CHECK(f.commit_index() == 3);
    f.receive({2, 4, 2, {}, 1});
    CHECK_MESSAGE(f.commit_index() == 3, "a commit index never goes back");
}

TEST_CASE("a leader sends what a follower misses") {
    Leader leader(3, log("1a 1b"), 2);
    auto r = leader.request_for(0);
    CHECK(r.term == 3);
    CHECK(r.prev_index == 2);
    CHECK(r.prev_term == 1);
    CHECK_MESSAGE(r.entries.empty(), "a new leader first assumes that everybody has its log");
    CHECK(leader.propose("c") == 3);
    r = leader.request_for(0);
    CHECK(r.prev_index == 2);
    CHECK(text(r.entries) == "3c");
    Leader fresh(1, {}, 2);
    CHECK(fresh.propose("a") == 1);
    r = fresh.request_for(1);
    CHECK(r.prev_index == 0);
    CHECK(r.prev_term == 0);
    CHECK(text(r.entries) == "1a");
}

TEST_CASE("a leader steps back until the logs meet") {
    Leader leader(4, log("1a 1b 1c 3d"), 2);
    leader.propose("e");
    Follower f(2, log("1a 2x 2y"));
    CHECK_MESSAGE(synchronise(leader, 0, f) == 4, "prev is entry 4, then 3, then 2, then 1, which fits");
    CHECK(text(f.log()) == "1a 1b 1c 3d 4e");
    leader.receive(0, {4, false, 0});
    CHECK_MESSAGE(leader.request_for(0).prev_index == 5, "a late refusal. This follower has already confirmed 5 entries");
    leader.receive(1, {4, false, 0});
    for (int i = 0; i < 20; ++i) leader.receive(1, {4, false, 0});
    CHECK_MESSAGE(leader.request_for(1).prev_index == 0, "there's nothing before the first entry");
}

TEST_CASE("an entry is committed when a majority has it") {
    Leader leader(1, {}, 4);
    leader.propose("a");
    leader.propose("b");
    leader.receive(0, {1, true, 2});
    CHECK_MESSAGE(leader.commit_index() == 0, "2 of 5 have it, the leader included");
    leader.receive(0, {1, true, 2});
    CHECK_MESSAGE(leader.commit_index() == 0, "the same follower again");
    leader.receive(1, {1, true, 1});
    CHECK_MESSAGE(leader.commit_index() == 1, "3 of 5 have a, only 2 have b");
    leader.receive(2, {1, true, 2});
    CHECK(leader.commit_index() == 2);
    leader.receive(2, {1, true, 1});
    CHECK_MESSAGE(leader.request_for(2).prev_index == 2, "an old reply came late, but follower 2 still has both");
}

TEST_CASE("a cluster of one commits at once") {
    Leader leader(1, {}, 0);
    leader.propose("a");
    CHECK(leader.commit_index() == 1);
}

TEST_CASE("a leader doesn't count copies of entries from older terms") {
    Leader leader(4, log("1a 2b"), 4);
    for (std::size_t f = 0; f < 3; ++f) leader.receive(f, {4, true, 2});
    CHECK_MESSAGE(leader.commit_index() == 0, "b is on 4 of 5, but it's from term 2. A leader of term 3 could still replace it");
    leader.propose("c");
    leader.receive(0, {4, true, 3});
    leader.receive(1, {4, true, 3});
    CHECK_MESSAGE(leader.commit_index() == 3, "c is from term 4, and with it all entries before it are safe");
}

TEST_CASE("a leader that hears of a newer term steps down") {
    Leader leader(2, log("1a"), 2);
    leader.propose("b");
    CHECK_FALSE(leader.stepped_down());
    leader.receive(0, {5, false, 0});
    CHECK(leader.stepped_down());
    leader.receive(1, {2, true, 2});
    CHECK_MESSAGE(leader.commit_index() == 0, "it isn't the leader any more, so it can't commit anything");
}

TEST_CASE("chaos: many leaders come and go, and nothing committed is ever lost") {
    for (std::uint32_t seed = 1; seed <= 40; ++seed) {
        CAPTURE(seed);
        std::mt19937 random(seed);
        std::vector<Follower> nodes(5);
        Log committed;  // the truth: what any leader has ever committed
        for (Term term = 1; term <= 25; ++term) {
            // An election: a majority votes, and the best log among them wins.
            std::vector<std::size_t> voters{0, 1, 2, 3, 4};
            for (std::size_t i = 4; i > 0; --i) std::swap(voters[i], voters[random() % (i + 1)]);
            voters.resize(3);
            auto position = [&](std::size_t n) { return std::pair(nodes[n].log().empty() ? 0 : nodes[n].log().back().term, nodes[n].log().size()); };
            std::size_t boss = voters[0];
            for (auto v : voters)
                if (position(v) > position(boss)) boss = v;
            for (auto v : voters) nodes[v] = Follower(term, nodes[v].log());  // a restart: the commit index is lost
            Leader leader(term, nodes[boss].log(), 4);
            std::vector<std::pair<std::size_t, AppendRequest>> old;
            for (int step = 0; step < 25; ++step) {
                if (random() % 4 == 0) leader.propose(std::string(1, static_cast<char>('a' + random() % 26)));
                nodes[boss] = Follower(term, leader.log());
                const std::size_t follower = random() % 4;
                const std::size_t node = follower < boss ? follower : follower + 1;
                AppendRequest request = leader.request_for(follower);
                old.emplace_back(follower, request);
                if (random() % 4 == 0) continue;  // lost
                if (random() % 4 == 0) {          // an older one comes instead
                    const auto& copy = old[random() % old.size()];
                    if (copy.first == follower) request = copy.second;
                }
                const auto reply = nodes[node].receive(request);
                if (random() % 4 != 0) leader.receive(follower, reply);
                if (leader.stepped_down()) break;
                const auto n = leader.commit_index();
                REQUIRE(n <= leader.log().size());
                for (std::size_t i = 0; i < std::min(n, committed.size()); ++i)
                    REQUIRE_MESSAGE(leader.log()[i] == committed[i], "term " << term << ": entry " << i + 1 << " was committed and is now something else");
                if (n > committed.size()) committed = Log(leader.log().begin(), leader.log().begin() + static_cast<std::ptrdiff_t>(n));
                for (const auto& f : nodes) {
                    REQUIRE_MESSAGE(f.commit_index() <= committed.size(), "a follower committed something that no leader committed");
                    for (std::size_t i = 0; i < f.commit_index(); ++i)
                        REQUIRE_MESSAGE(f.log()[i] == committed[i], "a follower committed a wrong entry");
                }
            }
        }
        CHECK_MESSAGE(committed.size() > 5, "hardly anything was committed");
    }
}
