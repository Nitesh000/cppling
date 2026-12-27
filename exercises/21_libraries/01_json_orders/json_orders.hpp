// json_orders: Bug hunt: the order without a note
//
// JSON is how programs on the internet talk. C++ has no JSON in its standard
// library, and most projects use "JSON for Modern C++" by Niels Lohmann:
//
//     #include <nlohmann/json.hpp>
//     auto j = nlohmann::json::parse(R"({"name": "Bo", "tags": ["a", "b"]})");
//     j.at("name").get<std::string>()     // throws if there is no "name"
//     j["name"]                           // for writing; adds a missing key
//     j.value("age", 18)                  // 18 if there is no "age"
//     for (const auto& tag : j.at("tags")) ...
//
//     nlohmann::json out = {{"ok", true}, {"count", 3}};
//     out.dump()                          // {"count":3,"ok":true}
//
// On a `const json`, [] with a missing key is undefined behaviour.
//
// YOUR TASK: this code was only ever tried with perfect orders. Repair it.
// - "note" is optional. A missing note and `null` both mean: empty.
// - Everything else is required. Whatever is wrong with the text, the caller
//   gets a std::invalid_argument. It shouldn't have to know our JSON library.
// - confirmation() must return correct JSON for every name.
//
// Check it:  ./cppling check json_orders
// Stuck?     ./cppling hint json_orders
#pragma once

#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>

struct Order {
    int id = 0;
    std::string customer;
    std::string note;
    int pieces = 0;  // of all items together
};

// {"id": 7, "customer": {"name": "Ada"}, "note": "ring twice",
//  "items": [{"sku": "tea", "amount": 2}, {"sku": "cup", "amount": 1}]}
inline Order read_order(const std::string& text) {
    const nlohmann::json j = nlohmann::json::parse(text);
    Order order;
    order.id = j["id"];
    order.customer = j["customer"]["name"];
    order.note = j["note"];
    for (const auto& item : j["items"]) order.pieces += item["amount"].get<int>();
    return order;
}

// {"order": 7, "message": "Thank you, Ada!", "pieces": 3}
inline std::string confirmation(const Order& order) {
    return "{\"order\": " + std::to_string(order.id) + ", \"message\": \"Thank you, " + order.customer +
           "!\", \"pieces\": " + std::to_string(order.pieces) + "}";
}
