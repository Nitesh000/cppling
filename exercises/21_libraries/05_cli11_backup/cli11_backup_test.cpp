#include "cli11_backup.hpp"

#include <doctest/doctest.h>

#include <string>
#include <vector>

namespace {

ParseResult run(std::vector<const char*> args) {
    args.insert(args.begin(), "backup");
    return parse_args(static_cast<int>(args.size()), args.data());
}

using Words = std::vector<std::string>;

}  // namespace

TEST_CASE("only what is required") {
    auto r = run({"docs", "--target", "/mnt/usb"});
    REQUIRE_MESSAGE(r.options.has_value(), "refused: " << r.output);
    CHECK(r.options->sources == Words{"docs"});
    CHECK(r.options->target == "/mnt/usb");
    CHECK(r.options->level == 6);
    CHECK(r.options->excludes.empty());
    CHECK_FALSE(r.options->dry_run);
    CHECK(r.options->verbosity == 0);
}

TEST_CASE("everything at once, with short names") {
    auto r = run({"-nvv", "-l9", "-x", "*.tmp", "docs", "music", "-t", "/mnt/usb", "-x", "cache"});
    REQUIRE_MESSAGE(r.options.has_value(), "refused: " << r.output);
    CHECK_MESSAGE((r.options->excludes == Words{"*.tmp", "cache"}), "each -x takes exactly one pattern");
    CHECK(r.options->sources == Words{"docs", "music"});
    CHECK(r.options->level == 9);
    CHECK(r.options->dry_run);
    CHECK(r.options->verbosity == 2);
}

TEST_CASE("long names, also with an equals sign") {
    auto r = run({"--level=1", "--dry-run", "--verbose", "--exclude=a", "--target=/x", "docs"});
    REQUIRE_MESSAGE(r.options.has_value(), "refused: " << r.output);
    CHECK(r.options->level == 1);
    CHECK(r.options->excludes == Words{"a"});
    CHECK(r.options->verbosity == 1);
}

TEST_CASE("mistakes end with an error code and a message that helps") {
    struct Mistake {
        std::vector<const char*> args;
        std::string mentions;
    };
    for (const auto& [args, mentions] : std::vector<Mistake>{
             {{"docs"}, "--target"},
             {{"-t", "/x"}, "source"},
             {{"docs", "-t", "/x", "--level", "10"}, "--level"},
             {{"docs", "-t", "/x", "--level", "much"}, "--level"},
             {{"docs", "-t", "/x", "--turbo"}, "--turbo"},
         }) {
        CAPTURE(mentions);
        auto r = run(args);
        CHECK_FALSE(r.options.has_value());
        CHECK(r.exit_code != 0);
        CHECK_MESSAGE(r.output.find(mentions) != std::string::npos, "the output is: " << r.output);
    }
}

TEST_CASE("--help is no mistake") {
    auto r = run({"--help"});
    CHECK_FALSE(r.options.has_value());
    CHECK(r.exit_code == 0);
    for (const char* word : {"source", "--target", "--level", "--exclude", "--dry-run", "--verbose"}) {
        CAPTURE(word);
        CHECK(r.output.find(word) != std::string::npos);
    }
}
