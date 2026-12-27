#include "raii_file.hpp"

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <type_traits>

#include <unistd.h>

namespace fs = std::filesystem;

namespace {
// A folder of its own for each test, removed at the end. RAII as well!
struct TempDir {
    fs::path path;
    TempDir() {
        static int counter = 0;
        path = fs::temp_directory_path() / ("cppling_raii_file_" + std::to_string(getpid()) + "_" + std::to_string(counter++));
        fs::create_directories(path);
    }
    ~TempDir() {
        std::error_code ignored;
        fs::remove_all(path, ignored);
    }
    TempDir(const TempDir&) = delete;
    TempDir& operator=(const TempDir&) = delete;
    std::string file(const std::string& name) const { return (path / name).string(); }
};

std::string content(const std::string& path) {
    std::ifstream in(path);
    return {std::istreambuf_iterator<char>(in), {}};
}
}  // namespace

TEST_CASE("a file that can't be opened throws an exception naming the path") {
    TempDir dir;
    const auto path = dir.file("no_such_folder/poem.txt");
    std::string message = "(nothing was thrown)";
    try {
        File f(path, "r");
    } catch (const std::runtime_error& e) {
        message = e.what();
    }
    CAPTURE(message);
    CHECK_MESSAGE(message.find("poem.txt") != std::string::npos, "the message should say which file is the problem");
}

TEST_CASE("the text is on the disk as soon as the File is gone") {
    TempDir dir;
    const auto path = dir.file("log.txt");
    {
        File f(path, "w");
        f.write_line("first");
        f.write_line("");
        f.write_line("third");
    }
    CHECK_MESSAGE(content(path) == "first\n\nthird\n",
                  "text waits in a buffer until the file is closed. The file contains: \"" << content(path) << "\"");
}

TEST_CASE("the file is also closed when an exception leaves the block") {
    TempDir dir;
    const auto path = dir.file("log.txt");
    try {
        File f(path, "w");
        f.write_line("before the storm");
        throw std::logic_error("storm");
    } catch (const std::logic_error&) {
    }
    CHECK(content(path) == "before the storm\n");
}

TEST_CASE("read_line returns one line after the other") {
    TempDir dir;
    const auto path = dir.file("in.txt");
    std::ofstream(path) << "one\n\nthree without newline";
    File f(path, "r");
    std::string line = "old content";
    REQUIRE(f.read_line(line));
    CHECK(line == "one");
    REQUIRE_MESSAGE(f.read_line(line), "an empty line is still a line");
    CHECK(line == "");
    REQUIRE_MESSAGE(f.read_line(line), "the last line counts even without a '\\n' behind it");
    CHECK(line == "three without newline");
    CHECK_FALSE_MESSAGE(f.read_line(line), "nothing is left, so read_line should return false");
}

TEST_CASE("append mode keeps what is there") {
    TempDir dir;
    const auto path = dir.file("log.txt");
    { File(path, "w").write_line("a"); }
    { File(path, "a").write_line("b"); }
    CHECK(content(path) == "a\nb\n");
}

TEST_CASE("a File can't be copied") {
    CHECK_FALSE_MESSAGE(std::is_copy_constructible_v<File>, "File b = a; would close the same file twice");
    CHECK_FALSE_MESSAGE(std::is_copy_assignable_v<File>, "b = a; would lose b's file and close a's twice");
}
