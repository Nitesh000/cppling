// lsm_store: solution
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
    std::string body;
    put_u32(body, static_cast<std::uint32_t>(record.key.size()));
    put_u32(body, record.value ? static_cast<std::uint32_t>(record.value->size()) : 0xFFFFFFFF);
    body += record.key;
    if (record.value) body += *record.value;
    std::string out;
    put_u32(out, crc32(body));
    return out + body;
}

// Reads the record at `pos` and moves `pos` behind it. If it is incomplete or
// damaged: returns nothing and leaves `pos` alone.
inline std::optional<Record> decode(std::string_view data, std::size_t& pos) {
    if (pos > data.size() || data.size() - pos < 12) return std::nullopt;
    // 64 bits: damaged sizes may be huge, and their sum must not wrap around.
    const std::uint64_t key_size = get_u32(data, pos + 4);
    const bool tombstone = get_u32(data, pos + 8) == 0xFFFFFFFF;
    const std::uint64_t value_size = tombstone ? 0 : get_u32(data, pos + 8);
    if (key_size + value_size > data.size() - pos - 12) return std::nullopt;
    if (crc32(data.substr(pos + 4, 8 + key_size + value_size)) != get_u32(data, pos)) return std::nullopt;
    Record record{std::string(data.substr(pos + 12, key_size)), std::nullopt};
    if (!tombstone) record.value = data.substr(pos + 12 + key_size, value_size);
    pos += 12 + key_size + value_size;
    return record;
}

struct Options {
    std::size_t memtable_limit = 64 * 1024;  // bytes
    std::size_t max_tables = 4;
};

class Store {
public:
    // Opens what is on the disk, or starts empty.
    Store(Disk& disk, Options options) : disk_(disk), options_(options) {
        for (const auto& file : disk_.list())  // sorted, so from old to new
            if (file.starts_with("table-")) tables_.push_back(open_table(file));
        disk_.remove("tmp");  // a table that never got finished

        const std::string log = disk_.read_all("wal");
        std::size_t end = 0;
        while (auto record = decode(log, end)) remember(std::move(*record));
        // This record was never confirmed, because the sync didn't finish.
        if (end < log.size()) disk_.truncate("wal", end);
    }

    void put(const std::string& key, const std::string& value) {
        write({key, value});
    }

    void erase(const std::string& key) {
        write({key, std::nullopt});
    }

    std::optional<std::string> get(const std::string& key) const {
        if (auto it = memtable_.find(key); it != memtable_.end()) return it->second;
        for (auto table = tables_.rbegin(); table != tables_.rend(); ++table)
            if (auto record = find_in(*table, key)) return record->value;  // may be a tombstone: stop here
        return std::nullopt;
        // Looking for a missing key reads a piece of every table. Real engines
        // keep a Bloom filter per table in memory: a few bits per key that
        // answer "surely not in here" for 99 % of these cases.
    }

    std::vector<std::pair<std::string, std::string>> scan(const std::string& from, const std::string& to) const {
        // Old to new, so newer records replace older ones. A real engine
        // merges sorted streams instead and never holds more than one record
        // per table in memory.
        std::map<std::string, std::optional<std::string>> merged;
        for (const auto& table : tables_) read_range(table, from, &to, merged);
        for (auto it = memtable_.lower_bound(from); it != memtable_.end() && it->first < to; ++it) merged[it->first] = it->second;
        std::vector<std::pair<std::string, std::string>> out;
        for (auto& [key, value] : merged)
            if (value) out.emplace_back(key, std::move(*value));
        return out;
    }

    void flush() {
        if (memtable_.empty()) return;
        write_table(memtable_);
        // A power cut right here is harmless: the log is read again, and its
        // records say the same as the new table.
        disk_.remove("wal");
        memtable_.clear();
        memtable_bytes_ = 0;
        if (tables_.size() >= options_.max_tables) compact();
    }

    void compact() {
        if (tables_.empty()) return;
        std::map<std::string, std::optional<std::string>> merged;
        for (const auto& table : tables_) read_range(table, "", nullptr, merged);
        // Tombstones hide values in OLDER tables. There are none left after
        // this. (An engine that merges only some tables has to keep them.)
        std::erase_if(merged, [](const auto& item) { return !item.second; });
        const auto old = std::exchange(tables_, {});
        next_number_ = number_of(old.back().file) + 1;
        if (!merged.empty()) write_table(merged);
        // The oldest first! Imagine table 1 has k = v and table 2 says "k is
        // deleted". If the power fails when only table 2 is gone, k is back.
        for (const auto& table : old) disk_.remove(table.file);
        // Bigger engines keep a "manifest", a file that lists the valid
        // tables. Replacing it changes the whole set in one step.
    }

private:
    Disk& disk_;
    Options options_;
    static constexpr std::size_t index_step = 16;

    struct Table {
        std::string file;
        std::vector<std::pair<std::string, std::size_t>> index;  // key -> position, for every 16th record
        std::size_t data_end = 0;                                // the index starts here
    };

    std::map<std::string, std::optional<std::string>> memtable_;
    std::size_t memtable_bytes_ = 0;
    std::vector<Table> tables_;  // from old to new
    std::uint32_t next_number_ = 1;

    static std::uint32_t number_of(const std::string& file) { return static_cast<std::uint32_t>(std::stoul(file.substr(6))); }

    void remember(Record record) {
        // Roughly: an overwritten value still counts. Its place in the log does too.
        memtable_bytes_ += record.key.size() + (record.value ? record.value->size() : 0);
        memtable_.insert_or_assign(std::move(record.key), std::move(record.value));
    }

    void write(Record record) {
        disk_.append("wal", encode(record));
        disk_.sync("wal");
        // One sync per write is safe and slow. Databases collect the writes
        // that arrive during one sync, and confirm them together after the
        // next one ("group commit").
        remember(std::move(record));
        if (memtable_bytes_ >= options_.memtable_limit) flush();
    }

    // The file: sorted records | index as records (key, position) | position of the index.
    void write_table(const std::map<std::string, std::optional<std::string>>& data) {
        std::string out;
        std::string index;
        std::size_t count = 0;
        for (const auto& [key, value] : data) {
            if (count++ % index_step == 0) {
                std::string position;
                put_u32(position, static_cast<std::uint32_t>(out.size()));
                index += encode({key, position});  // reuses the format, and its checksum
            }
            out += encode({key, value});
        }
        const auto data_end = static_cast<std::uint32_t>(out.size());
        out += index;
        put_u32(out, data_end);

        if (!tables_.empty()) next_number_ = number_of(tables_.back().file) + 1;
        std::string digits = std::to_string(next_number_);
        const std::string file = "table-" + std::string(6 - std::min<std::size_t>(digits.size(), 6), '0') + digits;
        disk_.remove("tmp");
        disk_.append("tmp", out);
        disk_.sync("tmp");  // before the rename, or the good name could point to half a file
        disk_.rename("tmp", file);
        tables_.push_back(open_table(file));
    }

    Table open_table(const std::string& file) const {
        const std::size_t size = disk_.size(file);
        Table table{file, {}, get_u32(disk_.read(file, size - 4, 4), 0)};
        const std::string index = disk_.read(file, table.data_end, size - 4 - table.data_end);
        std::size_t pos = 0;
        while (auto record = decode(index, pos)) table.index.emplace_back(record->key, get_u32(*record->value, 0));
        return table;
    }

    // The number of the block that would contain the key: the last one that starts at or before it.
    static std::size_t block_of(const Table& table, const std::string& key) {
        const auto it = std::ranges::upper_bound(table.index, key, {}, &std::pair<std::string, std::size_t>::first);
        return it == table.index.begin() ? 0 : static_cast<std::size_t>(it - table.index.begin()) - 1;
    }

    std::string read_block(const Table& table, std::size_t block) const {
        const std::size_t begin = table.index[block].second;
        const std::size_t end = block + 1 < table.index.size() ? table.index[block + 1].second : table.data_end;
        return disk_.read(table.file, begin, end - begin);
    }

    std::optional<Record> find_in(const Table& table, const std::string& key) const {
        const std::string block = read_block(table, block_of(table, key));
        std::size_t pos = 0;
        while (auto record = decode(block, pos))
            if (record->key == key) return record;
        return std::nullopt;
    }

    // to == nullptr: without an end.
    void read_range(const Table& table, const std::string& from, const std::string* to, std::map<std::string, std::optional<std::string>>& out) const {
        for (std::size_t b = block_of(table, from); b < table.index.size(); ++b) {
            if (to && table.index[b].first >= *to) return;
            const std::string block = read_block(table, b);
            std::size_t pos = 0;
            while (auto record = decode(block, pos))
                if (record->key >= from && (!to || record->key < *to)) out[record->key] = std::move(record->value);
        }
    }
};
