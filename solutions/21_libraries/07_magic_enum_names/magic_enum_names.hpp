// magic_enum_names: solution
#pragma once

#include <cstddef>
#include <magic_enum/magic_enum.hpp>
#include <optional>
#include <string>
#include <string_view>

enum class OrderStatus { created, paid, packed, sent };
enum class HttpStatus { ok = 200, created = 201, not_found = 404, teapot = 418, unavailable = 503 };

// Next to the enum, so that everybody who uses it gets the right range. Don't
// raise the limit for all enums: each number costs compile time.
template <>
struct magic_enum::customize::enum_range<HttpStatus> {
    static constexpr int min = 200;
    static constexpr int max = 599;
};

template <class E>
std::string name_of(E value) {
    const std::string_view name = magic_enum::enum_name(value);
    // An enum can hold numbers without a name, for example from a newer server.
    if (name.empty()) return "unknown(" + std::to_string(magic_enum::enum_integer(value)) + ")";
    return std::string(name);
}

template <class E>
std::optional<E> parse(std::string_view text) {
    return magic_enum::enum_cast<E>(text, magic_enum::case_insensitive);
}

template <class E>
std::string choices() {
    constexpr auto names = magic_enum::enum_names<E>();
    std::string out;
    for (std::size_t i = 0; i < names.size(); ++i) {
        if (i > 0) out += i + 1 == names.size() ? " or " : ", ";
        out += names[i];
    }
    return out;
}

// One warning: now the names in the code are part of your file format. Renaming
// a value breaks old files. For data that lives long, write the names by hand,
// and let a test check that none is missing.
