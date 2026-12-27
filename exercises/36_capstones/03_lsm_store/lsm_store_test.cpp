#include "lsm_store.hpp"

#include <algorithm>
#include <filesystem>
#include <map>
#include <optional>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "stages.hpp"

namespace {

constexpr Options huge{.memtable_limit = 1 << 30, .max_tables = 1000};

std::string get(const Store& store, const std::string& key) { return store.get(key).value_or("(nothing)"); }

int tables(const Disk& disk) {
    return static_cast<int>(std::ranges::count_if(disk.list(), [](const std::string& f) { return f.starts_with("table-"); }));
}

std::string key(int i) {
    const std::string n = std::to_string(i);
    return "key" + std::string(5 - n.size(), '0') + n;
}

std::string scan(const Store& store, const std::string& from, const std::string& to) {
    std::string out;
    for (const auto& [k, v] : store.scan(from, to)) out += k + "=" + v + " ";
    return out;
}

}  // namespace

STAGE(1, "records are written and read") {
    const std::vector<Record> records{{"name", "ada"}, {"", ""}, {"gone", std::nullopt}, {"b\n\0x", std::string("\0\xff", 2)}};
    std::string data;
    for (const auto& r : records) data += encode(r);
    CHECK_MESSAGE(encode({"name", "ada"}).size() == 12 + 4 + 3, "12 bytes in front, then key and value");
    CHECK(encode({"name", std::nullopt}).size() == 12 + 4);
    std::size_t pos = 0;
    for (const auto& r : records) {
        const auto back = decode(data, pos);
        REQUIRE_MESSAGE(back.has_value(), "the record with the key '" << r.key << "' can't be read");
        CHECK(back->key == r.key);
        CHECK_MESSAGE((back->value == r.value), "an empty value isn't the same as a tombstone");
    }
    CHECK(pos == data.size());
    CHECK_FALSE(decode(data, pos).has_value());
}

STAGE(1, "damaged records are noticed") {
    const std::string good = encode({"key", "value"});
    for (std::size_t n = 0; n < good.size(); ++n) {
        CAPTURE(n);
        std::size_t pos = 0;
        CHECK_FALSE_MESSAGE(decode(good.substr(0, n), pos).has_value(), "only the first bytes are there");
        for (char bit : {'\x01', '\x80'}) {
            std::string bad = good;
            bad[n] = static_cast<char>(bad[n] ^ bit);
            CHECK_FALSE_MESSAGE(decode(bad, pos).has_value(), "one bit of this byte is wrong");
        }
        CHECK_MESSAGE(pos == 0, "the position should stay where it was");
    }
}

STAGE(2, "a store that remembers") {
    SimDisk disk;
    {
        Store store(disk, huge);
        CHECK(get(store, "a") == "(nothing)");
        store.put("a", "1");
        store.put("b", "2");
        store.put("a", "3");
        store.put("empty", "");
        store.erase("b");
        store.erase("never there");
        CHECK(get(store, "a") == "3");
        CHECK(get(store, "b") == "(nothing)");
        CHECK(get(store, "empty") == "");
    }
    Store store(disk, huge);
    CHECK_MESSAGE(get(store, "a") == "3", "after opening it again");
    CHECK(get(store, "b") == "(nothing)");
    CHECK(get(store, "empty") == "");
}

STAGE(2, "what is confirmed survives a power cut") {
    SimDisk disk;
    {
        Store store(disk, huge);
        store.put("a", "1");
        store.erase("a");
        store.put("b", "2");
    }
    disk.power_cut(0);
    Store store(disk, huge);
    CHECK_MESSAGE(get(store, "b") == "2", "put had returned. Was the log synced?");
    CHECK(get(store, "a") == "(nothing)");
}

STAGE(2, "half a record at the end of the log is cut off") {
    for (std::size_t keep : {10, 50, 90}) {
        CAPTURE(keep);
        SimDisk disk;
        {
            Store store(disk, huge);
            store.put("a", "1");
            disk.cut_at = disk.operations + 1;  // after the append, before the sync
            CHECK_THROWS_AS(store.put("b", "a value that gets torn into pieces"), PowerCut);
        }
        disk.power_cut(keep);
        {
            Store store(disk, huge);
            CHECK(get(store, "a") == "1");
            CHECK(get(store, "b") == "(nothing)");
            store.put("c", "3");
        }
        Store store(disk, huge);
        CHECK(get(store, "a") == "1");
        CHECK_MESSAGE(get(store, "c") == "3", "is it hidden behind the rest of the torn record?");
    }
}

STAGE(3, "flushing writes a table") {
    SimDisk disk;
    Store store(disk, huge);
    store.flush();
    CHECK_MESSAGE(tables(disk) == 0, "there was nothing to write");
    store.put("b", "old");
    store.put("a", "1");
    store.put("c", "3");
    store.flush();
    CHECK(tables(disk) == 1);
    CHECK_MESSAGE(disk.size("wal") == 0, "everything in the log is in the table now");
    CHECK(get(store, "a") == "1");
    CHECK(get(store, "bb") == "(nothing)");
    CHECK(get(store, "") == "(nothing)");
    CHECK(get(store, "z") == "(nothing)");
    store.put("b", "new");
    store.erase("c");
    CHECK_MESSAGE(get(store, "b") == "new", "the memtable is newer than the table");
    CHECK(get(store, "c") == "(nothing)");
    store.flush();
    CHECK(tables(disk) == 2);
    CHECK_MESSAGE(get(store, "b") == "new", "the second table is newer than the first");
    CHECK_MESSAGE(get(store, "c") == "(nothing)", "the first table still has c. The second must say that it's deleted");
    disk.power_cut(0);
    Store again(disk, huge);
    CHECK(get(again, "a") == "1");
    CHECK(get(again, "b") == "new");
    CHECK(get(again, "c") == "(nothing)");
    again.put("b", "newest");
    again.flush();
    CHECK_MESSAGE(tables(disk) == 3, "after a restart the numbers should go on, not begin again");
    CHECK(get(again, "b") == "newest");
}

STAGE(3, "a full memtable is flushed") {
    SimDisk disk;
    Store store(disk, {.memtable_limit = 1000, .max_tables = 1000});
    for (int i = 0; i < 12; ++i) store.put(key(i), std::string(92, 'x'));  // 8 + 92 = 100 bytes each
    CHECK_MESSAGE(tables(disk) == 1, "after 10 of the 12 the limit is reached");
    CHECK(disk.size("wal") > 0);
    for (int i = 0; i < 12; ++i) CHECK(get(store, key(i)).size() == 92);
}

STAGE(4, "reading one key reads only a small part of the file") {
    SimDisk disk;
    {
        Store store(disk, huge);
        for (int i = 0; i < 2000; ++i) store.put(key(i * 2), "value " + std::to_string(i));
        store.flush();
    }
    const auto size = disk.size(disk.list().front());
    disk.bytes_read = 0;
    Store store(disk, huge);
    CHECK_MESSAGE(disk.bytes_read < size / 5, "opening should read only the index, but it read " << disk.bytes_read << " of " << size << " bytes");
    disk.bytes_read = 0;
    for (int i = 0; i < 2000; i += 100) CHECK(get(store, key(i * 2)) == "value " + std::to_string(i));
    CHECK(get(store, key(3999)) == "(nothing)");
    CHECK(get(store, key(1001)) == "(nothing)");
    CHECK(get(store, key(3998)) == "value 1999");
    CHECK(get(store, "a") == "(nothing)");
    CHECK_MESSAGE(disk.bytes_read / 24 < size / 50, "one read should need about 16 records, but took " << disk.bytes_read / 24 << " of " << size << " bytes");
}

STAGE(5, "compacting merges all tables") {
    SimDisk disk;
    Store store(disk, huge);
    store.compact();
    CHECK(tables(disk) == 0);
    for (int round = 0; round < 10; ++round) {
        for (int i = 0; i < 50; ++i) store.put(key(i), "round " + std::to_string(round));
        store.flush();
    }
    for (int i = 0; i < 50; i += 2) store.erase(key(i));
    store.flush();
    store.put(key(1), "only in the memtable");
    std::size_t before = 0;
    for (const auto& f : disk.list()) before += disk.size(f);
    store.compact();
    CHECK(tables(disk) == 1);
    std::size_t after = 0;
    for (const auto& f : disk.list()) after += disk.size(f);
    CHECK_MESSAGE(after < before / 10, "25 of 525 records are still needed, but the files shrank only from " << before << " to " << after << " bytes");
    const Store reopened(disk, huge);
    for (const Store* s : {&std::as_const(store), &reopened}) {
        CHECK(get(*s, key(0)) == "(nothing)");
        CHECK(get(*s, key(1)) == "only in the memtable");
        CHECK(get(*s, key(3)) == "round 9");
    }
    store.put(key(3), "later");
    store.flush();
    CHECK_MESSAGE(get(store, key(3)) == "later", "a table written after compacting is newer than the merged one");
    CHECK(get(Store(disk, huge), key(3)) == "later");
}

STAGE(5, "if everything is deleted, nothing is left") {
    SimDisk disk;
    Store store(disk, huge);
    for (int i = 0; i < 100; ++i) store.put(key(i), "v");
    store.flush();
    for (int i = 0; i < 100; ++i) store.erase(key(i));
    store.flush();
    store.compact();
    std::size_t bytes = 0;
    for (const auto& f : disk.list()) bytes += disk.size(f);
    CHECK_MESSAGE(bytes < 50, "there are still " << bytes << " bytes");
    CHECK(get(store, key(1)) == "(nothing)");
}

STAGE(5, "compacting happens by itself") {
    SimDisk disk;
    Store store(disk, {.memtable_limit = 500, .max_tables = 4});
    for (int i = 0; i < 2000; ++i) {
        store.put(key(i % 100), std::to_string(i));
        REQUIRE_MESSAGE(tables(disk) < 4, "with max_tables = 4, there should be at most 3 after each write");
    }
    for (int i = 0; i < 100; ++i) CHECK(get(store, key(i)) == std::to_string(1900 + i));
}

STAGE(6, "scanning a range") {
    SimDisk disk;
    Store store(disk, huge);
    CHECK(scan(store, "", "z") == "");
    for (const auto* k : {"a", "c", "e", "g"}) store.put(k, "1");
    store.flush();
    store.put("b", "2");
    store.put("c", "2");
    store.erase("e");
    store.flush();
    store.put("d", "3");
    store.erase("a");
    CHECK(scan(store, "", "z") == "b=2 c=2 d=3 g=1 ");
    CHECK_MESSAGE(scan(store, "b", "d") == "b=2 c=2 ", "the start belongs to it, the end doesn't");
    CHECK(scan(store, "bb", "cc") == "c=2 ");
    CHECK(scan(store, "d", "d") == "");
    CHECK(scan(store, "z", "a") == "");
    CHECK(scan(store, "g", "zzz") == "g=1 ");
}

STAGE(6, "scanning a large store") {
    SimDisk disk;
    Store store(disk, {.memtable_limit = 3000, .max_tables = 5});
    std::map<std::string, std::string> model;
    std::mt19937 random(3);
    for (int i = 0; i < 3000; ++i) {
        const auto k = key(static_cast<int>(random() % 500));
        if (random() % 4 == 0) {
            store.erase(k);
            model.erase(k);
        } else {
            store.put(k, std::to_string(i));
            model[k] = std::to_string(i);
        }
    }
    for (int i = 0; i < 50; ++i) {
        const auto from = key(static_cast<int>(random() % 500)), to = key(static_cast<int>(random() % 500));
        std::string expected;
        for (const auto& [k, v] : model)
            if (k >= from && k < to) expected += k + "=" + v + " ";
        REQUIRE(scan(store, from, to) == expected);
    }
}

STAGE(7, "a power cut at any moment loses nothing and brings nothing back") {
    // The same work every time, but the power fails at another operation.
    for (std::size_t keep : {0, 60, 100}) {
        for (int cut = 0;; ++cut) {
            CAPTURE(cut);
            CAPTURE(keep);
            SimDisk disk;
            disk.cut_at = cut;
            const Options options{.memtable_limit = 60, .max_tables = 3};
            std::map<std::string, std::string> confirmed;
            std::string open_key;                     // the write that was interrupted
            std::optional<std::string> open_value;
            bool was_cut = false;
            try {
                Store store(disk, options);
                for (int i = 0; i < 60; ++i) {
                    open_key = key(i * 7 % 10);
                    open_value = i % 3 == 0 ? std::nullopt : std::optional("v" + std::to_string(i));
                    open_value ? store.put(open_key, *open_value) : store.erase(open_key);
                    if (open_value) confirmed[open_key] = *open_value;
                    else confirmed.erase(open_key);
                }
            } catch (const PowerCut&) {
                was_cut = true;
            }
            disk.power_cut(keep);
            // The power may fail during the recovery as well.
            for (int second = 0; second < 3; ++second) {
                disk.cut_at = disk.operations + second;
                try {
                    Store store(disk, options);
                } catch (const PowerCut&) {
                }
                disk.power_cut(keep);
            }
            Store store(disk, options);
            for (int i = 0; i < 10; ++i) {
                const auto k = key(i);
                const auto found = store.get(k);
                const auto expected = confirmed.contains(k) ? std::optional(confirmed[k]) : std::nullopt;
                const bool interrupted = was_cut && k == open_key && found == open_value;
                REQUIRE_MESSAGE((found == expected || interrupted), k << " should be " << expected.value_or("(nothing)") << ", but is " << found.value_or("(nothing)")
                                                                      << ". Which file was written, renamed or removed right before the cut?");
            }
            store.put("after", "x");
            REQUIRE(get(Store(disk, options), "after") == "x");
            if (!was_cut) break;
        }
    }
}

STAGE(7, "it works on a real disk too") {
    const auto folder = std::filesystem::temp_directory_path() / ("cppling-lsm-" + std::to_string(::getpid()));
    std::filesystem::remove_all(folder);
    {
        RealDisk disk(folder);
        Store store(disk, {.memtable_limit = 300, .max_tables = 3});
        for (int i = 0; i < 100; ++i) store.put(key(i), std::to_string(i));
        store.erase(key(5));
    }
    {
        RealDisk disk(folder);
        Store store(disk, {.memtable_limit = 300, .max_tables = 3});
        CHECK(get(store, key(99)) == "99");
        CHECK(get(store, key(5)) == "(nothing)");
        CHECK(store.scan("", "z").size() == 99);
    }
    std::filesystem::remove_all(folder);
}
