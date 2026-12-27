#include "backups.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <system_error>
#include <vector>

namespace fs = std::filesystem;

namespace {
Day day(int y, unsigned m, unsigned d) { return std::chrono::year{y} / std::chrono::month{m} / std::chrono::day{d}; }

std::string text(Day d) {
    const std::chrono::year_month_day date{d};
    return std::to_string(static_cast<int>(date.year())) + "-" + std::to_string(static_cast<unsigned>(date.month())) + "-" +
           std::to_string(static_cast<unsigned>(date.day()));
}
std::string text(const std::optional<Day>& d) { return d ? text(*d) : "nothing"; }
std::string text(const std::vector<Day>& days) {
    std::string out;
    for (Day d : days) out += (out.empty() ? "" : " ") + text(d);
    return out;
}
std::string text(const std::vector<std::string>& names) {
    std::string out;
    for (const auto& n : names) out += (out.empty() ? "" : " ") + n;
    return out;
}

struct TempDir {
    fs::path path = fs::temp_directory_path() / ("cppling-backups-" + std::to_string(std::random_device{}()));
    TempDir() { fs::create_directories(path); }
    ~TempDir() {
        std::error_code ignored;
        fs::remove_all(path, ignored);
    }
    void file(const std::string& name, std::size_t size = 10) const {
        fs::create_directories((path / name).parent_path());
        std::ofstream(path / name) << std::string(size, 'x');
    }
    bool has(const std::string& name) const { return fs::exists(path / name); }
};
}  // namespace

TEST_CASE("a backup is named after its day") {
    CHECK(backup_name("photos", day(2030, 1, 31)) == "photos-2030-01-31.bak");
    CHECK(backup_name("my-mail", day(2030, 12, 5)) == "my-mail-2030-12-05.bak");
}

TEST_CASE("the day is read from the name") {
    CHECK(text(backup_day("photos", "photos-2030-01-31.bak")) == "2030-1-31");
    CHECK(text(backup_day("my-mail", "my-mail-2028-02-29.bak")) == "2028-2-29");
}

TEST_CASE("names of another form are left alone") {
    for (const std::string bad : {"", "photos", "photos-2030-01-31", "photos-2030-01-31.zip", "photos-2030-1-31.bak",
                            "photos-2030-02-30.bak", "photos-2030-13-01.bak", "photos-2030-01-31.bak.old", "mail-2030-01-31.bak",
                            "photos-2030-01-3x.bak", "photos-2030_01_31.bak", "photos--203-01-31.bak", "xphotos-2030-01-31.bak",
                            "photos-old-2030-01-31.bak", "photos-2030-01- 1.bak", "photos-2030-01-+1.bak"}) {
        CAPTURE(bad);
        CHECK(text(backup_day("photos", bad)) == "nothing");
    }
}

TEST_CASE("a prefix is plain text, whatever it contains") {
    CHECK(text(backup_day("c++", "c++-2030-01-31.bak")) == "2030-1-31");
    CHECK(text(backup_day("a.b", "axb-2030-01-31.bak")) == "nothing");
}

TEST_CASE("the last seven days stay") {
    std::vector<Day> days;
    for (unsigned d = 1; d <= 24; ++d) days.push_back(day(2030, 2, d));
    const auto gone = expired(days, day(2030, 2, 24));
    REQUIRE_FALSE(gone.empty());
    CHECK_MESSAGE(text(gone.front()) == "2030-2-2", "the 1st is the earliest of its month, so the 2nd goes first");
    CHECK_MESSAGE(text(gone.back()) == "2030-2-17", "the 18th is one of the last 7 days, the 17th isn't");
    CHECK(gone.size() == 16);
}

TEST_CASE("the earliest backup of each month stays, whatever its day is") {
    const std::vector<Day> days{day(2029, 3, 20), day(2030, 3, 9), day(2029, 3, 21), day(2030, 3, 5), day(2029, 4, 30)};
    CHECK_MESSAGE(text(expired(days, day(2031, 1, 1))) == "2029-3-21 2030-3-9", "March 2029 and March 2030 are different months");
}

TEST_CASE("the future isn't touched") {
    CHECK(text(expired({day(2040, 1, 1), day(2040, 1, 2), day(2040, 1, 3)}, day(2030, 1, 1))) == "");
    CHECK(text(expired({}, day(2030, 1, 1))) == "");
}

TEST_CASE("cleaning up deletes expired backups and nothing else") {
    TempDir dir;
    dir.file("photos-2030-01-05.bak");
    dir.file("photos-2030-01-07.bak", 200);
    dir.file("photos-2030-01-06.bak", 100);
    dir.file("photos-2030-02-20.bak");
    dir.file("mail-2030-01-01.bak");
    dir.file("mail-2030-01-02.bak");
    dir.file("photos-2030-01-08.bak.txt");
    dir.file("notes.txt");
    dir.file("old/photos-2030-01-09.bak");
    fs::create_directories(dir.path / "photos-2030-01-10.bak");

    const auto plan = clean_up(dir.path, "photos", day(2030, 2, 21), true);
    CHECK(text(plan.deleted) == "photos-2030-01-06.bak photos-2030-01-07.bak");
    CHECK(plan.bytes == 300);
    CHECK_MESSAGE(dir.has("photos-2030-01-06.bak"), "a dry run must not delete anything");

    const auto report = clean_up(dir.path, "photos", day(2030, 2, 21), false);
    CHECK_MESSAGE((report == plan), "the dry run and the real run should report the same");
    CHECK_FALSE(dir.has("photos-2030-01-06.bak"));
    CHECK_FALSE(dir.has("photos-2030-01-07.bak"));
    for (const std::string name : {"photos-2030-01-05.bak", "photos-2030-02-20.bak", "mail-2030-01-01.bak", "mail-2030-01-02.bak",
                             "photos-2030-01-08.bak.txt", "notes.txt", "old/photos-2030-01-09.bak", "photos-2030-01-10.bak"}) {
        CAPTURE(name);
        CHECK(dir.has(name));
    }
    CHECK_MESSAGE(clean_up(dir.path, "photos", day(2030, 2, 21), false).deleted.empty(), "nothing is left for a second run");
}

TEST_CASE("a folder with a backup's name doesn't count as the earliest backup") {
    TempDir dir;
    fs::create_directories(dir.path / "photos-2030-01-01.bak");
    dir.file("photos-2030-01-02.bak");
    dir.file("photos-2030-01-03.bak");
    CHECK(text(clean_up(dir.path, "photos", day(2030, 6, 1), true).deleted) == "photos-2030-01-03.bak");
}

TEST_CASE("the summary is easy to read") {
    CHECK(summary({{"a", "b", "c"}, 1536}) == "3 backups deleted, 1.5 KiB freed");
    CHECK(summary({{"a"}, 512}) == "1 backup deleted, 512 B freed");
    CHECK(summary({{}, 0}) == "0 backups deleted, 0 B freed");
    CHECK(summary({{"a"}, 1023}) == "1 backup deleted, 1023 B freed");
    CHECK(summary({{"a"}, 1024}) == "1 backup deleted, 1.0 KiB freed");
    CHECK(summary({{"a"}, 1024 * 1024}) == "1 backup deleted, 1.0 MiB freed");
    CHECK(summary({{"a"}, 5'000'000'000}) == "1 backup deleted, 4768.4 MiB freed");
}
