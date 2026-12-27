// specialization: solution

#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>

template <typename T>
struct JsonWriter {
    static std::string write(const T&) { return "<unknown type>"; }
};
// In real code, the general version would better be missing: only
// `template <typename T> struct JsonWriter;`. A forgotten type is then a
// compile error and not a surprise in the output. std::hash works that way.

template <typename T>
std::string to_json(const T& value) {
    return JsonWriter<T>::write(value);
}

// Full specializations: no parameters are left, so the first line is empty.
template <>
struct JsonWriter<int> {
    static std::string write(int value) { return std::to_string(value); }
};

template <>
struct JsonWriter<bool> {
    static std::string write(bool value) { return value ? "true" : "false"; }
};

template <>
struct JsonWriter<std::string> {
    static std::string write(const std::string& value) {
        std::string out = "\"";
        for (char c : value) {
            if (c == '"' || c == '\\') out += '\\';
            out += c;
        }
        return out + "\"";
    }
};

// Partial specializations: T is still open. to_json(item) finds the right
// writer for the elements, and that is all it takes for nested types.
template <typename T>
struct JsonWriter<std::vector<T>> {
    static std::string write(const std::vector<T>& values) {
        std::string out = "[";
        // `const T&`, not `const auto&`: std::vector<bool> packs its values
        // into bits and hands out helper objects, for which no writer exists.
        // Naming the type T converts them to a real bool.
        for (const T& item : values) {
            if (out.size() > 1) out += ',';
            out += to_json(item);
        }
        return out + "]";
    }
};

template <typename T>
struct JsonWriter<std::optional<T>> {
    static std::string write(const std::optional<T>& value) { return value ? to_json(*value) : "null"; }
};

template <typename T>
struct JsonWriter<std::map<std::string, T>> {
    static std::string write(const std::map<std::string, T>& object) {
        std::string out = "{";
        for (const auto& [key, value] : object) {
            if (out.size() > 1) out += ',';
            out += to_json(key) + ":" + to_json(value);
        }
        return out + "}";
    }
};
