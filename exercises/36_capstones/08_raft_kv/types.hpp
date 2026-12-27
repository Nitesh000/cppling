// Messages, the disk, and commands of the replicated store. You don't edit this file.
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

using Term = std::uint64_t;
using Index = std::uint64_t;  // log entries are numbered from 1; 0 means "before the first"

struct Entry {
    Term term = 0;
    std::string command;  // empty: does nothing, see the task
    bool operator==(const Entry&) const = default;
};

// The state after all entries up to `index`. It replaces these entries.
struct Snapshot {
    Index index = 0;  // 0: there is none yet
    Term term = 0;    // of the entry `index`
    std::string data;
};

// Survives a crash. Changing it counts as written.
struct Disk {
    Term term = 0;
    std::optional<int> voted_for;
    Snapshot snapshot;
    std::vector<Entry> log;  // log[0] is the entry snapshot.index + 1
};

struct VoteRequest {
    Term term;
    Index last_index;
    Term last_term;
};
struct VoteReply {
    Term term;
    bool granted;
};
struct AppendRequest {
    Term term;
    Index prev_index;
    Term prev_term;
    std::vector<Entry> entries;  // may be empty: a heartbeat
    Index commit;
};
struct AppendReply {
    Term term;
    bool ok;
    Index match;  // ok: up to here the logs are equal. Refused: the last index that the follower has
};
struct InstallSnapshot {  // is answered with an AppendReply
    Term term;
    Snapshot snapshot;
};
using Message = std::variant<VoteRequest, VoteReply, AppendRequest, AppendReply, InstallSnapshot>;
using Send = std::function<void(int to, const Message&)>;

// ---------------------------------------------------------------- the store

enum class Operation { get, put, append, remove };

struct Command {
    int client = 0;
    std::uint64_t sequence = 0;  // 1, 2, 3... per client. A repeated request has the same number
    Operation operation = Operation::get;
    std::string key;
    std::string value;
};

struct Reply {
    enum Status { ok, not_leader } status = not_leader;
    std::string value;          // for get
    std::optional<int> leader;  // for not_leader: whom to ask instead, if known
};

// Texts and numbers with their length in front: "3:abc" and "12;".
inline void put_text(std::string& out, std::string_view text) {
    out += std::to_string(text.size()) + ":";
    out += text;
}
inline void put_number(std::string& out, std::uint64_t n) { out += std::to_string(n) + ";"; }

// Reads them back, in the same order.
class Reader {
public:
    explicit Reader(std::string_view data) : data_(data) {}
    bool done() const { return data_.empty(); }
    std::uint64_t number() { return until(';'); }
    std::string text() {
        const auto size = until(':');
        std::string out(data_.substr(0, size));
        data_.remove_prefix(out.size());
        return out;
    }

private:
    std::string_view data_;
    std::uint64_t until(char stop) {
        const auto end = data_.find(stop);
        if (end == std::string_view::npos) throw std::runtime_error("bad data");
        const auto n = std::stoull(std::string(data_.substr(0, end)));
        data_.remove_prefix(end + 1);
        return n;
    }
};

inline std::string encode(const Command& c) {
    std::string out;
    put_number(out, static_cast<std::uint64_t>(c.client));
    put_number(out, c.sequence);
    put_number(out, static_cast<std::uint64_t>(c.operation));
    put_text(out, c.key);
    put_text(out, c.value);
    return out;
}
inline Command decode(std::string_view data) {
    Reader in(data);
    Command c;
    c.client = static_cast<int>(in.number());
    c.sequence = in.number();
    c.operation = static_cast<Operation>(in.number());
    c.key = in.text();
    c.value = in.text();
    return c;
}
