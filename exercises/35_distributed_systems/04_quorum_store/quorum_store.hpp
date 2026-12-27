// quorum_store: Three copies, two answers
//
// To survive a broken computer, databases store every value on several
// REPLICAS. But then: what if one was switched off during a write and now has
// an old value? Which copy is right?
//
// The idea of a QUORUM: with N replicas, a write needs W confirmations and a
// read needs R answers. If R + W > N, every group of R shares at least one
// replica with every group of W, so a read always meets the newest value.
//
//     N = 3, W = 2, R = 2        write reached:  [new] [new] [old]
//                                read asked:           [new] [old]  -> new
//
// How does the reader know which copy is newest? Every value has a VERSION
// number. And when a reader notices an old copy, it writes the newest one
// back. This is READ REPAIR: it heals replicas that missed something.
//
// Deleting is a trap: if a replica simply forgets the key, "I don't have it"
// looks the same as "I missed the write", and the repair brings the key back
// to life. So a deletion is written like a value, with a version: a tombstone.
//
// YOUR TASK: finish QuorumStore. See replica.hpp for what a replica can do.
//
//   * The constructor throws std::invalid_argument unless R + W > N, W is more
//     than half of N (so two writes also overlap), and both are at most N.
//   * put and erase first find out the newest version from at least R
//     replicas, then write the next version to ALL replicas that answer. They
//     return false if fewer than R answered the question (then nothing is
//     written) or fewer than W confirmed.
//   * get asks all replicas. With fewer than R answers it reports no_quorum.
//     It repairs every replica that answered with an old version, and only
//     those. A deleted key is not_found, but its tombstone is repaired too.
//
// Check it:  ./cppling check quorum_store
// Stuck?     ./cppling hint quorum_store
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
        // TODO
    }

    bool put(const std::string& key, std::string value) {
        // TODO
        return false;
    }

    bool erase(const std::string& key) {
        // TODO
        return false;
    }

    std::expected<std::string, ReadError> get(const std::string& key) {
        // TODO
        return std::unexpected(ReadError::no_quorum);
    }

private:
    std::vector<Replica>& replicas_;
    std::size_t w_;
    std::size_t r_;
};
