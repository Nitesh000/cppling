#include "plugin_loader.hpp"

#include <dlfcn.h>
#include <doctest/doctest.h>

#include <string>

namespace {
std::string plugin(const std::string& name) { return std::string(PLUGIN_DIR) + "/" + name + ".plugin"; }

bool is_loaded(const std::string& path) {
    void* lib = ::dlopen(path.c_str(), RTLD_NOW | RTLD_NOLOAD);
    if (lib) ::dlclose(lib);
    return lib != nullptr;
}

std::string error_for(const std::string& path) {
    try {
        Plugin p(path);
        return "(no error)";
    } catch (const PluginError& e) {
        return e.what();
    }
}
}  // namespace

TEST_CASE("a plugin is loaded and used") {
    Plugin p(plugin("shout"));
    CHECK(p.name() == "shout");
    CHECK(p.transform("hello") == "HELLO!!!");
    CHECK(p.transform("") == "!!!");
}

TEST_CASE("two plugins live side by side") {
    Plugin a(plugin("shout"));
    Plugin b(plugin("counter"));
    CHECK(a.transform("x") == "X!!!");
    CHECK(b.transform("x") == "1:x");
}

TEST_CASE("each Plugin has its own state, and small results take one call") {
    Plugin a(plugin("counter"));
    Plugin b(plugin("counter"));
    CHECK(a.transform("x") == "1:x");
    CHECK_MESSAGE(a.transform("x") == "2:x", "the plugin counts its calls, and this should be the second one");
    CHECK(b.transform("x") == "1:x");
}

TEST_CASE("long results are complete") {
    Plugin p(plugin("shout"));
    CHECK(p.transform(std::string(10'000, 'a')) == std::string(10'000, 'A') + "!!!");
    CHECK(p.transform(std::string(253, 'a')) == std::string(253, 'A') + "!!!");
    CHECK(p.transform(std::string(254, 'a')) == std::string(254, 'A') + "!!!");
}

TEST_CASE("a missing file is reported with its name") {
    const auto why = error_for(plugin("no_such_plugin"));
    CAPTURE(why);
    CHECK(why.find("no_such_plugin") != std::string::npos);
}

TEST_CASE("a library without plugin_entry is refused and unloaded") {
    CHECK_THROWS_AS(Plugin(plugin("no_entry")), PluginError);
    CHECK_FALSE_MESSAGE(is_loaded(plugin("no_entry")), "the library must be unloaded before the constructor throws");
}

TEST_CASE("a plugin for another version is refused and unloaded") {
    const auto why = error_for(plugin("old_version"));
    CAPTURE(why);
    CHECK(why.find("version") != std::string::npos);
    CHECK(why != plugin("old_version"));
    CHECK_FALSE(is_loaded(plugin("old_version")));
}

TEST_CASE("the state is destroyed and the library unloaded") {
    // Holds the library open, so that we can look into it afterwards.
    void* lib = ::dlopen(plugin("counter").c_str(), RTLD_NOW);
    REQUIRE(lib != nullptr);
    const int* live = static_cast<const int*>(::dlsym(lib, "live_states"));
    REQUIRE(live != nullptr);
    {
        Plugin p(plugin("counter"));
        CHECK(*live == 1);
    }
    CHECK_MESSAGE(*live == 0, "every create needs a destroy");
    ::dlclose(lib);
    CHECK_FALSE_MESSAGE(is_loaded(plugin("counter")), "every dlopen needs a dlclose");
}
