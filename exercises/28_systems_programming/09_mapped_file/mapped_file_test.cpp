#include "mapped_file.hpp"

#include <doctest/doctest.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <utility>

namespace fs = std::filesystem;

namespace {
struct TempDir {
    fs::path path;
    TempDir() {
        std::string name = (fs::temp_directory_path() / "cppling_mmap_XXXXXX").string();
        REQUIRE(::mkdtemp(name.data()) != nullptr);
        path = name;
    }
    ~TempDir() { fs::remove_all(path); }

    std::string file(const std::string& name, std::string_view content) const {
        std::ofstream(path / name, std::ios::binary) << content;
        return (path / name).string();
    }
};

int lowest_free_fd() {
    const int fd = ::open("/dev/null", O_RDONLY);
    ::close(fd);
    return fd;
}

// msync fails for memory that isn't mapped.
bool is_mapped(const char* p) { return ::msync(const_cast<char*>(p), 1, MS_ASYNC) == 0; }
}  // namespace

TEST_CASE("the text of the file is there") {
    TempDir dir;
    const MappedFile file(dir.file("a.txt", "one\ntwo\nthree\n"));
    CHECK(file.text() == "one\ntwo\nthree\n");
    CHECK(std::count(file.text().begin(), file.text().end(), '\n') == 3);
}

TEST_CASE("a file with many pages works") {
    TempDir dir;
    std::string content(300'000, 'a');
    content.back() = 'z';
    const MappedFile file(dir.file("big", content));
    CHECK(file.text().size() == content.size());
    CHECK(file.text() == content);
}

TEST_CASE("an empty file is not an error") {
    TempDir dir;
    const auto path = dir.file("empty", "");
    CHECK_NOTHROW(MappedFile{path});
    CHECK(MappedFile(path).text().empty());
}

TEST_CASE("a missing file throws") {
    TempDir dir;
    CHECK_THROWS_AS(MappedFile((dir.path / "nothing").string()), std::system_error);
    try {
        MappedFile file((dir.path / "nothing").string());
    } catch (const std::system_error& e) {
        CHECK(e.code().value() == ENOENT);
    }
}

TEST_CASE("a mapping can be moved, not copied") {
    CHECK_FALSE_MESSAGE(std::is_copy_constructible_v<MappedFile>, "two owners would unmap the same memory twice");
    CHECK_FALSE(std::is_copy_assignable_v<MappedFile>);
    CHECK(std::is_nothrow_move_constructible_v<MappedFile>);
    CHECK(std::is_nothrow_move_assignable_v<MappedFile>);

    TempDir dir;
    MappedFile a(dir.file("a", "first"));
    MappedFile b = std::move(a);
    CHECK(b.text() == "first");
    MappedFile c(dir.file("c", "second"));
    c = std::move(b);
    CHECK(c.text() == "first");
}

TEST_CASE("the memory is released at the end") {
    TempDir dir;
    const char* start = nullptr;
    {
        const MappedFile file(dir.file("a", "hello"));
        start = file.text().data();
        REQUIRE(start != nullptr);
        REQUIRE(is_mapped(start));
    }
    CHECK_FALSE_MESSAGE(is_mapped(start), "munmap is missing");
}

TEST_CASE("no descriptor stays open, also after errors") {
    TempDir dir;
    const auto good = dir.file("good", "hello");
    const auto empty = dir.file("empty", "");
    const auto counter = dir.file("counter", std::string(8, '\0'));
    const int before = lowest_free_fd();
    for (int i = 0; i < 3; ++i) {
        MappedFile a(good);
        MappedFile b(empty);
        add_visit(counter);
        try {
            add_visit(good);
        } catch (const std::runtime_error&) {
        }
    }
    CHECK(lowest_free_fd() == before);
}

TEST_CASE("the counter lives in the file") {
    TempDir dir;
    const auto path = dir.file("visits", std::string(8, '\0'));
    CHECK(add_visit(path) == 1);
    CHECK(add_visit(path) == 2);
    CHECK(add_visit(path) == 3);

    std::uint64_t stored = 0;
    std::ifstream(path, std::ios::binary).read(reinterpret_cast<char*>(&stored), sizeof stored);
    CHECK_MESSAGE(stored == 3, "the new value should be in the file, so map it as MAP_SHARED");
}

TEST_CASE("a file with the wrong size is not a counter") {
    TempDir dir;
    CHECK_THROWS_AS(add_visit(dir.file("short", "123")), std::runtime_error);
    CHECK_THROWS_AS(add_visit(dir.file("empty", "")), std::runtime_error);
}
