#include "plugin_abi.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

struct plugin_state { int number; };

namespace {

int created = 0, destroyed = 0;

plugin_state* create() { ++created; return new plugin_state{1}; }
plugin_state* create_fails() { return nullptr; }
void destroy(plugin_state* s) { ++destroyed; delete s; }

int twice(plugin_state*, const char* in, std::size_t n, char* out, std::size_t cap, std::size_t* len) {
    const std::string r = std::string(in, n) + std::string(in, n);
    *len = r.size();
    if (!r.empty() && cap) std::memcpy(out, r.data(), std::min(cap, r.size()));
    return r.size() > cap ? 1 : 0;
}
int broken(plugin_state*, const char*, std::size_t, char*, std::size_t, std::size_t* len) { *len = 0; return 7; }
const char* name() { return "twice"; }
const char* no_name() { return nullptr; }

plugin_api modern() {
    return {.struct_size = sizeof(plugin_api), .abi_major = PLUGIN_ABI_MAJOR, .create = create, .destroy = destroy, .transform = twice, .name = name};
}

// What the plug-in would give us that was compiled before `name` existed. The
// memory really ends there, so reading any further is an error.
struct OldApi {
    void* memory;
    OldApi() {
        const std::size_t size = offsetof(plugin_api, name);
        plugin_api full = modern();
        full.struct_size = static_cast<std::uint32_t>(size);
        memory = std::malloc(size);
        std::memcpy(memory, &full, size);
    }
    ~OldApi() { std::free(memory); }
    const plugin_api* get() const { return static_cast<const plugin_api*>(memory); }
};

std::string text(std::size_t n) {
    std::string s;
    for (std::size_t i = 0; i < n; ++i) s += static_cast<char>('a' + i % 26);
    return s;
}

}  // namespace

TEST_CASE("the plug-in frees its own memory, once") {
    created = destroyed = 0;
    const auto api = modern();
    {
        Plugin p(&api);
        CHECK(p.transform("ab") == "abab");
    }
    CHECK(created == 1);
    CHECK_MESSAGE(destroyed == 1, "the state must go back through api->destroy");
}

TEST_CASE("nobody can copy a Plugin and free its state twice") {
    CHECK_MESSAGE(!std::is_copy_constructible_v<Plugin>, "a copy would own the same state");
    CHECK_MESSAGE(!std::is_copy_assignable_v<Plugin>, "a copy would own the same state");
}

TEST_CASE("a plug-in that doesn't fit is refused") {
    CHECK_THROWS_AS(Plugin(nullptr), std::runtime_error);
    auto api = modern();
    api.abi_major = 2;
    created = 0;
    CHECK_THROWS_AS((Plugin(&api)), std::runtime_error);
    CHECK_MESSAGE(created == 0, "with another major version, no function may be called");
    api = modern();
    api.create = create_fails;
    CHECK_THROWS_AS((Plugin(&api)), std::runtime_error);
}

TEST_CASE("an old plug-in has no name, but it works") {
    OldApi old;
    Plugin p(old.get());
    CHECK(p.name() == "unnamed");
    CHECK(p.transform("xy") == "xyxy");
}

TEST_CASE("modern plug-ins have a name, or NULL") {
    auto api = modern();
    CHECK(Plugin(&api).name() == "twice");
    api.name = no_name;
    CHECK(Plugin(&api).name() == "unnamed");
}

TEST_CASE("results of any size are fine") {
    const auto api = modern();
    Plugin p(&api);
    for (std::size_t n : {0u, 1u, 31u, 32u, 33u, 500u, 100'000u}) {
        CAPTURE(n);
        const auto s = text(n);
        CHECK((p.transform(s) == s + s));
    }
}

TEST_CASE("an error of the plug-in becomes an exception") {
    auto api = modern();
    api.transform = broken;
    Plugin p(&api);
    CHECK_THROWS_AS(p.transform("x"), std::runtime_error);
}

TEST_CASE("the plug-in side respects the size of the buffer") {
    auto shout = [](const std::string& s) { return s + "!"; };
    std::vector<char> out(3, '.');
    std::size_t length = 0;
    CHECK(transform_safely(shout, "ab", 2, out.data(), out.size(), &length) == 0);
    CHECK(std::string(out.begin(), out.end()) == "ab!");
    CHECK(length == 3);
    length = 0;
    CHECK_MESSAGE(transform_safely(shout, "abcdef", 6, out.data(), out.size(), &length) == 1, "1 says: the buffer is too small");
    CHECK_MESSAGE(length == 7, "the caller must learn how much space it needs");
    CHECK(transform_safely(shout, "", 0, nullptr, 0, &length) == 1);
    CHECK(length == 1);
}

TEST_CASE("no exception crosses the border") {
    char out[4];
    std::size_t length = 0;
    CHECK(transform_safely([](const std::string&) -> std::string { throw std::runtime_error("no"); }, "a", 1, out, 4, &length) == 2);
    CHECK(transform_safely([](const std::string&) -> std::string { throw 1; }, "a", 1, out, 4, &length) == 2);
}
