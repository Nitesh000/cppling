// magic_enum_names: No more endless switches
//
// C++ can't print the name of an enum value. So people write a switch for every
// enum, and forget it when a value is added. (C++26 has reflection for this.)
// Until then the library magic_enum helps, with a trick: compilers put the names
// into __PRETTY_FUNCTION__, and the library reads them there, at compile time.
//
//     enum class Fruit { apple, pear };
//     magic_enum::enum_name(Fruit::pear)          // "pear", or "" if unknown
//     magic_enum::enum_cast<Fruit>("apple")       // std::optional<Fruit>
//     magic_enum::enum_values<Fruit>()            // std::array of all values
//     magic_enum::enum_cast<Fruit>(text, magic_enum::case_insensitive)
//
// It has to try all numbers, so it only looks at -128 to 127. For an enum with
// larger values you raise the limit:
//
//     template <>
//     struct magic_enum::customize::enum_range<Money> {
//         static constexpr int min = 0;
//         static constexpr int max = 1000;
//     };
//
// YOUR TASK: refactor the three functions, so that they work for EVERY enum,
// without listing any names. HttpStatus must work as well.
//
// Check it:  ./cppling check magic_enum_names
// Stuck?     ./cppling hint magic_enum_names
#pragma once

#include <magic_enum/magic_enum.hpp>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>

enum class OrderStatus { created, paid, packed, sent };
enum class HttpStatus { ok = 200, created = 201, not_found = 404, teapot = 418, unavailable = 503 };

// "paid". For a number that has no name: "unknown(17)".
template <class E>
std::string name_of(E value) {
    if constexpr (std::is_same_v<E, OrderStatus>) {
        switch (value) {
            case OrderStatus::created: return "created";
            case OrderStatus::paid: return "paid";
            case OrderStatus::sent: return "sent";
            default: break;
        }
    }
    return "unknown(" + std::to_string(static_cast<int>(value)) + ")";
}

// The other way round. Upper and lower case don't matter.
template <class E>
std::optional<E> parse(std::string_view text) {
    if constexpr (std::is_same_v<E, OrderStatus>) {
        if (text == "created") return OrderStatus::created;
        if (text == "paid") return OrderStatus::paid;
        if (text == "sent") return OrderStatus::sent;
    }
    return std::nullopt;
}

// All names for an error message: "created, paid, packed or sent".
template <class E>
std::string choices() {
    return "created, paid or sent";
}
