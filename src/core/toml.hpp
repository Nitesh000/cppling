// A small reader for the part of TOML that the curriculum uses: key = value,
// [[array.of.tables]], strings (all four kinds), integers, booleans, arrays.
#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace cppling::toml {

struct Value;
using Array = std::vector<Value>;
using Table = std::map<std::string, Value, std::less<>>;

struct Value {
    std::variant<std::string, std::int64_t, bool, Array, Table> data;
};

struct ParseError : std::runtime_error {
    ParseError(std::size_t line, const std::string& what)
        : std::runtime_error("line " + std::to_string(line) + ": " + what) {}
};

Table parse(std::string_view text);

// Typed access. A missing key gives the fallback; a wrong type throws.
std::string str(const Table& t, std::string_view key, std::string fallback = "");
std::int64_t integer(const Table& t, std::string_view key, std::int64_t fallback = 0);
bool boolean(const Table& t, std::string_view key, bool fallback = false);
std::vector<std::string> strings(const Table& t, std::string_view key);
std::vector<const Table*> tables(const Table& t, std::string_view key);

}  // namespace cppling::toml
