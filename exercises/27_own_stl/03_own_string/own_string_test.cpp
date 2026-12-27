#include "own_string.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <cstring>
#include <functional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace {
bool at_home(const String& s) {
    auto* object = reinterpret_cast<const char*>(&s);
    return !std::less<>{}(s.c_str(), object) && std::less<>{}(s.c_str(), object + sizeof s);
}

std::string text(std::size_t n) {
    std::string t;
    for (std::size_t i = 0; i < n; ++i) t += char('a' + i % 26);
    return t;
}

void expect(const String& s, std::string_view want) {
    CAPTURE(std::string(want));
    CHECK(s.size() == want.size());
    CHECK((s.view() == want));
    CHECK_MESSAGE(std::strlen(s.c_str()) == want.size(), "c_str() must end with a '\\0' right behind the text");
    CHECK(s.capacity() >= s.size());
    if (want.size() <= 15) return;
    CHECK_FALSE(at_home(s));
}
}  // namespace

TEST_CASE("short texts live inside the object") {
    CHECK(sizeof(String) <= 32);
    CHECK_MESSAGE(at_home(String()), "even the empty string goes to the heap");
    CHECK(at_home(String("hello")));
    CHECK_MESSAGE(at_home(String(text(15))), "15 characters and the '\\0' fit into 16 bytes");
    CHECK_FALSE(at_home(String(text(16))));
    CHECK(String("hello").capacity() == 15);
}

TEST_CASE("strings of every length keep their text") {
    for (std::size_t n = 0; n < 40; ++n) expect(String(text(n)), text(n));
    CHECK(String("abc") == String("abc"));
    CHECK_FALSE(String("abc") == String("abd"));
}

TEST_CASE("copies are independent") {
    for (std::size_t n : {1, 15, 16, 30}) {
        String a(text(n));
        String b = a;
        a[0] = 'X';
        a.append("!");
        expect(b, text(n));
        CHECK(at_home(b) == (n <= 15));
    }
}

TEST_CASE("moving takes a heap block over, and copies a short text") {
    CHECK(std::is_nothrow_move_constructible_v<String>);
    String a(text(30));
    const char* block = a.c_str();
    String b = std::move(a);
    CHECK(b.c_str() == block);
    expect(b, text(30));
    expect(a, "");
    a.append("new life");
    expect(a, "new life");
    CHECK(at_home(a));

    String target;
    {
        String shorty("short");
        String moved = std::move(shorty);
        CHECK_MESSAGE(at_home(moved), "does the new string point into the old one?");
        expect(moved, "short");
        expect(shorty, "");
        target = std::move(moved);
    }
    expect(target, "short");
    CHECK(at_home(target));
}

TEST_CASE("assignment works between short and long") {
    for (std::size_t from : {0, 5, 15, 16, 40})
        for (std::size_t to : {0, 5, 15, 16, 40}) {
            CAPTURE(from);
            CAPTURE(to);
            const String source(text(from));
            String target(text(to));
            target = source;
            expect(target, text(from));
            expect(source, text(from));
            const String& same = target;
            target = same;
            expect(target, text(from));
            String other(text(to));
            other = std::move(target);
            expect(other, text(from));
        }
}

TEST_CASE("append crosses the border at 15 characters") {
    String s;
    std::string want;
    for (int i = 0; i < 100; ++i) {
        const char c[] = {char('a' + i % 26), '\0'};
        s.append(c);
        want += c;
        expect(s, want);
        CHECK(at_home(s) == (want.size() <= 15));
    }
    s.append("");
    expect(s, want);
}

TEST_CASE("the capacity doubles") {
    String s;
    std::vector<std::size_t> capacities{s.capacity()};
    for (int i = 0; i < 5000; ++i) {
        s.append("x");
        if (s.capacity() != capacities.back()) capacities.push_back(s.capacity());
    }
    CHECK_MESSAGE(capacities.size() <= 11, "the block was replaced " << capacities.size() - 1 << " times for 5000 characters");
}

TEST_CASE("a string can be appended to itself") {
    for (std::size_t n : {3, 7, 8, 15, 20}) {
        String s(text(n));
        s.append(s.view());
        expect(s, text(n) + text(n));
        s.append(s.view().substr(1, 2));
        expect(s, text(n) + text(n) + text(n).substr(1, 2));
    }
}
