// two_phase_commit: All or nothing, on several computers
//
// Bank A takes 100 from Ada, bank B gives 100 to Grace. Either both happen or
// neither. But messages get lost and computers crash at any moment. TWO-PHASE
// COMMIT solves this with a COORDINATOR that asks first and decides then:
//
//     coordinator               bank A           bank B
//       | -- prepare: -100 -----> |                |    phase 1: can you?
//       | -- prepare: +100 --------------------->  |
//       | <---------------- yes - | <------- yes - |
//       |  (writes "commit" to its disk)           |
//       | -- commit ------------> | -------------> |    phase 2: do it!
//       | <---------------- ack - | <------- ack - |
//
// A bank that says "yes" makes a promise: it can do this later, whatever
// happens. So it reserves the money and writes that to disk BEFORE it answers.
// From then on it must wait for the decision. It may not give up on its own,
// because the other bank might already have committed. This waiting is the
// weakness of the protocol: with a dead coordinator the money stays reserved.
// Databases use it (PREPARE TRANSACTION in PostgreSQL, Spanner between
// groups), but make the coordinator itself replicated.
//
// YOUR TASK: write Bank and Coordinator. What is in the two `...Disk` structs
// survives a crash. All other members are lost. Messages can be lost, late,
// or arrive twice.
//
//   Bank::receive
//     Prepare   Vote yes if the free money is enough, else no. Free is the
//               balance minus everything reserved for transactions that wait
//               for a decision. Money that will arrive isn't free yet. If the
//               yes is already on disk, just repeat it. If the decision was
//               already made, ignore the message: it's an old copy.
//     Decision  Carry it out, once. Always answer with Ack, also to a copy.
//   Coordinator
//     begin     Note the transaction on disk and ask all banks.
//     receive   One "no" means abort. If all said yes: commit. Write the
//               decision to disk BEFORE you tell anybody.
//     tick      Runs every 50 ms. Ask again who hasn't voted, tell the decision
//               again to who hasn't sent an Ack. Abort if the votes aren't
//               complete `vote_timeout` ms after begin.
//     After a restart, a new Coordinator gets the old disk. It aborts
//     what was undecided, and goes on telling what was decided.
//
// Check it:  ./cppling check two_phase_commit
// Stuck?     ./cppling hint two_phase_commit
#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <utility>
#include <variant>

#include "sim.hpp"

struct Prepare {
    int tx;
    std::int64_t amount;  // what the balance changes by, may be negative
};
struct Vote {
    int tx;
    bool yes;
};
struct Decision {
    int tx;
    bool commit;
};
struct Ack {
    int tx;
};
using Message = std::variant<Prepare, Vote, Decision, Ack>;
using Send = std::function<void(int to, const Message&)>;

struct BankDisk {
    std::int64_t balance = 0;
    std::map<int, std::int64_t> prepared;  // tx -> amount: we said yes and wait
    std::map<int, bool> decided;           // tx -> was it committed?
};

struct Transaction {
    std::map<int, std::int64_t> amounts;  // bank -> amount
    std::optional<bool> commit;           // empty: not decided yet
};
struct CoordinatorDisk {
    std::map<int, Transaction> transactions;
};

class Bank {
public:
    Bank(BankDisk& disk, Send send) : disk_(disk), send_(std::move(send)) {}

    void receive(int from, const Message& message) {
        // TODO: std::get_if<Prepare>(&message) is a pointer, or nullptr if it's something else
    }

private:
    BankDisk& disk_;
    Send send_;
};

class Coordinator {
public:
    static constexpr sim::Time vote_timeout = 500;

    Coordinator(CoordinatorDisk& disk, Send send) : disk_(disk), send_(std::move(send)) {
        // TODO: what do you do with transactions from before the restart?
    }

    void begin(int id, std::map<int, std::int64_t> amounts, sim::Time now) {
        // TODO
    }

    void receive(int from, const Message& message) {
        // TODO
    }

    void tick(sim::Time now) {
        // TODO
    }

    // true: committed, false: aborted, nothing: not decided yet
    std::optional<bool> outcome(int id) const { return disk_.transactions.at(id).commit; }

private:
    CoordinatorDisk& disk_;
    Send send_;
};
