#include "file_tools.hpp"

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <random>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

namespace {
struct TempDir {
    fs::path path = fs::temp_directory_path() / ("cppling-files-" + std::to_string(std::random_device{}()));
    TempDir() { fs::create_directories(path); }
    ~TempDir() {
        std::error_code ignored;
        fs::remove_all(path, ignored);
    }
    fs::path file(const std::string& name, const std::string& content = "") const {
        const fs::path p = path / name;
        fs::create_directories(p.parent_path());
        std::ofstream(p, std::ios::binary) << content;
        return p;
    }
};
std::string read(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), {}};
}
std::string join(const std::vector<std::string>& v) {
    std::string out;
    for (const auto& s : v) out += (out.empty() ? "" : " ") + s;
    return out;
}
}  // namespace

TEST_CASE("files are listed from A to Z, folders aren't files") {
    TempDir dir;
    for (const std::string name : {"z.txt", "b/two.txt", "a.txt", "b/c/deep.txt", "b/one.txt"}) dir.file(name);
    fs::create_directories(dir.path / "empty.txt");
    CHECK(join(list_files(dir.path)) == "a.txt b/c/deep.txt b/one.txt b/two.txt z.txt");
}

TEST_CASE("an empty folder has no files") {
    TempDir dir;
    CHECK(list_files(dir.path).empty());
    CHECK(bytes_by_extension(dir.path).empty());
}

TEST_CASE("bytes are added up for each extension") {
    TempDir dir;
    dir.file("a.txt", "12345");
    dir.file("sub/b.txt", "123");
    dir.file("sub/archive.tar.gz", "1234567");
    dir.file("README", "12");
    auto bytes = bytes_by_extension(dir.path);
    CHECK(bytes[".txt"] == 8);
    CHECK(bytes[".gz"] == 7);
    CHECK(bytes[""] == 2);
    CHECK(bytes.size() == 3);
}

TEST_CASE("a free name is used as it is") {
    TempDir dir;
    CHECK(free_name(dir.path / "photo.jpg") == dir.path / "photo.jpg");
}

TEST_CASE("a name in use gets a number before the extension") {
    TempDir dir;
    const auto photo = dir.file("photo.jpg");
    CHECK(free_name(photo).filename().string() == "photo (1).jpg");
    dir.file("photo (1).jpg");
    dir.file("photo (2).jpg");
    CHECK(free_name(photo).filename().string() == "photo (3).jpg");
    CHECK_MESSAGE(free_name(photo).parent_path() == dir.path, "the new name must be in the same folder");
    CHECK(free_name(dir.file("notes")).filename().string() == "notes (1)");
}

TEST_CASE("saving replaces the content and leaves nothing else behind") {
    TempDir dir;
    const auto file = dir.path / "data.txt";
    save_safely(file, "first version");
    CHECK(read(file) == "first version");
    save_safely(file, "v2");
    CHECK(read(file) == "v2");
    CHECK_MESSAGE(join(list_files(dir.path)) == "data.txt", "the other file should be gone after saving");
}

TEST_CASE("saving never writes into the old file") {
    // The second name (a hard link) lets us look at the old file after saving.
    TempDir dir;
    const auto file = dir.file("data.txt", "old");
    fs::create_hard_link(file, dir.path / "old-file");
    save_safely(file, "new");
    CHECK(read(file) == "new");
    CHECK_MESSAGE(read(dir.path / "old-file") == "old", "the old file was overwritten. A crash would have destroyed it");
}

TEST_CASE("a folder that doesn't exist is reported") {
    TempDir dir;
    CHECK_THROWS_AS(save_safely(dir.path / "nowhere" / "data.txt", "x"), std::runtime_error);
}
