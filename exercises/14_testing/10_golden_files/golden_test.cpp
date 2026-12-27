#include "golden.hpp"

#include <doctest/doctest.h>

#include <filesystem>
#include <format>
#include <fstream>
#include <iterator>
#include <random>
#include <string>

namespace fs = std::filesystem;

namespace {
struct TempDir {
    fs::path path = fs::temp_directory_path() / ("cppling-golden-" + std::to_string(std::random_device{}()));
    TempDir() { fs::create_directories(path); }
    ~TempDir() {
        std::error_code ignored;
        fs::remove_all(path, ignored);
    }
    fs::path with(const std::string& content) const {
        std::ofstream(path / "x.golden", std::ios::binary) << content;
        return path / "x.golden";
    }
};
std::string read(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), {}};
}
std::string receipt(int cheese_cents) {
    const auto line = [](const std::string& what, int cents) {
        return std::format("{:<14}{:>4}.{:02}\n", what, cents / 100, cents % 100);
    };
    const std::string rule = "-----------\n";
    return "Corner Shop\n" + rule + line("2 x apple", 100) + line("1 x cheese", cheese_cents) + rule +
           line("total", 100 + cheese_cents);
}
}  // namespace

TEST_CASE("equal texts are fine") {
    TempDir dir;
    const auto r = compare_golden("a\nb\n", dir.with("a\nb\n"), false);
    CHECK(r.ok);
    CHECK(r.message == "");
}

TEST_CASE("a real golden file: the receipt of the corner shop") {
    const auto same = compare_golden(receipt(435), "receipt.golden", false);
    CAPTURE(same.message);
    CHECK(same.ok);

    const auto changed = compare_golden(receipt(440), "receipt.golden", false);
    CHECK_FALSE(changed.ok);
    CHECK(changed.message == "line 4: expected \"1 x cheese       4.35\", got \"1 x cheese       4.40\"");
}

TEST_CASE("the first different line is reported") {
    TempDir dir;
    const auto r = compare_golden("one\nTWO\nTHREE\n", dir.with("one\ntwo\nthree\n"), false);
    CHECK_FALSE(r.ok);
    CHECK(r.message == "line 2: expected \"two\", got \"TWO\"");
}

TEST_CASE("missing and additional lines are reported") {
    TempDir dir;
    const auto file = dir.with("a\nb\nc\n");
    CHECK(compare_golden("a\nb\n", file, false).message == "line 3: expected \"c\", got <end>");
    CHECK(compare_golden("a\nb\nc\nd\n", file, false).message == "line 4: expected <end>, got \"d\"");
    CHECK(compare_golden("", file, false).message == "line 1: expected \"a\", got <end>");
    CHECK_FALSE(compare_golden("a\nb\n", file, false).ok);
}

TEST_CASE("spaces and empty lines are differences") {
    TempDir dir;
    CHECK(compare_golden("a \n", dir.with("a\n"), false).message == "line 1: expected \"a\", got \"a \"");
    CHECK(compare_golden("a\n\nb\n", dir.with("a\nb\n"), false).message == "line 2: expected \"b\", got \"\"");
    CHECK_MESSAGE(compare_golden("a\n\n", dir.with("a\n"), false).message == "line 2: expected <end>, got \"\"",
                  "only the last line break may be missing. An empty line more is a difference");
}

TEST_CASE("line breaks from Windows don't matter") {
    TempDir dir;
    CHECK(compare_golden("a\nb\n", dir.with("a\r\nb\r\n"), false).ok);
    CHECK(compare_golden("a\r\nb\r\n", dir.with("a\nb\n"), false).ok);
}

TEST_CASE("a missing line break at the end doesn't matter") {
    TempDir dir;
    CHECK(compare_golden("a\nb", dir.with("a\nb\n"), false).ok);
    CHECK(compare_golden("a\nb\n", dir.with("a\nb"), false).ok);
}

TEST_CASE("a missing golden file explains itself") {
    TempDir dir;
    const auto file = dir.path / "nothing.golden";
    const auto r = compare_golden("a\n", file, false);
    CHECK_FALSE(r.ok);
    CAPTURE(r.message);
    CHECK_MESSAGE(r.message.contains(file.string()), "the message should contain the path");
    CHECK_MESSAGE(r.message.contains("UPDATE_GOLDEN"), "the message should say how to create the file");
    CHECK_MESSAGE(!fs::exists(file), "comparing must not create files");
}

TEST_CASE("update mode writes the file, and its folder") {
    TempDir dir;
    const auto file = dir.path / "new" / "folder" / "page.golden";
    CHECK(compare_golden("first\n", file, true).ok);
    CHECK(read(file) == "first\n");
    CHECK(compare_golden("2\n", file, true).ok);
    CHECK_MESSAGE(read(file) == "2\n", "the old content must be replaced completely");
    CHECK(compare_golden("2\n", file, false).ok);
}

TEST_CASE("update mode works for a file in the current folder") {
    TempDir dir;
    const auto before = fs::current_path();
    fs::current_path(dir.path);
    CHECK_NOTHROW(compare_golden("x\n", "plain.golden", true));
    fs::current_path(before);
    CHECK(read(dir.path / "plain.golden") == "x\n");
}
