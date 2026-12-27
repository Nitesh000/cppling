#include "two_phase_commit.hpp"

#include <doctest/doctest.h>

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace {

constexpr int coordinator_id = 0;

std::string text(const Message& m) {
    if (auto* p = std::get_if<Prepare>(&m)) return "prepare " + std::to_string(p->tx);
    if (auto* v = std::get_if<Vote>(&m)) return (v->yes ? "yes " : "no ") + std::to_string(v->tx);
    if (auto* d = std::get_if<Decision>(&m)) return (d->commit ? "commit " : "abort ") + std::to_string(d->tx);
    return "ack " + std::to_string(std::get<Ack>(m).tx);
}

// One bank on a table, without a network.
struct Desk {
    BankDisk disk;
    std::string answers;
    Bank bank{disk, [this](int, const Message& m) { answers += text(m) + ";"; }};

    explicit Desk(std::int64_t balance) { disk.balance = balance; }
    std::string tell(const Message& m) {
        answers.clear();
        bank.receive(coordinator_id, m);
        return answers;
    }
};

struct World {
    sim::Network<Message> network;
    CoordinatorDisk coordinator_disk;
    std::unique_ptr<Coordinator> coordinator;
    std::map<int, BankDisk> disks;
    std::map<int, std::unique_ptr<Bank>> banks;

    World(std::uint64_t seed, int bank_count, std::int64_t balance) : network(seed) {
        for (int id = 1; id <= bank_count; ++id) {
            disks[id].balance = balance;
            start_bank(id);
        }
        start_coordinator();
        network.every(50, [this] {
            if (coordinator) coordinator->tick(network.now());
        });
    }
    void start_bank(int id) {
        banks[id] = std::make_unique<Bank>(disks[id], [this, id](int to, const Message& m) { network.send(id, to, m); });
        network.attach(id, [this, id](int from, const Message& m) { banks.at(id)->receive(from, m); });
    }
    void stop_bank(int id) {
        network.detach(id);
        banks.erase(id);
    }
    void start_coordinator() {
        coordinator = std::make_unique<Coordinator>(coordinator_disk, [this](int to, const Message& m) { network.send(coordinator_id, to, m); });
        network.attach(coordinator_id, [this](int from, const Message& m) { coordinator->receive(from, m); });
    }
    void stop_coordinator() {
        network.detach(coordinator_id);
        coordinator.reset();
    }
    void begin(int tx, std::map<int, std::int64_t> amounts) { coordinator->begin(tx, std::move(amounts), network.now()); }
    std::string outcome(int tx) const {
        if (!coordinator || !coordinator_disk.transactions.contains(tx)) return "unknown";
        auto result = coordinator->outcome(tx);
        return !result ? "undecided" : *result ? "committed" : "aborted";
    }
};

}  // namespace

TEST_CASE("a bank votes yes only if it has the money") {
    Desk d(100);
    CHECK(d.tell(Prepare{1, -101}) == "no 1;");
    CHECK_FALSE_MESSAGE(d.disk.prepared.contains(1), "a no isn't a promise, so nothing should be reserved");
    CHECK(d.tell(Prepare{2, -100}) == "yes 2;");
    CHECK_MESSAGE(d.disk.prepared.contains(2), "a yes must be on the disk");
    CHECK_MESSAGE(d.disk.balance == 100, "nothing is decided yet");
    CHECK(d.tell(Prepare{3, 5}) == "yes 3;");
}

TEST_CASE("a bank doesn't promise the same money twice") {
    Desk d(100);
    CHECK(d.tell(Prepare{1, -70}) == "yes 1;");
    CHECK_MESSAGE(d.tell(Prepare{2, -70}) == "no 2;", "70 of the 100 are reserved for transaction 1");
    CHECK(d.tell(Prepare{3, 500}) == "yes 3;");
    CHECK_MESSAGE(d.tell(Prepare{4, -70}) == "no 4;", "the 500 haven't arrived, that transaction can still be aborted");
    CHECK(d.tell(Decision{1, false}) == "ack 1;");
    CHECK_MESSAGE(d.tell(Prepare{5, -70}) == "yes 5;", "transaction 1 was aborted, its money is free again");
}

TEST_CASE("a bank carries out a decision once") {
    Desk d(100);
    d.tell(Prepare{1, -30});
    CHECK(d.tell(Decision{1, true}) == "ack 1;");
    CHECK(d.disk.balance == 70);
    CHECK_MESSAGE(d.tell(Decision{1, true}) == "ack 1;", "the first ack may have got lost, so a copy needs an answer too");
    CHECK_MESSAGE(d.disk.balance == 70, "the same decision arrived twice");
    CHECK(d.disk.prepared.empty());
}

TEST_CASE("a bank recognises old copies of a question") {
    Desk d(100);
    CHECK(d.tell(Prepare{1, -30}) == "yes 1;");
    CHECK_MESSAGE(d.tell(Prepare{1, -30}) == "yes 1;", "the first answer may have got lost");
    CHECK_MESSAGE(d.tell(Prepare{2, -70}) == "yes 2;", "transaction 1 should be reserved only once");
    d.tell(Decision{1, true});
    d.tell(Prepare{1, -30});
    CHECK_FALSE_MESSAGE(d.disk.prepared.contains(1), "transaction 1 is over, nobody will ever decide it again");
    d.tell(Decision{3, false});  // it overtook its Prepare
    d.tell(Prepare{3, -1});
    CHECK_FALSE_MESSAGE(d.disk.prepared.contains(3), "transaction 3 was already aborted when the question arrived");
}

TEST_CASE("a promise survives a crash of the bank") {
    BankDisk disk{.balance = 100, .prepared = {}, .decided = {}};
    Send ignore = [](int, const Message&) {};
    Bank(disk, ignore).receive(coordinator_id, Prepare{1, -100});
    Bank(disk, ignore).receive(coordinator_id, Decision{1, true});
    CHECK(disk.balance == 0);
}

TEST_CASE("promises and decisions are on disk before anybody hears of them") {
    BankDisk bank_disk{.balance = 10, .prepared = {}, .decided = {}};
    Bank bank(bank_disk, [&](int, const Message& m) {
        if (auto* vote = std::get_if<Vote>(&m); vote && vote->yes)
            CHECK_MESSAGE(bank_disk.prepared.contains(vote->tx), "the bank said yes, but a crash right now would make it forget that");
        if (auto* ack = std::get_if<Ack>(&m)) CHECK_MESSAGE(bank_disk.decided.contains(ack->tx), "after this ack nobody tells the bank again");
    });
    bank.receive(coordinator_id, Prepare{1, -1});
    bank.receive(coordinator_id, Decision{1, true});

    CoordinatorDisk disk;
    int decisions = 0;
    Coordinator coordinator(disk, [&](int, const Message& m) {
        CHECK_MESSAGE(disk.transactions.contains(1), "a question was sent, but the transaction isn't on disk");
        if (std::holds_alternative<Decision>(m)) {
            ++decisions;
            CHECK_MESSAGE(disk.transactions[1].commit.has_value(), "a decision was sent before it was on disk");
        }
    });
    coordinator.begin(1, {{1, -1}, {2, 1}}, 0);
    coordinator.receive(1, Vote{1, true});
    coordinator.receive(1, Vote{1, true});
    CHECK_MESSAGE(decisions == 0, "bank 1 voted twice, but bank 2 hasn't voted yet");
    coordinator.receive(2, Vote{1, true});
    CHECK_MESSAGE(decisions == 2, "all votes are there, both banks should hear the decision at once");
    coordinator.receive(2, Vote{1, false});
    CHECK_MESSAGE(coordinator.outcome(1) == true, "a decision is final");
}

TEST_CASE("a transfer between two banks") {
    World w(1, 2, 100);
    w.begin(1, {{1, -60}, {2, 60}});
    w.network.run_for(1000);
    CHECK(w.outcome(1) == "committed");
    CHECK(w.disks[1].balance == 40);
    CHECK(w.disks[2].balance == 160);
    w.begin(2, {{1, -60}, {2, 60}});
    w.network.run_for(1000);
    CHECK_MESSAGE(w.outcome(2) == "aborted", "bank 1 has only 40 left");
    CHECK(w.disks[1].balance == 40);
    CHECK(w.disks[2].balance == 160);
    CHECK(w.disks[2].prepared.empty());
    const int before = w.network.sent();
    w.network.run_for(5000);
    CHECK_MESSAGE(w.network.sent() == before, "everybody has answered, there's nothing left to say");
}

TEST_CASE("a bank that doesn't answer leads to an abort, and hears of it later") {
    World w(2, 2, 100);
    w.stop_bank(2);
    w.begin(1, {{1, -60}, {2, 60}});
    w.network.run_for(300);
    CHECK(w.outcome(1) == "undecided");
    CHECK(w.disks[1].prepared.contains(1));
    w.network.run_for(700);
    CHECK(w.outcome(1) == "aborted");
    CHECK_MESSAGE(w.disks[1].prepared.empty(), "bank 1 should get its money back");
    w.start_bank(2);
    w.network.run_for(200);
    CHECK_MESSAGE(w.disks[2].decided.contains(1), "bank 2 is back and should be told");
}

TEST_CASE("without its coordinator, a bank keeps its promise and waits") {
    World w(3, 2, 100);
    w.network.min_delay = w.network.max_delay = 10;
    w.begin(1, {{1, -60}, {2, 60}});
    w.network.run_for(15);  // both said yes, the answers are on their way
    w.stop_coordinator();
    w.network.run_for(60'000);
    CHECK_MESSAGE(w.disks[1].prepared.contains(1), "bank 1 said yes. It can't know what the others were told, so it has to wait");
    w.start_coordinator();
    w.network.run_for(1000);
    CHECK_MESSAGE(w.outcome(1) == "aborted", "nothing was decided before the crash");
    CHECK(w.disks[1].prepared.empty());
    CHECK(w.disks[1].balance == 100);
}

TEST_CASE("a decision survives the crash of the coordinator") {
    World w(4, 2, 100);
    w.network.min_delay = w.network.max_delay = 10;
    w.begin(1, {{1, -60}, {2, 60}});
    w.network.run_for(20);  // decided, but the decision is still on its way
    CHECK(w.outcome(1) == "committed");
    w.network.partition({});  // and gets lost
    w.network.run_for(20);
    w.stop_coordinator();
    w.network.heal();
    w.start_coordinator();
    w.network.run_for(500);
    CHECK(w.outcome(1) == "committed");
    CHECK(w.disks[1].balance == 40);
    CHECK(w.disks[2].balance == 160);
}

TEST_CASE("chaos: lost messages, copies and crashes never create or destroy money") {
    int committed = 0;
    for (std::uint64_t seed = 1; seed <= 30; ++seed) {
        CAPTURE(seed);
        World w(seed, 4, 100);
        w.network.loss = 0.15;
        w.network.duplicates = 0.15;
        w.network.max_delay = 80;
        auto& random = w.network.random();
        int tx = 0;
        for (int round = 0; round < 40; ++round) {
            const int from = static_cast<int>(random.between(1, 4));
            const int to = static_cast<int>(random.between(1, 4));
            const auto amount = random.between(1, 80);
            if (from != to && w.coordinator) w.begin(++tx, {{from, -amount}, {to, amount}});
            if (random.chance(0.1)) w.coordinator ? w.stop_coordinator() : w.start_coordinator();
            const int bank = static_cast<int>(random.between(1, 4));
            if (random.chance(0.1)) w.banks.contains(bank) ? w.stop_bank(bank) : w.start_bank(bank);
            w.network.run_for(random.between(1, 200));
        }
        if (!w.coordinator) w.start_coordinator();
        for (int id = 1; id <= 4; ++id)
            if (!w.banks.contains(id)) w.start_bank(id);
        w.network.run_for(10'000);

        std::int64_t total = 0;
        for (auto& [id, disk] : w.disks) {
            CAPTURE(id);
            total += disk.balance;
            CHECK(disk.balance >= 0);
            CHECK_MESSAGE(disk.prepared.empty(), "everything works again, so nothing should still wait for a decision");
        }
        CHECK_MESSAGE(total == 400, "there were 400 in all banks together at the start");
        for (auto& [id, t] : w.coordinator_disk.transactions) {
            committed += t.commit.value_or(false);
            for (auto& [bank, amount] : t.amounts)
                CHECK_MESSAGE(w.disks[bank].decided[id] == t.commit.value_or(false), "transaction " << id << ": bank " << bank << " disagrees with the coordinator");
        }
    }
    CHECK_MESSAGE(committed > 50, "hardly any transaction worked: " << committed << " in 30 runs");
}
