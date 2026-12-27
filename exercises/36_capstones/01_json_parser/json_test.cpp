#include "json.hpp"

#include <cstdint>
#include <cstdlib>
#include <iterator>
#include <ostream>
#include <string>
#include <vector>

#include "stages.hpp"

using json::Array;
using json::Member;
using json::Object;
using json::parse;
using json::Value;

namespace json {
// So that doctest can show values.
std::ostream& operator<<(std::ostream& out, const Value& v) {
    if (v.is_null()) return out << "null";
    if (v.is_bool()) return out << (v.as_bool() ? "true" : "false");
    if (v.is_number()) return out << v.as_number();
    if (v.is_string()) return out << '"' << v.as_string() << '"';
    if (v.is_array()) return out << "an array of " << v.as_array().size();
    return out << "an object of " << v.as_object().size();
}
}  // namespace json

namespace {

// Where is the error? "ok" if there is none.
std::string error_at(const std::string& text, std::size_t max_depth = 100) {
    try {
        parse(text, max_depth);
        return "ok";
    } catch (const json::ParseError& e) {
        return std::to_string(e.line) + ":" + std::to_string(e.column);
    }
}

double number(const std::string& text) {
    const Value v = parse(text);
    CHECK_MESSAGE(v.is_number(), "this should be a number: " << text);
    return v.is_number() ? v.as_number() : -12345;
}

std::string str(const std::string& text) {
    const Value v = parse(text);
    CHECK_MESSAGE(v.is_string(), "this should be a string: " << text);
    return v.is_string() ? v.as_string() : "(not a string)";
}

}  // namespace

STAGE(1, "null, true, false and numbers") {
    CHECK(parse("null").is_null());
    CHECK(parse("true") == Value(true));
    CHECK(parse("false") == Value(false));
    CHECK(parse(" \t\r\n true \n ") == Value(true));
    CHECK(number("0") == 0);
    CHECK(number("-0") == 0);
    CHECK(number("42") == 42);
    CHECK(number("-17.25") == -17.25);
    CHECK(number("1e3") == 1000);
    CHECK(number("25E-1") == 2.5);
    CHECK(number("0.1") == 0.1);
    CHECK(number("1.7976931348623157e+308") > 1e308);
}

STAGE(1, "texts that are no values are refused") {
    for (const std::string text : {"", "   ", "nul", "nulll", "True", "tru e", "01", "-", "+1", ".5", "1.", "1.e3", "1e", "1e+", "0x10", "--1", "inf", "NaN", "1 2", "true,"}) {
        CAPTURE(text);
        CHECK_THROWS_AS(parse(text), json::ParseError);
    }
    CHECK_THROWS_AS(parse(std::string("1\0", 2)), json::ParseError);
}

STAGE(2, "strings") {
    CHECK(str(R"("")") == "");
    CHECK(str(R"("hello, world")") == "hello, world");
    CHECK(str(R"("[1, 2] // {no}")") == "[1, 2] // {no}");
    CHECK(str(R"("\" \\ \/ \b \f \n \r \t")") == "\" \\ / \b \f \n \r \t");
    CHECK_MESSAGE(str("\"gr\xc3\xbc\xc3\x9f\"") == "gr\xc3\xbc\xc3\x9f", "UTF-8 in the text stays as it is");
}

STAGE(2, "strings with \\u escapes become UTF-8") {
    CHECK(str(R"("\u0041\u007a")") == "Az");
    CHECK(str(R"("\u00fc")") == "\xc3\xbc");
    CHECK(str(R"("\u20AC")") == "\xe2\x82\xac");
    CHECK_MESSAGE(str(R"("\uD83D\uDE00!")") == "\xf0\x9f\x98\x80!", "two halves make one character of 4 bytes");
    CHECK(str(R"("a\u0000b")") == std::string("a\0b", 3));
}

STAGE(2, "broken strings are refused") {
    for (const std::string text : {R"(")", R"("abc)", R"("\")", R"("\x41")", R"("\u12")", R"("\u12G4")", R"("\uD83D")", R"("\uD83Dx")", R"("\uD83D\n")", R"("\uD83D\u0041")", R"("\uDE00")", "\"a\nb\"", "\"\t\"", "'a'"}) {
        CAPTURE(text);
        CHECK_THROWS_AS(parse(text), json::ParseError);
    }
}

STAGE(3, "arrays and objects") {
    CHECK(parse("[]") == Value(Array{}));
    CHECK(parse("{ }") == Value(Object{}));
    CHECK(parse("[1, [true, null] ,\"x\"]") == Value(Array{1, Array{true, nullptr}, "x"}));
    CHECK(parse(R"( { "a" : 1 , "b":{"c":[]} } )") == Value(Object{{"a", 1}, {"b", Object{{"c", Array{}}}}}));
    const Value v = parse(R"({"z":1,"a":2,"m":3})");
    REQUIRE(v.is_object());
    REQUIRE(v.as_object().size() == 3);
    CHECK_MESSAGE(v.as_object()[0].key == "z", "members stay in the order of the text");
}

STAGE(3, "broken arrays and objects are refused") {
    for (const std::string text : {"[", "]", "[1", "[1,", "[1,]", "[,1]", "[1 2]", "[1}", "{", "{1:2}", "{\"a\"}", "{\"a\":}", "{\"a\":1,}", "{\"a\":1 \"b\":2}", "{\"a\" 1}", "{a:1}", "[[]", "{\"a\":1,\"a\":2}"}) {
        CAPTURE(text);
        CHECK_THROWS_AS(parse(text), json::ParseError);
    }
}

STAGE(4, "errors say where") {
    CHECK(error_at("") == "1:1");
    CHECK(error_at("[1,\n 2,\n x]") == "3:2");
    CHECK_MESSAGE(error_at("{\"a\": 1") == "1:8", "the text stops, so the error is right behind it");
    CHECK_MESSAGE(error_at("[true, falze]") == "1:11", "f, a and l were fine");
    CHECK(error_at("[1.x]") == "1:4");
    CHECK(error_at("01") == "1:2");
    CHECK(error_at("[1 2]") == "1:4");
    CHECK(error_at("\n\n\"a\\qb\"") == "3:4");
    CHECK(error_at("\"\\u00z0\"") == "1:6");
    CHECK_MESSAGE(error_at("\"ab\\uD83D\"") == "1:4", "half a pair: the position of its backslash");
    CHECK_MESSAGE(error_at("{\"a\":1,\n \"a\":2}") == "2:2", "a repeated key: the position of its opening quote");
    CHECK_MESSAGE(error_at("[1e999]") == "1:2", "too large for a double: the position of the number");
}

STAGE(4, "errors for nesting that is too deep") {
    CHECK(error_at("[[[]]]", 3) == "ok");
    CHECK(error_at("[[[]]]", 2) == "1:3");
    CHECK(error_at("[{\"a\":[]}]", 2) == "1:7");
    CHECK_MESSAGE(error_at("[[],[],[],[]]", 2) == "ok", "these are next to each other, not inside each other");
    CHECK_MESSAGE(error_at(std::string(1'000'000, '[')) == "1:101", "somebody sends a million brackets");
}

STAGE(5, "writing on one line") {
    CHECK(json::write(Value()) == "null");
    CHECK(json::write(true) == "true");
    CHECK(json::write(42) == "42");
    CHECK(json::write(-0.5) == "-0.5");
    CHECK_MESSAGE(json::write(0.1) == "0.1", "as short as possible");
    CHECK(json::write(Array{}) == "[]");
    CHECK(json::write(Object{}) == "{}");
    CHECK(json::write(Object{{"a", Array{1, "x", nullptr}}, {"b", Object{{"c", false}}}}) == R"({"a":[1,"x",null],"b":{"c":false}})");
    CHECK(json::write("a\"b\\c/\n\r\t\b\f\x01\x1f") == R"("a\"b\\c/\n\r\t\b\f\u0001\u001f")");
    CHECK(json::write("\xc3\xbc") == "\"\xc3\xbc\"");
    CHECK(json::write(Object{{"a\nb", 1}}) == R"({"a\nb":1})");
}

STAGE(5, "writing with an indent") {
    const Value v = Object{{"name", "Ada"}, {"tags", Array{1, 2}}, {"none", Array{}}, {"nothing", Object{}}};
    CHECK(json::write(v, 2) == R"({
  "name": "Ada",
  "tags": [
    1,
    2
  ],
  "none": [],
  "nothing": {}
})");
}

STAGE(5, "writing numbers loses nothing") {
    for (double d : {0.1 + 0.2, 1.0 / 3, 1e300, 5e-324, 123456789012345680.0, -2.2250738585072014e-308}) CHECK(number(json::write(d)) == d);
}

STAGE(6, "finding values with a JSON Pointer") {
    const Value v = parse(R"({"users":[{"name":"Ada"},{"name":"Bob"}],"":1,"a/b":2,"m~n":3,"~1":4,"0":5})");
    REQUIRE(json::find(v, "") == &v);
    auto show = [&](const char* pointer) {
        const Value* found = json::find(v, pointer);
        return found ? json::write(*found) : "nothing";
    };
    CHECK(show("/users/1/name") == "\"Bob\"");
    CHECK(show("/users/0") == R"({"name":"Ada"})");
    CHECK(show("/") == "1");
    CHECK(show("/a~1b") == "2");
    CHECK(show("/m~0n") == "3");
    CHECK_MESSAGE(show("/~01") == "4", "~01 is the key \"~1\": first ~0 becomes ~, and the 1 is just a 1");
    CHECK(show("/0") == "5");
    for (const char* nowhere : {"users", "/users/2", "/users/00", "/users/-1", "/users/x", "/users/", "/users/1/name/x", "/nobody", "/m~n", "/a~"}) CHECK_MESSAGE(show(nowhere) == "nothing", "the pointer was: " << nowhere);
}

STAGE(7, "random documents survive writing and parsing") {
    std::uint64_t state = 1;
    auto random = [&state](std::uint64_t n) {
        state = state * 6364136223846793005ULL + 1442695040888963407ULL;
        return (state >> 33) % n;
    };
    auto text = [&] {
        std::string s;
        for (auto n = random(6); n > 0; --n) s += std::vector<std::string>{"a", "\"", "\\", "\n", "\xc3\xbc", "\x01", "/", "\xf0\x9f\x98\x80"}[random(8)];
        return s;
    };
    auto make = [&](auto& self, int depth) -> Value {
        switch (random(depth > 4 ? 4 : 6)) {
            case 0: return nullptr;
            case 1: return random(2) == 0;
            case 2: return (static_cast<double>(random(1'000'000)) - 500'000) / static_cast<double>(1 + random(1000));
            case 3: return text();
            case 4: {
                Array a;
                for (auto n = random(4); n > 0; --n) a.push_back(self(self, depth + 1));
                return a;
            }
            default: {
                Object o;
                for (auto n = random(4); n > 0; --n) o.push_back({text() + std::to_string(n), self(self, depth + 1)});
                return o;
            }
        }
    };
    for (int i = 0; i < 1000; ++i) {
        const Value v = make(make, 0);
        const std::string compact = json::write(v), pretty = json::write(v, 3);
        CAPTURE(compact);
        REQUIRE(parse(compact) == v);
        REQUIRE(parse(pretty) == v);
    }
}

STAGE(7, "damaged texts give an error, never a crash") {
    const std::string good = R"({"id": 17, "ok": [true, false, null], "text": "a\u00fc\uD83D\uDE00\n", "n": [-1.5e-3, {}], "deep": [[[["x"]]]]})";
    REQUIRE(error_at(good) == "ok");
    for (std::size_t length = 0; length < good.size(); ++length) {
        CAPTURE(length);
        const std::string where = error_at(good.substr(0, length));
        REQUIRE_MESSAGE(where != "ok", "this text was cut off: " << good.substr(0, length));
        if (length < 55 || length > 65)  // in between is the pair, where the backslash counts
            REQUIRE_MESSAGE(where == "1:" + std::to_string(length + 1), "a text that was cut off after " << length << " bytes");
    }
    const char raw[] = "\0\x01\x7f\xff \"\\{}[]:,u0-.eE\n";
    const std::string bytes(raw, sizeof raw - 1);  // it begins with a zero byte
    int refused = 0;
    for (std::size_t i = 0; i < good.size(); ++i)
        for (char c : bytes) {
            std::string text = good;
            text[i] = c;
            refused += error_at(text) != "ok";
            text = good;
            text.insert(i, 1, c);
            refused += error_at(text) != "ok";
        }
    CHECK(refused > 2000);
}
