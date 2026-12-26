#include "core/toml.hpp"

#include <algorithm>

namespace cppling::toml {
namespace {

class Parser {
public:
    explicit Parser(std::string_view text) : text_(text) {}

    Table run() {
        Table root;
        Table* current = &root;
        while (true) {
            skip_blank();
            if (at_end()) break;
            if (peek() == '[') {
                current = &header(root);
            } else {
                std::string key = parse_key();
                skip_spaces();
                expect('=');
                skip_spaces();
                if (current->contains(key)) fail("duplicate key '" + key + "'");
                (*current)[key] = value();
            }
            end_of_line();
        }
        return root;
    }

private:
    std::string_view text_;
    std::size_t pos_ = 0;

    [[noreturn]] void fail(const std::string& what) const {
        auto line = 1 + std::ranges::count(text_.substr(0, std::min(pos_, text_.size())), '\n');
        throw ParseError(static_cast<std::size_t>(line), what);
    }
    bool at_end() const { return pos_ >= text_.size(); }
    char peek(std::size_t n = 0) const { return pos_ + n < text_.size() ? text_[pos_ + n] : '\0'; }
    bool looking_at(std::string_view s) const { return text_.substr(pos_).starts_with(s); }
    void expect(char c) {
        if (peek() != c) fail(std::string("expected '") + c + "'");
        ++pos_;
    }
    void skip_spaces() {
        while (peek() == ' ' || peek() == '\t') ++pos_;
    }
    void skip_comment() {
        if (peek() == '#')
            while (!at_end() && peek() != '\n') ++pos_;
    }
    void skip_blank() {
        while (!at_end()) {
            skip_spaces();
            skip_comment();
            if (peek() != '\n' && peek() != '\r') return;
            ++pos_;
        }
    }
    void end_of_line() {
        skip_spaces();
        skip_comment();
        if (peek() == '\r') ++pos_;
        if (!at_end() && peek() != '\n') fail("unexpected text after the value");
    }

    std::string parse_key() {
        auto start = pos_;
        while (std::isalnum(static_cast<unsigned char>(peek())) || peek() == '_' || peek() == '-') ++pos_;
        if (pos_ == start) fail("expected a key");
        return std::string(text_.substr(start, pos_ - start));
    }

    // [[a]] adds a table to the array a. [[a.b]] adds one to b inside the
    // last table of a. [a] opens a plain table.
    Table& header(Table& root) {
        ++pos_;
        bool array = peek() == '[';
        if (array) ++pos_;
        std::vector<std::string> path{parse_key()};
        while (peek() == '.') {
            ++pos_;
            path.push_back(parse_key());
        }
        expect(']');
        if (array) expect(']');
        Table* t = &root;
        for (std::size_t i = 0; i + 1 < path.size(); ++i) {
            auto it = t->find(path[i]);
            if (it == t->end()) fail("unknown table '" + path[i] + "'");
            if (auto* arr = std::get_if<Array>(&it->second.data); arr && !arr->empty())
                t = &std::get<Table>(arr->back().data);
            else
                t = &std::get<Table>(it->second.data);
        }
        Value& slot = (*t)[path.back()];
        if (!array) {
            slot.data = Table{};
            return std::get<Table>(slot.data);
        }
        if (!std::holds_alternative<Array>(slot.data)) slot.data = Array{};
        auto& arr = std::get<Array>(slot.data);
        arr.push_back(Value{Table{}});
        return std::get<Table>(arr.back().data);
    }

    Value value() {
        char c = peek();
        if (c == '"' || c == '\'') return Value{string()};
        if (c == '[') return Value{array()};
        if (looking_at("true")) return pos_ += 4, Value{true};
        if (looking_at("false")) return pos_ += 5, Value{false};
        if (c == '-' || std::isdigit(static_cast<unsigned char>(c))) {
            auto start = pos_++;
            while (std::isdigit(static_cast<unsigned char>(peek()))) ++pos_;
            return Value{static_cast<std::int64_t>(std::stoll(std::string(text_.substr(start, pos_ - start))))};
        }
        fail("expected a value");
    }

    Array array() {
        Array out;
        expect('[');
        while (true) {
            skip_blank();
            if (peek() == ']') break;
            out.push_back(value());
            skip_blank();
            if (peek() == ',') {
                ++pos_;
            } else if (peek() != ']') {
                fail("expected ',' or ']' in the array");
            }
        }
        ++pos_;
        return out;
    }

    std::string string() {
        const char quote = peek();
        const std::string triple(3, quote);
        const bool multi = looking_at(triple);
        pos_ += multi ? 3 : 1;
        if (multi) {
            if (peek() == '\r') ++pos_;
            if (peek() == '\n') ++pos_;  // the first newline is not part of the text
        }
        std::string out;
        while (true) {
            if (at_end()) fail("this string never ends");
            if (multi ? looking_at(triple) : peek() == quote) break;
            char c = text_[pos_++];
            if (!multi && c == '\n') fail("this string is not closed on its line");
            if (c == '\\' && quote == '"')
                escape(out, multi);
            else
                out += c;
        }
        pos_ += multi ? 3 : 1;
        // TOML allows up to two quotes right before the closing three.
        while (multi && peek() == quote) out += text_[pos_++];
        return out;
    }

    void escape(std::string& out, bool multi) {
        char c = peek();
        ++pos_;
        switch (c) {
            case 'n': out += '\n'; break;
            case 't': out += '\t'; break;
            case 'r': out += '\r'; break;
            case 'e': out += '\x1b'; break;
            case '"': out += '"'; break;
            case '\\': out += '\\'; break;
            case '\n':
                if (!multi) fail("bad escape");
                while (std::isspace(static_cast<unsigned char>(peek()))) ++pos_;
                break;
            default: fail(std::string("unknown escape \\") + c + " (use '...' or '''...''' for literal text)");
        }
    }
};

template <class T>
const T* get(const Table& t, std::string_view key, const char* type) {
    auto it = t.find(key);
    if (it == t.end()) return nullptr;
    if (auto* v = std::get_if<T>(&it->second.data)) return v;
    throw std::runtime_error("'" + std::string(key) + "' should be " + type);
}

}  // namespace

Table parse(std::string_view text) { return Parser(text).run(); }

std::string str(const Table& t, std::string_view key, std::string fallback) {
    auto* v = get<std::string>(t, key, "a string");
    return v ? *v : fallback;
}
std::int64_t integer(const Table& t, std::string_view key, std::int64_t fallback) {
    auto* v = get<std::int64_t>(t, key, "a number");
    return v ? *v : fallback;
}
bool boolean(const Table& t, std::string_view key, bool fallback) {
    auto* v = get<bool>(t, key, "true or false");
    return v ? *v : fallback;
}
std::vector<std::string> strings(const Table& t, std::string_view key) {
    std::vector<std::string> out;
    if (auto* v = get<Array>(t, key, "a list"))
        for (auto& e : *v) {
            auto* s = std::get_if<std::string>(&e.data);
            if (!s) throw std::runtime_error("'" + std::string(key) + "' should hold strings");
            out.push_back(*s);
        }
    return out;
}
std::vector<const Table*> tables(const Table& t, std::string_view key) {
    std::vector<const Table*> out;
    if (auto* v = get<Array>(t, key, "a list of tables"))
        for (auto& e : *v) out.push_back(&std::get<Table>(e.data));
    return out;
}

}  // namespace cppling::toml
