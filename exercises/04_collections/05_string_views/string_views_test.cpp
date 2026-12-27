#include "string_views.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <cstdlib>
#include <new>
#include <string>
#include <string_view>

// Every request for memory in this program goes through this function, so the
// tests can count them.
namespace {
int requests = 0;
}

void* operator new(std::size_t size) {
    ++requests;
    if (void* memory = std::malloc(size)) return memory;
    throw std::bad_alloc{};
}
void operator delete(void* memory) noexcept { std::free(memory); }
void operator delete(void* memory, std::size_t) noexcept { std::free(memory); }

namespace {
// Long enough that a std::string needs memory from the system.
constexpr const char* long_path = "home/ada/photos/holiday-in-the-mountains/a-very-long-name-for-a-picture-of-a-cat.jpg";
}  // namespace

TEST_CASE("file_name returns the part after the last slash") {
    CHECK(file_name("photos/2024/cat.jpg") == "cat.jpg");
    CHECK(file_name("cat.jpg") == "cat.jpg");
    CHECK(file_name("photos/") == "");
    CHECK(file_name("") == "");
}

TEST_CASE("has_extension looks only at the file name") {
    CHECK(has_extension("a/cat.jpg", ".jpg"));
    CHECK_FALSE(has_extension("a/cat.jpg", ".png"));
    CHECK_FALSE(has_extension("a.jpg/cat", ".jpg"));
    CHECK_FALSE_MESSAGE(has_extension("a/.jpg", ".jpg"), "a name that is only an extension doesn't count");
}

TEST_CASE("count_word counts matches that don't overlap") {
    CHECK(count_word("tea and more tea", "tea") == 2);
    CHECK(count_word("aaaa", "aa") == 2);
    CHECK(count_word("coffee", "tea") == 0);
    CHECK(count_word("", "tea") == 0);
    CHECK(count_word("tea", "") == 0);
}

TEST_CASE("file_name asks for no memory") {
    const int before = requests;
    const std::size_t length = file_name(long_path).size();
    const int used = requests - before;
    CHECK(length == 43);
    CHECK_MESSAGE(used == 0, "file_name asked for memory ", used, " times. Where is text still copied into a std::string?");
}

TEST_CASE("file_name returns a view into the text it was given") {
    const std::string path = long_path;
    const auto name = file_name(path);
    CHECK_MESSAGE(name.data() == path.data() + path.rfind('/') + 1, "the result is a copy of the text, not a look at the original");
}

TEST_CASE("has_extension asks for no memory") {
    const int before = requests;
    const bool result = has_extension(long_path, ".a-long-extension-that-does-not-fit-into-a-small-string");
    const int used = requests - before;
    CHECK_FALSE(result);
    CHECK_MESSAGE(used == 0, "has_extension asked for memory ", used, " times. Check both parameters and the variable.");
}

TEST_CASE("count_word asks for no memory") {
    const std::string text(200, 'x');
    const int before = requests;
    const int count = count_word(text, "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx");
    const int used = requests - before;
    CHECK(count == 5);
    CHECK_MESSAGE(used == 0, "count_word asked for memory ", used, " times. Remember the variable `rest`.");
}
