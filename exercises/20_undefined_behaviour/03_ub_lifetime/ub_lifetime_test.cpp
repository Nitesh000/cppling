#include "ub_lifetime.hpp"

#include <doctest/doctest.h>

#include <functional>
#include <map>
#include <string>
#include <vector>

TEST_CASE("a greeting outlives the function that made it") {
    auto text = greeting("Wilhelmina Alexandrina von Hohenstein");
    CHECK(text == "Dear Wilhelmina Alexandrina von Hohenstein,");
    CHECK(greeting("Bo") == "Dear Bo,");
}

TEST_CASE("looking up settings") {
    std::map<std::string, std::string> settings{{"colour", "a deep and slightly greenish blue"}};
    const auto& colour = lookup(settings, "colour", "white");
    CHECK(colour == "a deep and slightly greenish blue");

    const auto& font = lookup(settings, "font", "a fallback that is too long for the small buffer");
    CHECK(font == "a fallback that is too long for the small buffer");
}

TEST_CASE("filling up with the first word") {
    std::vector<std::string> words{"supercalifragilisticexpialidocious", "b"};
    fill_with_first(words, 40);
    REQUIRE(words.size() == 40);
    CHECK(words[1] == "b");
    for (std::size_t i = 2; i < words.size(); ++i) {
        CAPTURE(i);
        CHECK(words[i] == "supercalifragilisticexpialidocious");
    }
}

TEST_CASE("reports can be asked for later") {
    std::vector<std::function<std::string()>> reports;
    {
        std::vector<std::string> names{"Anna", "Maximiliane-Charlotte Wolfeschlegel"};
        reports = letter_reports(names);
    }
    REQUIRE(reports.size() == 2);
    CHECK(reports[0]() == "Anna has 4 letters");
    CHECK(reports[1]() == "Maximiliane-Charlotte Wolfeschlegel has 35 letters");
    CHECK(reports[0]() == "Anna has 4 letters");
}
