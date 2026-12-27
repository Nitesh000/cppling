#include "module_boundaries.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

static const Rules rules{{"orders", {"payments", "shared"}}, {"payments", {"shared"}}, {"shared", {}}};

static std::string lines(const std::vector<std::string>& v) {
    std::string out;
    for (auto& s : v) out += s + "\n";
    return out;
}

TEST_CASE("allowed includes are fine") {
    CHECK(lines(check_includes(rules, {{"modules/orders/order.cpp",
                                        "#include \"modules/orders/internal/tax.hpp\"\n#include \"modules/payments/api.hpp\"\n"
                                        "#include <modules/billing/api.hpp>\n#include \"third_party/json.hpp\"\nint x;\n"}})) == "");
    CHECK(lines(check_includes(rules, {})) == "");
}

TEST_CASE("a module that isn't in the rules must not be used") {
    CHECK(lines(check_includes(rules, {{"modules/payments/pay.cpp", "#include <vector>\n\n#include \"modules/orders/api.hpp\""}})) ==
          "modules/payments/pay.cpp:3: payments must not use orders\n");
}

TEST_CASE("internal headers are private, also for allowed modules") {
    CHECK(lines(check_includes(rules, {{"modules/orders/a.cpp", "#include \"modules/payments/internal/iban.hpp\"\n"}})) ==
          "modules/orders/a.cpp:1: internal/iban.hpp is private to payments\n");
    CHECK(lines(check_includes(rules, {{"modules/orders/a.cpp", "#include \"modules/payments/internals.hpp\"\n"}})) == "");
}

TEST_CASE("one message for each line, the more important one") {
    CHECK(lines(check_includes(rules, {{"modules/shared/a.hpp", "#include \"modules/orders/internal/tax.hpp\"\n"}})) ==
          "modules/shared/a.hpp:1: shared must not use orders\n");
}

TEST_CASE("spaces don't fool the guard, and comments don't wake it up") {
    CHECK(lines(check_includes(rules, {{"modules/shared/a.hpp",
                                        "  #  include   \"modules/orders/api.hpp\"\n"
                                        "// #include \"modules/orders/api.hpp\"\n"
                                        "auto s = \"#include\";\n"
                                        "#include\"modules/payments/api.hpp\"\n"}})) ==
          "modules/shared/a.hpp:1: shared must not use orders\nmodules/shared/a.hpp:4: shared must not use payments\n");
}

TEST_CASE("a module without rules may use nothing but itself") {
    CHECK(lines(check_includes(rules, {{"modules/new/n.cpp", "#include \"modules/new/n.hpp\"\n#include \"modules/shared/a.hpp\"\n"}})) ==
          "modules/new/n.cpp:2: new must not use shared\n");
}

TEST_CASE("files outside of modules are free, main has to see everything") {
    CHECK(lines(check_includes(rules, {{"src/main.cpp", "#include \"modules/orders/api.hpp\"\n#include \"modules/orders/internal/tax.hpp\"\n"}})) == "");
}

TEST_CASE("problems are sorted by file, then by line") {
    std::string many;
    for (int i = 0; i < 11; ++i) many += "#include \"modules/orders/api.hpp\"\n";
    auto out = check_includes(rules, {{"modules/shared/b.cpp", "#include \"modules/orders/api.hpp\"\n"}, {"modules/shared/a.cpp", many}});
    REQUIRE(out.size() == 12);
    CHECK(out[1] == "modules/shared/a.cpp:2: shared must not use orders");
    CHECK(out[9] == "modules/shared/a.cpp:10: shared must not use orders");
    CHECK(out[11] == "modules/shared/b.cpp:1: shared must not use orders");
}

static void check_real_cycle(const Rules& r) {
    auto c = find_cycle(r);
    CAPTURE(lines(c));
    REQUIRE_MESSAGE(c.size() >= 2, "there is a circle, but it wasn't found");
    CHECK(c.front() == c.back());
    for (std::size_t i = 0; i + 1 < c.size(); ++i) {
        CAPTURE(c[i]);
        REQUIRE(r.contains(c[i]));
        CHECK_MESSAGE(r.at(c[i]).contains(c[i + 1]), "each module must be allowed to use the next one");
    }
    std::vector<std::string> inner(c.begin(), c.end() - 1);
    CHECK_MESSAGE(*std::ranges::min_element(inner) == c.front(), "start with the alphabetically smallest module");
    std::ranges::sort(inner);
    CHECK_MESSAGE(std::ranges::adjacent_find(inner) == inner.end(), "no module may appear twice inside of the circle");
}

TEST_CASE("clean rules have no circle") {
    CHECK(find_cycle(rules).empty());
    CHECK(find_cycle({}).empty());
    // Two ways to the same module are a diamond, not a circle.
    CHECK(find_cycle({{"a", {"b", "c"}}, {"b", {"d"}}, {"c", {"d"}}, {"d", {}}}).empty());
    CHECK_MESSAGE(find_cycle({{"a", {"zlib"}}}).empty(), "zlib has no rules of its own, that is fine");
}

TEST_CASE("circles are found") {
    check_real_cycle({{"a", {"b"}}, {"b", {"a"}}});
    check_real_cycle({{"a", {"c"}}, {"b", {"a"}}, {"c", {"b"}}});
    check_real_cycle({{"a", {"x"}}, {"x", {"m"}}, {"m", {"p", "k"}}, {"k", {"x"}}, {"p", {}}});
    check_real_cycle({{"me", {"me"}}});
}

TEST_CASE("many ways through the graph don't take forever") {
    // 40 layers of two modules: more than a million million paths.
    Rules r;
    for (int i = 0; i < 40; ++i)
        for (const char* side : {"l", "r"})
            r[side + std::to_string(i)] = {"l" + std::to_string(i + 1), "r" + std::to_string(i + 1)};
    CHECK(find_cycle(r).empty());
}
