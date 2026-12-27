// raft_kv: solution
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "sim.hpp"
#include "types.hpp"

class Raft {
public:
    static constexpr sim::Time heartbeat_interval = 50;
    static constexpr sim::Time timeout_min = 150;
    static constexpr sim::Time timeout_max = 300;

    struct Callbacks {
        Send send;
        std::function<void(Index, const std::string& command)> apply;
        std::function<void(const std::string& data)> restore;  // replace the state by this snapshot
    };

    // The nodes have the ids 0 to cluster_size - 1.
    Raft(int id, int cluster_size, Disk& disk, Callbacks callbacks, sim::Random random, sim::Time now)
        : id_(id), cluster_size_(cluster_size), disk_(disk), callbacks_(std::move(callbacks)), random_(random) {
        restart_timeout(now);
        if (disk_.snapshot.index > 0) {
            commit_ = applied_ = disk_.snapshot.index;
            callbacks_.restore(disk_.snapshot.data);
        }
    }

    bool is_leader() const {
        return role_ == Role::leader;
    }
    Term term() const { return disk_.term; }
    // The leader of the current term, if known.
    std::optional<int> leader() const {
        return leader_;
    }

    // Runs every 10 ms.
    void tick(sim::Time now) {
        if (role_ == Role::leader) {
            if (now >= next_heartbeat_) replicate(now);
        } else if (now >= election_at_) {
            start_election(now);
        }
    }

    void receive(int from, const Message& message, sim::Time now) {
        const Term term = std::visit([](const auto& m) { return m.term; }, message);
        if (term > disk_.term) {
            disk_.term = term;
            disk_.voted_for.reset();
            role_ = Role::follower;
            leader_.reset();
        }
        std::visit([&](const auto& m) { handle(from, m, now); }, message);
    }

    // Returns the index at which the command will be applied, if nothing goes wrong.
    std::optional<Index> propose(std::string command, sim::Time now) {
        if (role_ != Role::leader) return std::nullopt;
        disk_.log.push_back({disk_.term, std::move(command)});
        const Index index = last_index();
        replicate(now);
        // Sending for every command is simple. Under load, real systems
        // collect commands for a millisecond and send them together.
        advance_commit();
        return index;
    }

    // `data` is the state after the entry `index`, which must be applied. The
    // log up to there isn't needed any more.
    void compact(Index index, std::string data) {
        if (index <= disk_.snapshot.index || index > applied_) return;
        const Term term = term_at(index);
        drop_until(index);
        disk_.snapshot = {index, term, std::move(data)};
    }

private:
    int id_;
    int cluster_size_;
    Disk& disk_;
    Callbacks callbacks_;
    sim::Random random_;
    enum class Role { follower, candidate, leader };

    Role role_ = Role::follower;
    std::optional<int> leader_;
    std::set<int> votes_;
    sim::Time election_at_ = 0;
    sim::Time next_heartbeat_ = 0;
    Index commit_ = 0;
    Index applied_ = 0;
    std::vector<Index> next_, match_;  // per node, only for a leader

    // ---- the log. Everything that knows about the snapshot is in these four.
    Index last_index() const { return disk_.snapshot.index + disk_.log.size(); }
    const Entry& entry(Index i) const { return disk_.log[i - disk_.snapshot.index - 1]; }
    // Only for snapshot.index <= i <= last_index().
    Term term_at(Index i) const { return i == disk_.snapshot.index ? disk_.snapshot.term : entry(i).term; }
    void drop_until(Index i) {
        const auto count = std::min<Index>(i - disk_.snapshot.index, disk_.log.size());
        disk_.log.erase(disk_.log.begin(), disk_.log.begin() + static_cast<std::ptrdiff_t>(count));
    }

    // ---- elections
    void restart_timeout(sim::Time now) { election_at_ = now + random_.between(timeout_min, timeout_max); }

    void start_election(sim::Time now) {
        ++disk_.term;
        disk_.voted_for = id_;
        role_ = Role::candidate;
        leader_.reset();
        votes_ = {id_};
        restart_timeout(now);
        for (int peer = 0; peer < cluster_size_; ++peer)
            if (peer != id_) callbacks_.send(peer, VoteRequest{disk_.term, last_index(), term_at(last_index())});
        win_if_majority(now);
    }

    void win_if_majority(sim::Time now) {
        if (static_cast<int>(votes_.size()) * 2 <= cluster_size_) return;
        role_ = Role::leader;
        leader_ = id_;
        next_.assign(static_cast<std::size_t>(cluster_size_), last_index() + 1);
        match_.assign(static_cast<std::size_t>(cluster_size_), 0);
        // Entries of earlier terms may be on a majority, but we are not
        // allowed to commit them directly. This one takes them along.
        propose("", now);
    }

    void handle(int from, const VoteRequest& m, sim::Time now) {
        const bool free = !disk_.voted_for || *disk_.voted_for == from;
        const bool new_enough = std::pair(m.last_term, m.last_index) >= std::pair(term_at(last_index()), last_index());
        const bool granted = m.term == disk_.term && free && new_enough;
        if (granted) {
            disk_.voted_for = from;
            restart_timeout(now);
        }
        callbacks_.send(from, VoteReply{disk_.term, granted});
    }

    void handle(int from, const VoteReply& m, sim::Time now) {
        if (m.term != disk_.term || role_ != Role::candidate || !m.granted) return;
        votes_.insert(from);
        win_if_majority(now);
    }

    // ---- replication: the leader's side
    void replicate(sim::Time now) {
        next_heartbeat_ = now + heartbeat_interval;
        for (int peer = 0; peer < cluster_size_; ++peer)
            if (peer != id_) send_missing(peer);
    }

    void send_missing(int peer) {
        const Index next = next_[static_cast<std::size_t>(peer)];
        if (next <= disk_.snapshot.index) {
            // Real snapshots have gigabytes and are sent in pieces.
            callbacks_.send(peer, InstallSnapshot{disk_.term, disk_.snapshot});
            return;
        }
        const Index prev = next - 1;
        const auto offset = static_cast<std::ptrdiff_t>(prev - disk_.snapshot.index);
        callbacks_.send(peer, AppendRequest{disk_.term, prev, term_at(prev), {disk_.log.begin() + offset, disk_.log.end()}, commit_});
    }

    void handle(int from, const AppendReply& m, sim::Time) {
        if (m.term != disk_.term || role_ != Role::leader) return;
        auto &next = next_[static_cast<std::size_t>(from)], &match = match_[static_cast<std::size_t>(from)];
        if (m.ok) {
            match = std::max(match, m.match);
            next = match + 1;
            advance_commit();
        } else {
            // At least one back, or directly to the end of a shorter log.
            // Never behind what is confirmed: this may be an old reply.
            next = std::max(match + 1, std::min(next - 1, m.match + 1));
            send_missing(from);
        }
    }

    void advance_commit() {
        auto have = match_;
        have[static_cast<std::size_t>(id_)] = last_index();
        std::ranges::sort(have, std::greater{});
        const Index index = have[have.size() / 2];
        if (index > commit_ && term_at(index) == disk_.term) {
            commit_ = index;
            apply_committed();
        }
    }

    // ---- replication: the follower's side
    void follow(int leader, sim::Time now) {
        role_ = Role::follower;
        leader_ = leader;
        restart_timeout(now);
    }

    void handle(int from, const AppendRequest& m, sim::Time now) {
        if (m.term < disk_.term) return callbacks_.send(from, AppendReply{disk_.term, false, last_index()});
        follow(from, now);
        // What is in our snapshot was committed, so the leader has the same
        // there. Only what comes after it needs to be compared.
        if (m.prev_index > last_index() || (m.prev_index >= disk_.snapshot.index && term_at(m.prev_index) != m.prev_term))
            return callbacks_.send(from, AppendReply{disk_.term, false, std::min(last_index(), m.prev_index)});
        Index index = m.prev_index;
        for (const auto& e : m.entries) {
            ++index;
            if (index <= disk_.snapshot.index) continue;
            if (index <= last_index()) {
                if (term_at(index) == e.term) continue;
                disk_.log.resize(index - disk_.snapshot.index - 1);
            }
            disk_.log.push_back(e);
        }
        callbacks_.send(from, AppendReply{disk_.term, true, index});
        commit_ = std::max(commit_, std::min(m.commit, index));
        apply_committed();
    }

    void handle(int from, const InstallSnapshot& m, sim::Time now) {
        if (m.term < disk_.term) return callbacks_.send(from, AppendReply{disk_.term, false, last_index()});
        follow(from, now);
        const Index index = m.snapshot.index;
        if (index > commit_) {
            // If our log goes on beyond the snapshot and agrees with it, the rest stays.
            if (index <= last_index() && term_at(index) == m.snapshot.term)
                drop_until(index);
            else
                disk_.log.clear();
            disk_.snapshot = m.snapshot;
            commit_ = applied_ = index;
            callbacks_.restore(m.snapshot.data);
        }
        callbacks_.send(from, AppendReply{disk_.term, true, index});
    }

    void apply_committed() {
        while (applied_ < commit_) {
            const std::string command = entry(++applied_).command;  // a copy: the callback may change the log
            if (!command.empty()) callbacks_.apply(applied_, command);
        }
    }
};

// The state machine. It must be deterministic: no clock, no random numbers.
class Store {
public:
    // Returns the value for get ("" if the key is missing), and "" for all others.
    std::string apply(const Command& command) {
        auto& session = sessions_[command.client];
        // A client waits for one answer before it sends the next command. So
        // an older number can only be a late copy that nobody waits for.
        if (command.sequence <= session.sequence) return command.sequence == session.sequence ? session.result : "";
        session.sequence = command.sequence;
        session.result.clear();
        switch (command.operation) {
            case Operation::get:
                if (auto it = data_.find(command.key); it != data_.end()) session.result = it->second;
                break;
            case Operation::put: data_[command.key] = command.value; break;
            case Operation::append: data_[command.key] += command.value; break;
            case Operation::remove: data_.erase(command.key); break;
        }
        return session.result;
    }

    std::string snapshot() const {
        std::string out;
        put_number(out, data_.size());
        for (const auto& [key, value] : data_) {
            put_text(out, key);
            put_text(out, value);
        }
        // The sessions belong to the state. Without them, a repeated command
        // would run twice on a computer that started from a snapshot, and
        // once on the others.
        for (const auto& [client, session] : sessions_) {
            put_number(out, static_cast<std::uint64_t>(client));
            put_number(out, session.sequence);
            put_text(out, session.result);
        }
        return out;
    }

    void restore(const std::string& snapshot) {
        data_.clear();
        sessions_.clear();
        Reader in(snapshot);
        for (auto n = in.number(); n > 0; --n) {
            auto key = in.text();
            data_[std::move(key)] = in.text();
        }
        while (!in.done()) {
            auto& session = sessions_[static_cast<int>(in.number())];
            session.sequence = in.number();
            session.result = in.text();
        }
    }

private:
    struct Session {
        std::uint64_t sequence = 0;
        std::string result;
    };
    // Ordered maps, so that equal states give equal snapshots.
    std::map<std::string, std::string> data_;
    std::map<int, Session> sessions_;
};

class Server {
public:
    static constexpr std::size_t snapshot_after = 50;
    using Done = std::function<void(const Reply&)>;

    Server(int id, int cluster_size, Disk& disk, Send send, sim::Random random, sim::Time now)
        : disk_(disk),
          raft_(id, cluster_size, disk,
                {std::move(send), [this](Index index, const std::string& command) { apply(index, command); },
                 [this](const std::string& data) { store_.restore(data); }},
                random, now) {}

    void tick(sim::Time now) {
        raft_.tick(now);
        clean_up();
    }

    void receive(int from, const Message& message, sim::Time now) {
        raft_.receive(from, message, now);
        clean_up();
    }

    // `done` is called once, now or later. Never, if this node crashes before.
    void request(const Command& command, Done done, sim::Time now) {
        const auto index = raft_.propose(encode(command), now);
        if (!index) return done({Reply::not_leader, "", raft_.leader()});
        waiting_.insert_or_assign(*index, Waiting{command.client, command.sequence, std::move(done)});
        // A shortcut for reads that etcd uses ("read index"): remember the
        // commit index, ask a majority whether we are still the leader, and
        // read once that index is applied. No log entry, no disk.
    }

    const Raft& raft() const { return raft_; }
    const Store& store() const { return store_; }

private:
    Disk& disk_;
    Store store_;  // before raft_: its constructor may already restore a snapshot
    struct Waiting {
        int client;
        std::uint64_t sequence;
        Done done;
    };
    std::map<Index, Waiting> waiting_;
    std::vector<std::pair<Done, Reply>> answers_;
    Index applied_ = 0;
    Raft raft_;

    void apply(Index index, const std::string& text) {
        const Command command = decode(text);
        const std::string result = store_.apply(command);
        applied_ = index;
        const auto it = waiting_.find(index);
        if (it == waiting_.end()) return;
        const bool same = it->second.client == command.client && it->second.sequence == command.sequence;
        // Raft is still at work here. Answers wait until it's finished, because
        // `done` may well start the next request.
        answers_.emplace_back(std::move(it->second.done), same ? Reply{Reply::ok, result, std::nullopt} : Reply{});
        waiting_.erase(it);
    }

    void clean_up() {
        if (!raft_.is_leader()) {
            // The commands may still be committed by the next leader. The client
            // asks again with the same number, and the session keeps it from
            // being executed twice.
            for (auto& [index, w] : waiting_) answers_.emplace_back(std::move(w.done), Reply{Reply::not_leader, "", raft_.leader()});
            waiting_.clear();
        }
        // Not `log.size() > 50`: entries that aren't applied yet have to stay,
        // and would make us write a snapshot after every single message.
        if (applied_ > disk_.snapshot.index + snapshot_after) raft_.compact(applied_, store_.snapshot());
        for (auto& [done, reply] : std::exchange(answers_, {})) done(reply);
    }
};
