// json_parser: solution
#include "json.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <system_error>

namespace json {
namespace {

bool is_digit(char c) { return c >= '0' && c <= '9'; }  // std::isdigit is undefined for negative chars

class Parser {
public:
    Parser(std::string_view text, std::size_t max_depth) : text_(text), max_depth_(max_depth) {}

    Value document() {
        Value v = value();
        skip_space();
        if (!at_end()) fail("unexpected text after the value");
        return v;
    }

private:
    std::string_view text_;
    std::size_t pos_ = 0;
    std::size_t depth_ = 0;
    std::size_t max_depth_;

    bool at_end() const { return pos_ >= text_.size(); }
    // '\0' at the end means that no caller needs a bounds check of its own. A
    // real zero byte in the text isn't valid anywhere either, so there is no mix-up.
    char peek() const { return at_end() ? '\0' : text_[pos_]; }

    // Line and column are computed only when something is wrong. Counting them
    // for every character would slow down the normal case for nothing.
    [[noreturn]] void fail(const std::string& what, std::size_t at) const {
        const auto before = text_.substr(0, at);
        const auto line = static_cast<std::size_t>(std::ranges::count(before, '\n')) + 1;
        const auto start = before.rfind('\n');
        throw ParseError(what, line, start == std::string_view::npos ? at + 1 : at - start);
    }
    [[noreturn]] void fail(const std::string& what) const { fail(at_end() ? "the text ends too early, " + what : what, pos_); }

    void skip_space() {
        // JSON knows exactly these four. std::isspace accepts more.
        while (peek() == ' ' || peek() == '\t' || peek() == '\n' || peek() == '\r') ++pos_;
    }

    void expect(char c) {
        if (peek() != c || at_end()) fail(std::string("expected '") + c + "'");
        ++pos_;
    }

    Value value() {
        skip_space();
        switch (peek()) {
            case 'n': return word("null", nullptr);
            case 't': return word("true", true);
            case 'f': return word("false", false);
            case '"': return string();
            case '[': return array();
            case '{': return object();
            default:
                if (peek() == '-' || is_digit(peek())) return number();
                fail("expected a value");
        }
    }

    Value word(std::string_view expected, Value result) {
        for (char c : expected) expect(c);  // so the error is at the wrong letter
        return result;
    }

    void digits() {
        if (!is_digit(peek())) fail("expected a digit");
        while (is_digit(peek())) ++pos_;
    }

    Value number() {
        // First check the grammar, then let the library convert. strtod alone
        // accepts "0x10", "inf" and "01", none of which are JSON. And writing
        // your own conversion that rounds correctly is a research topic.
        const std::size_t start = pos_;
        if (peek() == '-') ++pos_;
        if (peek() == '0')
            ++pos_;
        else
            digits();
        if (peek() == '.') {
            ++pos_;
            digits();
        }
        if (peek() == 'e' || peek() == 'E') {
            ++pos_;
            if (peek() == '+' || peek() == '-') ++pos_;
            digits();
        }
        // std::from_chars would be faster and ignore the locale, but libc++
        // got it for floating point only recently.
        const std::string copy(text_.substr(start, pos_ - start));  // strtod needs the '\0'
        const double result = std::strtod(copy.c_str(), nullptr);
        if (!std::isfinite(result)) fail("the number is too large", start);
        return result;
    }

    std::uint32_t hex4() {
        std::uint32_t out = 0;
        for (int i = 0; i < 4; ++i) {
            const char c = peek();
            out *= 16;
            if (is_digit(c))
                out += static_cast<std::uint32_t>(c - '0');
            else if (c >= 'a' && c <= 'f')
                out += static_cast<std::uint32_t>(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F')
                out += static_cast<std::uint32_t>(c - 'A' + 10);
            else
                fail("expected a hexadecimal digit");
            ++pos_;
        }
        return out;
    }

    static void append_utf8(std::string& out, std::uint32_t c) {
        auto byte = [&out](std::uint32_t b) { out += static_cast<char>(static_cast<unsigned char>(b)); };
        if (c < 0x80) {
            byte(c);
        } else if (c < 0x800) {
            byte(0xC0 | c >> 6);
            byte(0x80 | (c & 0x3F));
        } else if (c < 0x10000) {
            byte(0xE0 | c >> 12);
            byte(0x80 | (c >> 6 & 0x3F));
            byte(0x80 | (c & 0x3F));
        } else {
            byte(0xF0 | c >> 18);
            byte(0x80 | (c >> 12 & 0x3F));
            byte(0x80 | (c >> 6 & 0x3F));
            byte(0x80 | (c & 0x3F));
        }
    }

    void unicode_escape(std::string& out, std::size_t backslash) {
        std::uint32_t c = hex4();
        if (c >= 0xDC00 && c <= 0xDFFF) fail("the second half of a pair without the first", backslash);
        if (c >= 0xD800 && c <= 0xDBFF) {
            if (!text_.substr(pos_).starts_with("\\u")) fail("the first half of a pair without the second", backslash);
            pos_ += 2;
            const std::uint32_t low = hex4();
            if (low < 0xDC00 || low > 0xDFFF) fail("the first half of a pair without the second", backslash);
            c = 0x10000 + ((c - 0xD800) << 10) + (low - 0xDC00);
        }
        append_utf8(out, c);
    }

    std::string string() {
        expect('"');
        std::string out;
        while (true) {
            const std::size_t start = pos_;
            if (at_end()) fail("the string has no closing quote");
            const char c = text_[pos_];
            if (static_cast<unsigned char>(c) < 0x20) fail("control characters in a string must be escaped");
            ++pos_;
            if (c == '"') return out;
            if (c != '\\') {
                out += c;
                continue;
            }
            const char e = peek();
            static constexpr std::string_view from = "\"\\/bfnrt", to = "\"\\/\b\f\n\r\t";
            if (e == 'u') {
                ++pos_;
                unicode_escape(out, start);
            } else if (auto i = from.find(e); i != std::string_view::npos && !at_end()) {
                ++pos_;
                out += to[i];
            } else {
                fail("unknown escape");
            }
        }
    }

    // Recursion uses the stack, and a text of a million '[' would use it up.
    // That crash can be triggered by anybody who may send you JSON.
    void enter() {
        if (++depth_ > max_depth_) fail("too deeply nested");
        ++pos_;
        skip_space();
    }

    Value array() {
        enter();
        Array out;
        if (peek() != ']') {
            while (true) {
                out.push_back(value());
                skip_space();
                if (peek() != ',') break;
                ++pos_;
            }
        }
        if (peek() != ']') fail("expected ',' or ']'");
        ++pos_;
        --depth_;
        return out;
    }

    Value object() {
        enter();
        Object out;
        if (peek() != '}') {
            while (true) {
                skip_space();
                const std::size_t start = pos_;
                std::string key = string();
                // Quadratic, which is fine for the usual few dozen keys. For
                // large objects keep a hash set next to the vector.
                if (std::ranges::contains(out, key, &Member::key)) fail("the key \"" + key + "\" appears twice", start);
                skip_space();
                expect(':');
                Value v = value();
                out.push_back({std::move(key), std::move(v)});
                skip_space();
                if (peek() != ',') break;
                ++pos_;
            }
        }
        if (peek() != '}') fail("expected ',' or '}'");
        ++pos_;
        --depth_;
        return out;
    }
};

class Writer {
public:
    explicit Writer(int indent) : indent_(indent) {}

    void value(const Value& v) {
        if (v.is_null()) out += "null";
        if (v.is_bool()) out += v.as_bool() ? "true" : "false";
        if (v.is_number()) number(v.as_number());
        if (v.is_string()) string(v.as_string());
        if (v.is_array())
            list('[', ']', v.as_array(), [this](const Value& item) { value(item); });
        if (v.is_object())
            list('{', '}', v.as_object(), [this](const Member& m) {
                string(m.key);
                out += indent_ ? ": " : ":";
                value(m.value);
            });
    }

    std::string out;

private:
    int indent_;
    int level_ = 0;

    void new_line() {
        if (indent_) out += '\n' + std::string(static_cast<std::size_t>(indent_ * level_), ' ');
    }

    // Arrays and objects differ only in the brackets and in what one item is.
    template <class Items, class WriteItem>
    void list(char open, char close, const Items& items, WriteItem write_item) {
        out += open;
        if (!items.empty()) {
            ++level_;
            bool first = true;
            for (const auto& item : items) {
                if (!first) out += ',';
                first = false;
                new_line();
                write_item(item);
            }
            --level_;
            new_line();
        }
        out += close;
    }

    void number(double n) {
        // JSON has no way to write these. JavaScript also writes null.
        if (!std::isfinite(n)) {
            out += "null";
            return;
        }
        char buffer[32];  // the longest double needs 24 characters
        const auto end = std::to_chars(buffer, buffer + sizeof buffer, n).ptr;  // shortest text that gives n back
        out.append(buffer, end);
    }

    void string(const std::string& s) {
        out += '"';
        for (char c : s) {
            static constexpr std::string_view from = "\"\\\b\f\n\r\t", to = "\"\\bfnrt";
            if (auto i = from.find(c); i != std::string_view::npos) {
                out += '\\';
                out += to[i];
            } else if (static_cast<unsigned char>(c) < 0x20) {
                static constexpr char hex[] = "0123456789abcdef";
                out += "\\u00";
                out += hex[c >> 4];
                out += hex[c & 15];
            } else {
                out += c;  // UTF-8 goes through as it is
            }
        }
        out += '"';
    }
};

}  // namespace

Value parse(std::string_view text, std::size_t max_depth) {
    return Parser(text, max_depth).document();
}

std::string write(const Value& value, int indent) {
    Writer writer(indent);
    writer.value(value);
    return std::move(writer.out);
}

const Value* find(const Value& root, std::string_view pointer) {
    const Value* at = &root;
    while (!pointer.empty()) {
        if (pointer.front() != '/') return nullptr;
        pointer.remove_prefix(1);
        const std::size_t end = std::min(pointer.find('/'), pointer.size());
        const std::string_view part = pointer.substr(0, end);
        pointer.remove_prefix(end);

        if (at->is_array()) {
            std::size_t index = 0;
            const auto [stop, error] = std::from_chars(part.data(), part.data() + part.size(), index);
            const bool leading_zero = part.size() > 1 && part.front() == '0';
            if (error != std::errc{} || stop != part.data() + part.size() || leading_zero || index >= at->as_array().size()) return nullptr;
            at = &at->as_array()[index];
        } else if (at->is_object()) {
            // One pass: replacing first ~1 and then ~0 also works, but the
            // other way round turns "~01" into "/" instead of "~1".
            std::string key;
            for (std::size_t i = 0; i < part.size(); ++i) {
                if (part[i] != '~') {
                    key += part[i];
                } else {
                    if (++i == part.size() || (part[i] != '0' && part[i] != '1')) return nullptr;
                    key += part[i] == '0' ? '~' : '/';
                }
            }
            const auto& members = at->as_object();
            const auto it = std::ranges::find(members, key, &Member::key);
            if (it == members.end()) return nullptr;
            at = &it->value;
        } else {
            return nullptr;
        }
    }
    return at;
}

}  // namespace json
