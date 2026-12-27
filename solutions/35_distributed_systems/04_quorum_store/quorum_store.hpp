// quorum_store: solution
#pragma once

#include <cstddef>
#include <expected>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "replica.hpp"

enum class ReadError { not_found, no_quorum };

class QuorumStore {
public:
    QuorumStore(std::vector<Replica>& replicas, std::size_t write_quorum, std::size_t read_quorum)
        : replicas_(replicas), w_(write_quorum), r_(read_quorum) {
        const std::size_t n = replicas.size();
        if (r_ + w_ <= n || 2 * w_ <= n || r_ > n || w_ > n) throw std::invalid_argument("these quorums don't overlap");
    }

    bool put(const std::string& key, std::string value) {
        return write(key, std::move(value));
    }

    bool erase(const std::string& key) {
        return write(key, std::nullopt);
    }

    std::expected<std::string, ReadError> get(const std::string& key) {
        const auto answers = ask(key);
        if (answers.size() < r_) return std::unexpected(ReadError::no_quorum);
        const Versioned newest = newest_of(answers);
        for (const auto& [replica, entry] : answers)
            if (entry.version < newest.version) replica->write(key, newest);
        // Reads can also be repaired in the background, after answering the
        // client. Doing it before has a benefit: once this read has returned
        // the new value, no later read can return the old one.
        if (!newest.value) return std::unexpected(ReadError::not_found);
        return *newest.value;
    }

private:
    std::vector<Replica>& replicas_;
    std::size_t w_;
    std::size_t r_;

    struct Answer {
        Replica* replica;
        Versioned entry;
    };

    std::vector<Answer> ask(const std::string& key) {
        std::vector<Answer> answers;
        for (auto& replica : replicas_)
            if (auto entry = replica.read(key)) answers.push_back({&replica, *std::move(entry)});
        return answers;
    }

    static Versioned newest_of(const std::vector<Answer>& answers) {
        Versioned newest;
        for (const auto& answer : answers)
            if (answer.entry.version > newest.version) newest = answer.entry;
        return newest;
    }

    // Putting and deleting differ in one word, so they share everything.
    bool write(const std::string& key, std::optional<std::string> value) {
        const auto answers = ask(key);
        if (answers.size() < r_) return false;
        const Versioned next{newest_of(answers).version + 1, std::move(value)};
        std::size_t confirmed = 0;
        for (auto& replica : replicas_) confirmed += replica.write(key, next);
        // "false" doesn't mean "nothing happened": some replicas may have the
        // value, and a later read may spread it. An honest API says "unknown",
        // and the caller has to try again. Two clients that write at the same
        // moment can also pick the same version. Real systems add the client's
        // id to the version to break the tie, or use consensus (see Raft).
        return confirmed >= w_;
    }
};
