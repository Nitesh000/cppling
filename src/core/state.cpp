#include "core/state.hpp"

#include <unistd.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <stdexcept>

namespace cppling {
namespace {

// ---- just enough JSON -------------------------------------------------------

struct Json {
    enum class Kind { null, boolean, number, string, array, object } kind = Kind::null;
    bool boolean = false;
    double number = 0;
    std::string string;
    std::vector<Json> array;
    std::map<std::string, Json> object;

    const Json& operator[](const std::string& key) const {
        static const Json none;
        auto it = object.find(key);
        return it == object.end() ? none : it->second;
    }
    int integer() const { return number > -1e9 && number < 1e9 ? static_cast<int>(number) : 0; }
};

class JsonReader {
public:
    explicit JsonReader(const std::string& text) : s_(text) {}
    Json read() {
        auto v = value(0);
        space();
        if (at_ != s_.size()) fail("unexpected text at the end");
        return v;
    }

private:
    [[noreturn]] void fail(const std::string& what) const { throw std::runtime_error(what + " at byte " + std::to_string(at_)); }
    void space() {
        while (at_ < s_.size() && (s_[at_] == ' ' || s_[at_] == '\n' || s_[at_] == '\t' || s_[at_] == '\r')) ++at_;
    }
    char peek() {
        space();
        if (at_ >= s_.size()) fail("the file ends too early");
        return s_[at_];
    }
    void expect(char c) {
        if (peek() != c) fail(std::string("expected '") + c + "'");
        ++at_;
    }
    bool word(const char* w) {
        std::string_view v(w);
        if (std::string_view(s_).substr(at_, v.size()) != v) return false;
        at_ += v.size();
        return true;
    }
    unsigned hex4() {
        if (at_ + 4 > s_.size()) fail("bad escape");
        unsigned v = 0;
        for (int i = 0; i < 4; ++i) {
            char c = s_[at_++];
            unsigned d = c >= '0' && c <= '9' ? unsigned(c - '0') : c >= 'a' && c <= 'f' ? unsigned(c - 'a' + 10) : c >= 'A' && c <= 'F' ? unsigned(c - 'A' + 10) : 16u;
            if (d > 15) fail("bad escape");
            v = v * 16 + d;
        }
        return v;
    }
    std::string text() {
        expect('"');
        std::string out;
        while (true) {
            if (at_ >= s_.size()) fail("a string isn't closed");
            char c = s_[at_++];
            if (c == '"') return out;
            if (c != '\\') {
                out += c;
                continue;
            }
            if (at_ >= s_.size()) fail("a string isn't closed");
            c = s_[at_++];
            switch (c) {
                case 'n': out += '\n'; break;
                case 't': out += '\t'; break;
                case 'r': out += '\r'; break;
                case 'b': out += '\b'; break;
                case 'f': out += '\f'; break;
                case 'u': {
                    unsigned u = hex4();
                    if (u < 0x80) out += static_cast<char>(u);
                    else if (u < 0x800) (out += static_cast<char>(0xc0 | u >> 6)) += static_cast<char>(0x80 | (u & 63));
                    else ((out += static_cast<char>(0xe0 | u >> 12)) += static_cast<char>(0x80 | (u >> 6 & 63))) += static_cast<char>(0x80 | (u & 63));
                    break;
                }
                default: out += c;
            }
        }
    }
    Json value(int depth) {
        if (depth > 50) fail("nested too deeply");
        Json v;
        char c = peek();
        if (c == '{') {
            v.kind = Json::Kind::object;
            ++at_;
            if (peek() == '}') return ++at_, v;
            while (true) {
                auto key = text();
                expect(':');
                v.object[key] = value(depth + 1);
                if (peek() == '}') return ++at_, v;
                expect(',');
                peek();
            }
        }
        if (c == '[') {
            v.kind = Json::Kind::array;
            ++at_;
            if (peek() == ']') return ++at_, v;
            while (true) {
                v.array.push_back(value(depth + 1));
                if (peek() == ']') return ++at_, v;
                expect(',');
            }
        }
        if (c == '"') {
            v.kind = Json::Kind::string;
            v.string = text();
        } else if (word("true")) {
            v.kind = Json::Kind::boolean;
            v.boolean = true;
        } else if (word("false")) {
            v.kind = Json::Kind::boolean;
        } else if (word("null")) {
        } else {
            char* end = nullptr;
            v.kind = Json::Kind::number;
            v.number = std::strtod(s_.c_str() + at_, &end);
            if (end == s_.c_str() + at_) fail("unexpected character");
            at_ = static_cast<std::size_t>(end - s_.c_str());
        }
        return v;
    }

    const std::string& s_;
    std::size_t at_ = 0;
};

std::string quote(const std::string& s) {
    std::string out = "\"";
    for (char c : s) {
        if (c == '"' || c == '\\') (out += '\\') += c;
        else if (static_cast<unsigned char>(c) < 32) {
            char buf[8];
            std::snprintf(buf, sizeof buf, "\\u%04x", c);
            out += buf;
        } else out += c;
    }
    return out + "\"";
}

std::string format_date(const std::tm& t) {
    char buf[16];
    std::strftime(buf, sizeof buf, "%Y-%m-%d", &t);
    return buf;
}

}  // namespace

// ---- the file ---------------------------------------------------------------

void State::parse(const std::string& json) {
    auto root = JsonReader(json).read();
    if (root.kind != Json::Kind::object) throw std::runtime_error("not an object");
    current = root["current"].string;
    advanced = root["advanced"].boolean;
    records.clear();
    days.clear();
    for (auto& [id, r] : root["exercises"].object)
        records[id] = {r["solved"].string, r["attempts"].integer(), r["hints"].integer(), r["peeked"].boolean, r["xp"].integer()};
    for (auto& d : root["days"].array)
        if (!d.string.empty()) days.push_back(d.string);
    std::ranges::sort(days);
}

std::string State::to_json() const {
    std::string out = "{\n  \"version\": 1,\n  \"current\": " + quote(current) + ",\n  \"advanced\": " + (advanced ? "true" : "false") + ",\n  \"exercises\": {";
    bool first = true;
    for (auto& [id, r] : records) {
        out += std::string(first ? "" : ",") + "\n    " + quote(id) + ": {";
        std::string sep;
        auto add = [&](const std::string& key, const std::string& value) {
            out += sep + quote(key) + ": " + value;
            sep = ", ";
        };
        if (!r.solved.empty()) add("solved", quote(r.solved));
        if (r.xp) add("xp", std::to_string(r.xp));
        if (r.attempts) add("attempts", std::to_string(r.attempts));
        if (r.hints) add("hints", std::to_string(r.hints));
        if (r.peeked) add("peeked", "true");
        out += "}";
        first = false;
    }
    out += first ? "},\n" : "\n  },\n";
    out += "  \"days\": [";
    for (std::size_t i = 0; i < days.size(); ++i) out += (i ? ", " : "") + quote(days[i]);
    return out + "]\n}\n";
}

State State::load(const fs::path& root) {
    State s;
    const char* other = std::getenv("CPPLING_PROGRESS");  // for tests and screenshots
    s.file = other ? fs::path(other) : root / ".cppling" / "progress.json";
    if (!fs::exists(s.file)) return s;
    try {
        s.parse(read_file(s.file));
    } catch (const std::exception& e) {
        fs::path kept = s.file.string() + ".damaged";
        for (int i = 2; fs::exists(kept); ++i) kept = s.file.string() + ".damaged" + std::to_string(i);
        std::error_code ec;
        fs::rename(s.file, kept, ec);
        State fresh;
        fresh.file = s.file;
        fresh.warning = "Your progress file was damaged (" + std::string(e.what()) + "). It is kept as " + kept.string() + ", and a new one was started.";
        return fresh;
    }
    return s;
}

void State::reload() {
    try {
        if (!fs::exists(file)) return;
        State fresh;
        fresh.parse(read_file(file));
        current = fresh.current;
        advanced = fresh.advanced;
        records = std::move(fresh.records);
        days = std::move(fresh.days);
    } catch (const std::exception&) {
        // Somebody broke it while we run: what we have in memory is better.
    }
}

void State::update(const std::function<void(State&)>& change) {
    reload();
    change(*this);
    // Write another file and rename it, so a crash never leaves half a file.
    fs::path tmp = file.string() + "." + std::to_string(getpid()) + ".tmp";
    write_file(tmp, to_json());
    fs::rename(tmp, file);
}

// ---- progress ---------------------------------------------------------------

std::string State::date_today() const {
    if (!today.empty()) return today;
    std::time_t now = std::time(nullptr);
    std::tm t{};
    localtime_r(&now, &t);
    return format_date(t);
}

std::string day_before(const std::string& date) {
    std::tm t{};
    if (std::sscanf(date.c_str(), "%d-%d-%d", &t.tm_year, &t.tm_mon, &t.tm_mday) != 3) return "";
    t.tm_year -= 1900;
    t.tm_mon -= 1;
    t.tm_mday -= 1;
    t.tm_hour = 12;  // noon, so a change of the clocks can't move the date
    t.tm_isdst = -1;
    std::mktime(&t);
    return format_date(t);
}

const Record& State::record(const std::string& id) const {
    static const Record none;
    auto it = records.find(id);
    return it == records.end() ? none : it->second;
}

bool State::solved(const std::string& id) const { return !record(id).solved.empty(); }

int State::reward(const Exercise& e) const {
    auto& r = record(e.id);
    if (r.peeked) return e.xp() / 2;
    return std::max(e.xp() - 2 * r.hints, e.xp() / 2);
}

int State::mark_solved(const Exercise& e) {
    if (solved(e.id)) return 0;
    int xp = reward(e);
    auto& r = records[e.id];
    r.xp = xp;
    r.solved = date_today();
    if (!std::ranges::binary_search(days, r.solved)) {
        days.push_back(r.solved);
        std::ranges::sort(days);
    }
    return xp;
}

Exercise& State::current_exercise(const Course& c) const {
    for (auto* e : c.all)
        if (e->id == current) return *e;
    if (auto* e = next_unsolved(c, nullptr)) return *e;
    return *c.all.at(0);
}

Exercise* State::next_unsolved(const Course& c, const Exercise* e) const {
    std::size_t start = e ? static_cast<std::size_t>(e->number) : 0;  // numbers start at 1, so this is the one after e
    for (std::size_t i = 0; i < c.all.size(); ++i) {
        auto* candidate = c.all[(start + i) % c.all.size()];
        if (!solved(candidate->id)) return candidate;
    }
    return nullptr;
}

int State::solved_in(const std::vector<Exercise*>& list) const {
    return static_cast<int>(std::ranges::count_if(list, [&](auto* e) { return solved(e->id); }));
}
int State::solved_in(const Chapter& ch) const {
    return static_cast<int>(std::ranges::count_if(ch.exercises, [&](auto& e) { return solved(e->id); }));
}

int State::xp() const {
    int n = 0;
    for (auto& [_, r] : records) n += r.xp;
    return n;
}

int State::streak() const {
    auto day = date_today();
    if (!std::ranges::binary_search(days, day)) day = day_before(day);
    int n = 0;
    for (; std::ranges::binary_search(days, day); day = day_before(day)) ++n;
    return n;
}

std::string rank(int solved, int total) {
    static constexpr struct {
        int percent;
        const char* name;
    } ranks[] = {{0, "Hello Worlder"},   {5, "Semicolon Keeper"}, {15, "Reference Binder"}, {28, "RAII Apprentice"}, {42, "Move Semanticist"},
                 {56, "Template Tamer"}, {70, "Race Hunter"},     {82, "Zero-Cost Crafter"}, {92, "Library Author"},  {100, "Committee Member"}};
    const char* name = ranks[0].name;
    for (auto& r : ranks)
        if (total > 0 && solved * 100 >= r.percent * total) name = r.name;
    return name;
}

}  // namespace cppling
