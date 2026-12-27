// The public side of the JSON library. You don't edit this file; everything
// declared here without a body is yours to write in json.cpp.
#pragma once

#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace json {

class Value;
struct Member;
using Array = std::vector<Value>;
using Object = std::vector<Member>;  // keeps the order of the text

class Value {
public:
    Value() = default;  // null
    Value(std::nullptr_t) {}
    Value(bool b) : data_(b) {}
    Value(int n) : data_(static_cast<double>(n)) {}
    Value(double n) : data_(n) {}
    Value(const char* s) : data_(std::string(s)) {}
    Value(std::string s) : data_(std::move(s)) {}
    Value(Array a) : data_(std::move(a)) {}
    Value(Object o) : data_(std::move(o)) {}

    bool is_null() const { return std::holds_alternative<std::monostate>(data_); }
    bool is_bool() const { return std::holds_alternative<bool>(data_); }
    bool is_number() const { return std::holds_alternative<double>(data_); }
    bool is_string() const { return std::holds_alternative<std::string>(data_); }
    bool is_array() const { return std::holds_alternative<Array>(data_); }
    bool is_object() const { return std::holds_alternative<Object>(data_); }

    // These throw std::bad_variant_access if the value has another type.
    bool as_bool() const { return std::get<bool>(data_); }
    double as_number() const { return std::get<double>(data_); }
    const std::string& as_string() const { return std::get<std::string>(data_); }
    const Array& as_array() const { return std::get<Array>(data_); }
    const Object& as_object() const { return std::get<Object>(data_); }

    bool operator==(const Value&) const;

private:
    std::variant<std::monostate, bool, double, std::string, Array, Object> data_;
};

struct Member {
    std::string key;
    Value value;
    bool operator==(const Member&) const = default;
};

inline bool Value::operator==(const Value&) const = default;

// Line and column start at 1. The column counts bytes.
class ParseError : public std::runtime_error {
public:
    ParseError(const std::string& what, std::size_t l, std::size_t c)
        : std::runtime_error("line " + std::to_string(l) + ", column " + std::to_string(c) + ": " + what), line(l), column(c) {}
    std::size_t line;
    std::size_t column;
};

// Reads one JSON document. Throws ParseError if the text is anything else.
Value parse(std::string_view text, std::size_t max_depth = 100);

// indent 0: everything on one line, without spaces. Otherwise so many spaces per level.
std::string write(const Value& value, int indent = 0);

// Follows a JSON Pointer such as "/users/0/name". nullptr if it leads nowhere.
const Value* find(const Value& root, std::string_view pointer);

}  // namespace json
