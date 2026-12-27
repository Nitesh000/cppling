#include "semver_changelog.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <string>
#include <vector>

static std::string round_trip(const std::string& s) {
    auto v = parse(s);
    return v ? v->text() : "not a version";
}
static std::string next(const std::string& v, const std::vector<std::string>& commits) {
    auto p = parse(v);
    REQUIRE_MESSAGE(p.has_value(), "parse has to work first");
    auto r = release(*p, commits);
    return r ? r->version.text() : "no release";
}

TEST_CASE("good versions") {
    for (std::string v : {"0.0.0", "1.2.3", "10.20.30", "1.0.0-rc.1", "1.0.0-alpha", "1.0.0-x-y.0.z9", "1.0.0--"}) CHECK(round_trip(v) == v);
}

TEST_CASE("bad versions") {
    for (std::string v : {"", "1", "1.2", "1.2.3.4", "v1.2.3", "01.2.3", "1.02.3", "1.2.3 ", "1.2.x", "-1.2.3", "1.2.3-", "1.2.3-a..b", "1.2.3-01",
                          "1.2.3-a_b", "1.2.3-a.", "1,2,3"}) {
        CAPTURE(v);
        CHECK(round_trip(v) == "not a version");
    }
}

TEST_CASE("each version is less than all that follow") {
    const std::vector<std::string> sorted{"0.9.10", "1.0.0-1",         "1.0.0-2",       "1.0.0-10",    "1.0.0-alpha", "1.0.0-alpha.1", "1.0.0-alpha.beta",
                                          "1.0.0-beta", "1.0.0-beta.2", "1.0.0-beta.11", "1.0.0-rc.1", "1.0.0",       "1.0.2",         "1.0.10",
                                          "1.2.0",      "1.10.0",       "2.0.0-rc",      "2.0.0"};
    for (std::size_t i = 0; i < sorted.size(); ++i)
        for (std::size_t j = 0; j < sorted.size(); ++j) {
            auto a = parse(sorted[i]), b = parse(sorted[j]);
            REQUIRE(a.has_value());
            REQUIRE(b.has_value());
            CAPTURE(sorted[i]);
            CAPTURE(sorted[j]);
            CHECK((*a < *b) == (i < j));
            CHECK((*a == *b) == (i == j));
        }
}

TEST_CASE("the strongest change decides") {
    CHECK(next("1.4.2", {"fix: a"}) == "1.4.3");
    CHECK(next("1.4.2", {"perf: a"}) == "1.4.3");
    CHECK(next("1.4.2", {"fix: a", "feat: b", "docs: c"}) == "1.5.0");
    CHECK(next("1.4.2", {"feat: b", "fix(io)!: a"}) == "2.0.0");
    CHECK_MESSAGE(next("1.4.2", {"chore!: needs C++23 now"}) == "2.0.0", "every type can be breaking");
}

TEST_CASE("before 1.0.0 nothing is promised yet") {
    CHECK(next("0.4.2", {"feat!: new names"}) == "0.5.0");
    CHECK(next("0.4.2", {"feat: a"}) == "0.5.0");
    CHECK(next("0.4.2", {"fix: a"}) == "0.4.3");
}

TEST_CASE("a pre-release becomes the real release") {
    CHECK(next("2.0.0-rc.3", {"fix: a"}) == "2.0.0");
    CHECK(next("2.0.0-rc.3", {"feat!: a"}) == "2.0.0");
    CHECK(next("2.0.0-rc.3", {"docs: a"}) == "no release");
}

TEST_CASE("without a relevant commit there is no release") {
    CHECK(next("1.0.0", {}) == "no release");
    CHECK(next("1.0.0", {"docs: a", "chore(ci): b", "Fixed stuff", "feature: x", "feat:no space", "feat : x", "feat: "}) == "no release");
}

TEST_CASE("the changelog") {
    auto v = parse("1.4.2");
    REQUIRE(v.has_value());
    auto r = release(*v, {"feat(parser): read hexadecimal numbers", "docs: typing mistake", "fix: don't crash: ever", "feat!: remove open_file",
                          "perf(io): read in blocks", "feat: write JSON"});
    REQUIRE(r.has_value());
    CHECK(r->changelog ==
          "## 2.0.0\n\n"
          "### Breaking changes\n- remove open_file\n\n"
          "### Features\n- parser: read hexadecimal numbers\n- write JSON\n\n"
          "### Fixes\n- don't crash: ever\n- io: read in blocks\n");
    r = release(*v, {"fix: a"});
    REQUIRE(r.has_value());
    CHECK(r->changelog == "## 1.4.3\n\n### Fixes\n- a\n");
}
