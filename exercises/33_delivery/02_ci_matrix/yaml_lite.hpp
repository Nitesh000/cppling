// A small reader for the part of YAML that workflow files use: maps, lists,
// [inline, lists], texts, and blocks that begin with |. Not part of the task.
#pragma once

#include <cstddef>
#include <fstream>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

struct Yaml {
    enum class Kind { Missing, Text, List, Map } kind = Kind::Missing;
    std::string text;
    std::vector<Yaml> list;
    std::vector<std::pair<std::string, Yaml>> map;

    explicit operator bool() const { return kind != Kind::Missing; }
    // A missing key gives an empty Yaml, so lookups can be chained.
    const Yaml& operator[](const std::string& key) const {
        static const Yaml missing;
        for (auto& [k, v] : map)
            if (k == key) return v;
        return missing;
    }
};

class YamlReader {
public:
    static Yaml file(const std::string& path) {
        std::ifstream in(path);
        if (!in) throw std::runtime_error("can't open " + path);
        YamlReader r;
        std::string line;
        for (int n = 1; std::getline(in, line); ++n) r.lines_.push_back({0, line, n});
        for (auto& l : r.lines_) {
            while (!l.text.empty() && (l.text.back() == ' ' || l.text.back() == '\r')) l.text.pop_back();
            const auto indent = l.text.find_first_not_of(' ');
            l.blank = indent == std::string::npos || l.text[indent] == '#';
            l.indent = l.blank ? 0 : indent;
            if (!l.blank && l.text[indent] == '\t') fail(l, "use spaces, YAML doesn't allow tabs here");
        }
        r.skip();
        if (r.at_ == r.lines_.size()) return {};
        Yaml y = r.node(r.lines_[r.at_].indent);
        r.skip();
        if (r.at_ < r.lines_.size()) fail(r.lines_[r.at_], "the indentation doesn't fit to the lines above");
        return y;
    }

private:
    struct Line {
        std::size_t indent;
        std::string text;
        int number;
        bool blank = false;
    };

    [[noreturn]] static void fail(const Line& l, const std::string& why) {
        throw std::runtime_error("line " + std::to_string(l.number) + ": " + why + ": " + l.text);
    }
    void skip() {
        while (at_ < lines_.size() && lines_[at_].blank) ++at_;
    }
    static std::string strip(std::string s) {
        // Cuts off a comment, but not inside of quotes.
        char quote = 0;
        for (std::size_t i = 0; i < s.size(); ++i) {
            if (quote) quote = s[i] == quote ? 0 : quote;
            else if (s[i] == '"' || s[i] == '\'') quote = s[i];
            else if (s[i] == '#' && (i == 0 || s[i - 1] == ' ')) { s.resize(i); break; }
        }
        const auto b = s.find_first_not_of(' ');
        if (b == std::string::npos) return "";
        return s.substr(b, s.find_last_not_of(' ') - b + 1);
    }
    static std::string unquote(const std::string& s) {
        if (s.size() >= 2 && (s[0] == '"' || s[0] == '\'') && s.back() == s[0]) return s.substr(1, s.size() - 2);
        return s;
    }
    static std::size_t colon(const std::string& s) {
        char quote = 0;
        for (std::size_t i = 0; i < s.size(); ++i) {
            if (quote) quote = s[i] == quote ? 0 : quote;
            else if ((s[i] == '"' || s[i] == '\'') && i == 0) quote = s[i];
            else if (s[i] == ':' && (i + 1 == s.size() || s[i + 1] == ' ')) return i;
        }
        return std::string::npos;
    }
    static Yaml scalar(const std::string& s) {
        Yaml y;
        if (s.size() >= 2 && s[0] == '[' && s.back() == ']') {
            y.kind = Yaml::Kind::List;
            std::string item;
            for (char c : s.substr(1, s.size() - 2) + ",") {
                if (c != ',') { item += c; continue; }
                if (!strip(item).empty()) y.list.push_back(scalar(strip(item)));
                item.clear();
            }
            return y;
        }
        y.kind = Yaml::Kind::Text;
        y.text = unquote(s);
        return y;
    }

    Yaml value(const std::string& rest, std::size_t parent, bool in_map) {
        if (rest.starts_with("|") || rest.starts_with(">")) {
            Yaml y;
            y.kind = Yaml::Kind::Text;
            while (at_ < lines_.size()) {
                auto& t = lines_[at_].text;
                const auto i = t.find_first_not_of(' ');
                if (i != std::string::npos && i <= parent) break;
                y.text += (i == std::string::npos ? "" : t.substr(i)) + "\n";
                ++at_;
            }
            return y;
        }
        if (!rest.empty()) return scalar(rest);
        skip();
        if (at_ < lines_.size()) {
            auto& l = lines_[at_];
            const bool list = l.text[l.indent] == '-';
            if (l.indent > parent || (in_map && list && l.indent == parent)) return node(l.indent);
        }
        return scalar("");
    }

    Yaml node(std::size_t indent) {
        Yaml y;
        for (skip(); at_ < lines_.size() && lines_[at_].indent == indent; skip()) {
            Line l = lines_[at_];
            const std::string body = l.text.substr(indent);
            if (body == "-" || body.starts_with("- ")) {
                if (y.kind == Yaml::Kind::Map) break;
                y.kind = Yaml::Kind::List;
                const std::string rest = strip(body.substr(1));
                if (colon(rest) != std::string::npos && rest[0] != '[') {
                    // "- name: x" starts a map. Pretend that the dash is a space.
                    lines_[at_].text[indent] = ' ';
                    lines_[at_].indent = lines_[at_].text.find_first_not_of(' ');
                    y.list.push_back(node(lines_[at_].indent));
                } else {
                    ++at_;
                    y.list.push_back(value(rest, indent, false));
                }
                continue;
            }
            if (y.kind == Yaml::Kind::List) break;
            y.kind = Yaml::Kind::Map;
            const auto c = colon(body);
            if (c == std::string::npos) fail(l, "expected \"key: value\"");
            const std::string key = unquote(strip(body.substr(0, c)));
            if (y[key]) fail(l, "the key \"" + key + "\" is there twice");
            ++at_;
            y.map.emplace_back(key, value(strip(body.substr(c + 1)), indent, true));
        }
        skip();
        if (at_ < lines_.size() && lines_[at_].indent > indent) fail(lines_[at_], "this line is indented too far");
        return y;
    }

    std::vector<Line> lines_;
    std::size_t at_ = 0;
};
