// json_orders: solution
#pragma once

#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>

struct Order {
    int id = 0;
    std::string customer;
    std::string note;
    int pieces = 0;
};

inline Order read_order(const std::string& text) {
    // All exceptions of the library derive from json::exception: broken text
    // (parse_error), a missing key (out_of_range), a wrong type (type_error).
    // Their messages are good, so we pass them on.
    try {
        const auto j = nlohmann::json::parse(text);
        Order order;
        // Rule of thumb: at() for reading, [] for writing.
        order.id = j.at("id").get<int>();
        order.customer = j.at("customer").at("name").get<std::string>();
        // j.value("note", "") would handle a missing note, but not null: the
        // key is there then, and its value isn't a string.
        if (auto note = j.find("note"); note != j.end() && !note->is_null()) order.note = note->get<std::string>();
        for (const auto& item : j.at("items")) order.pieces += item.at("amount").get<int>();
        return order;
    } catch (const nlohmann::json::exception& e) {
        throw std::invalid_argument(std::string("bad order: ") + e.what());
    }
}

// Never glue JSON together by hand. The library knows which characters need a
// backslash. With hand-made text, a customer could even smuggle in own fields.
inline std::string confirmation(const Order& order) {
    nlohmann::json j = {
        {"order", order.id},
        {"message", "Thank you, " + order.customer + "!"},
        {"pieces", order.pieces},
    };
    return j.dump();
}
