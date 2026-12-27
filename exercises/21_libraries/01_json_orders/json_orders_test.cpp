#include "json_orders.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>

TEST_CASE("a perfect order") {
    Order order = read_order(R"({"id": 7, "customer": {"name": "Ada"}, "note": "ring twice",
                                 "items": [{"sku": "tea", "amount": 2}, {"sku": "cup", "amount": 1}]})");
    CHECK(order.id == 7);
    CHECK(order.customer == "Ada");
    CHECK(order.note == "ring twice");
    CHECK(order.pieces == 3);
}

TEST_CASE("the note may be null or missing") {
    CHECK(read_order(R"({"id": 1, "customer": {"name": "Bo"}, "note": null, "items": []})").note == "");
    CHECK(read_order(R"({"id": 1, "customer": {"name": "Bo"}, "items": []})").note == "");
}

TEST_CASE("everything that is wrong becomes std::invalid_argument") {
    for (const char* text : {
             "",
             "{\"id\": 7,",
             "[]",
             "42",
             R"({"customer": {"name": "Bo"}, "items": []})",
             R"({"id": "seven", "customer": {"name": "Bo"}, "items": []})",
             R"({"id": 1, "customer": {}, "items": []})",
             R"({"id": 1, "customer": "Bo", "items": []})",
             R"({"id": 1, "customer": {"name": "Bo"}})",
             R"({"id": 1, "customer": {"name": "Bo"}, "items": [{"sku": "tea"}]})",
             R"({"id": 1, "customer": {"name": "Bo"}, "note": 5, "items": []})",
         }) {
        CAPTURE(text);
        CHECK_THROWS_AS(read_order(text), std::invalid_argument);
    }
}

TEST_CASE("the confirmation is correct JSON, whatever the name is") {
    for (std::string name : {"Ada", "Dwayne \"The Rock\" Johnson", "back\\slash", "two\nlines", "Zoë"}) {
        CAPTURE(name);
        std::string text = confirmation({.id = 7, .customer = name, .note = "", .pieces = 3});
        REQUIRE_MESSAGE(nlohmann::json::accept(text), "this is not JSON: " << text);
        auto j = nlohmann::json::parse(text);
        CHECK(j.at("order") == 7);
        CHECK(j.at("message") == "Thank you, " + name + "!");
        CHECK(j.at("pieces") == 3);
    }
}
