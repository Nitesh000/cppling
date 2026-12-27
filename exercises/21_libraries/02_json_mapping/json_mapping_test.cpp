#include "json_mapping.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>

using nlohmann::json;

TEST_CASE("saving writes every setting under its name") {
    Settings s{.theme = Theme::dark, .volume = 8, .font = "Inter", .windows = {{100, 200}, {300, 400}}};
    CHECK(json::parse(save(s)) == json::parse(R"({"theme": "dark", "volume": 8, "font": "Inter",
        "windows": [{"width": 100, "height": 200}, {"width": 300, "height": 400}]})"));
}

TEST_CASE("an empty font is left out") {
    auto j = json::parse(save(Settings{}));
    CHECK_FALSE(j.contains("font"));
    CHECK(j.value("theme", "missing") == "system");
    CHECK(j.contains("windows"));
}

TEST_CASE("loading brings everything back") {
    for (Theme theme : {Theme::system, Theme::light, Theme::dark}) {
        Settings s{.theme = theme, .volume = 0, .font = "Serif", .windows = {{1, 2}}};
        CHECK(load(save(s)) == s);
    }
    CHECK(load(save(Settings{})) == Settings{});
}

TEST_CASE("missing keys keep their defaults, unknown keys are ignored") {
    CHECK(load("{}") == Settings{});
    Settings s = load(R"({"volume": 7, "invented_in_2040": [1, 2], "windows": [{"width": 5}]})");
    CHECK(s.volume == 7);
    CHECK(s.theme == Theme::system);
    REQUIRE(s.windows.size() == 1);
    CHECK(s.windows[0] == Window{5, 600});
}

TEST_CASE("values that make no sense are refused") {
    CHECK_THROWS_AS(load(R"({"theme": "drak"})"), std::invalid_argument);
    CHECK_THROWS_AS(load(R"({"volume": 11})"), std::invalid_argument);
    CHECK_THROWS_AS(load(R"({"volume": -1})"), std::invalid_argument);
    CHECK(load(R"({"volume": 10})").volume == 10);
    CHECK_THROWS(load(R"({"volume": "loud"})"));
    CHECK_THROWS(load("not json"));
}
