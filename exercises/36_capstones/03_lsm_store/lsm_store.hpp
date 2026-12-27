// lsm_store: Capstone: a database engine that survives power cuts
//
// RocksDB, Cassandra and LevelDB store data in a LOG-STRUCTURED MERGE TREE. The
// idea: never change a file in place, only write new ones, front to back.
//
//     put(k, v) --1--> "wal"  (write-ahead log: append and sync, then it's safe)
//               --2--> memtable: a sorted map in memory
//                          |  too large? flush
//                          v
//                      table-000003   newest   sorted files that
//                      table-000002            never change
//                      table-000001   oldest
//                          |  too many? compact: merge all into one
//                          v
//                      table-000004
//
// Reading looks into the memtable, then into the tables from new to old, and takes
// the first thing it finds. So a deletion must be stored too, as a TOMBSTONE.
// Otherwise an older table would still show the value.
//
// The disk is simulated (disk.hpp): the tests pull the plug before every
// single operation, and look at what is left. A real disk works as well.
//
// YOUR TASK, in stages:
//
//   1. encode and decode for records. The format is described there.
//   2. put, erase and get with the log. When put returns, the data is safe. The
//      constructor reads the log. A power cut can leave half a record at its
//      end: cut it off with truncate, or the next record is glued to it.
//   3. flush: write the memtable as the next table, then remove the log.
//      Write to "tmp", sync, rename: a table is complete or not there at all.
//      put and erase flush when the keys and values in the memtable have
//      memtable_limit bytes or more. An empty memtable makes no table.
//   4. Large tables: get may not read a whole file. Put an index at the end of
//      each table: the key and position of every 16th record. Keep only the
//      index in memory. The format of tables is up to you.
//   5. compact: merge all tables into one, without old values and without
//      tombstones, then remove the old ones. Runs after a flush if there are
//      max_tables or more.
//   6. scan(from, to): all pairs with from <= key < to, sorted.
//   7. A power cut at any moment: everything confirmed is there, nothing deleted
//      comes back. Think about the ORDER in which compact removes files.
//
// Check it:  ./cppling check lsm_store
// Stuck?     ./cppling hint lsm_store
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "disk.hpp"

// A checksum: a changed or missing byte gives another number.
inline std::uint32_t crc32(std::string_view data) {
    std::uint32_t crc = 0xFFFFFFFF;
    for (unsigned char byte : data) {
        crc ^= byte;
        for (int i = 0; i < 8; ++i) crc = (crc >> 1) ^ (crc & 1 ? 0xEDB88320 : 0);
    }
    return ~crc;
}

// Numbers are stored with 4 bytes, the lowest first.
inline void put_u32(std::string& out, std::uint32_t n) {
    for (int i = 0; i < 4; ++i) out += static_cast<char>(n >> (8 * i) & 0xFF);
}
inline std::uint32_t get_u32(std::string_view data, std::size_t at) {
    std::uint32_t n = 0;
    for (std::size_t i = 0; i < 4; ++i) n |= static_cast<std::uint32_t>(static_cast<unsigned char>(data[at + i])) << (8 * i);
    return n;
}

struct Record {
    std::string key;
    std::optional<std::string> value;  // empty: a tombstone
    bool operator==(const Record&) const = default;
};

// | crc32 of all that follows | key size | value size | key | value |
//   4 bytes                     4          4
// The value size of a tombstone is 0xFFFFFFFF, and it has no value.
inline std::string encode(const Record& record) {
    // TODO
    return "";
}

// Reads the record at `pos` and moves `pos` behind it. If it is incomplete or
// damaged: returns nothing and leaves `pos` alone.
inline std::optional<Record> decode(std::string_view data, std::size_t& pos) {
    // TODO
    return std::nullopt;
}

struct Options {
    std::size_t memtable_limit = 64 * 1024;  // bytes
    std::size_t max_tables = 4;
};

class Store {
public:
    // Opens what is on the disk, or starts empty.
    Store(Disk& disk, Options options) : disk_(disk), options_(options) {
        // TODO
    }

    void put(const std::string& key, const std::string& value) {
        // TODO
    }

    void erase(const std::string& key) {
        // TODO
    }

    std::optional<std::string> get(const std::string& key) const {
        // TODO
        return std::nullopt;
    }

    std::vector<std::pair<std::string, std::string>> scan(const std::string& from, const std::string& to) const {
        // TODO
        return {};
    }

    void flush() {
        // TODO
    }

    void compact() {
        // TODO
    }

private:
    Disk& disk_;
    Options options_;
};
