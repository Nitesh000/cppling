#include "core/report.hpp"

#include <algorithm>
#include <cctype>
#include <optional>

namespace cppling {
namespace {

using std::string;
using std::string_view;
constexpr auto npos = string_view::npos;

bool digit(char c) { return c >= '0' && c <= '9'; }

string_view trimmed(string_view s) {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) s.remove_prefix(1);
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.remove_suffix(1);
    return s;
}

// Calls f(line) for every line; f returns false to stop.
template <class F>
void each_line(string_view text, F f) {
    while (!text.empty()) {
        auto end = text.find('\n');
        auto line = text.substr(0, end);
        if (line.ends_with('\r')) line.remove_suffix(1);
        if (!f(line)) return;
        if (end == npos) return;
        text.remove_prefix(end + 1);
    }
}

int number(string_view& s) {
    int n = 0;
    while (!s.empty() && digit(s.front())) {
        if (n < 100'000'000) n = n * 10 + (s.front() - '0');
        s.remove_prefix(1);
    }
    return n;
}

struct Place {
    string file;
    int line = 0, column = 0;
    string_view rest;  // what follows
};

// "path:12:5: rest", "path:12: rest" or "path:12,\n".
std::optional<Place> leading_place(string_view s) {
    s = trimmed(s);
    for (std::size_t at = s.find(':'); at != npos; at = s.find(':', at + 1)) {
        if (at == 0 || at + 1 >= s.size() || !digit(s[at + 1])) continue;
        Place p{string(s.substr(0, at)), 0, 0, s.substr(at + 1)};
        p.line = number(p.rest);
        if (p.rest.size() > 1 && p.rest[0] == ':' && digit(p.rest[1])) {
            p.rest.remove_prefix(1);
            p.column = number(p.rest);
        }
        if (!p.rest.empty() && p.rest[0] != ':' && p.rest[0] != ',') return std::nullopt;
        if (!p.rest.empty()) p.rest = trimmed(p.rest.substr(1));
        if (p.file.contains(' ') && !p.file.contains('/')) return std::nullopt;
        return p;
    }
    return std::nullopt;
}

// Finds "ours/file:12:5" anywhere in the line.
std::optional<Place> place_in(string_view line, string_view ours) {
    auto at = line.find(ours);
    if (at == npos || line.substr(at + ours.size()).substr(0, 1) != "/") return std::nullopt;
    auto s = line.substr(at);
    auto colon = s.find(':');
    if (colon == npos || colon + 1 >= s.size() || !digit(s[colon + 1])) return std::nullopt;
    Place p{string(s.substr(0, colon)), 0, 0, s.substr(colon + 1)};
    p.line = number(p.rest);
    if (p.rest.size() > 1 && p.rest[0] == ':' && digit(p.rest[1])) {
        p.rest.remove_prefix(1);
        p.column = number(p.rest);
    }
    return p;
}

void erase_all(string& s, string_view what) {
    for (std::size_t at = 0; (at = s.find(what, at)) != string::npos;) s.erase(at, what.size());
}
void replace(string& s, string_view from, string_view to) {
    for (std::size_t at = 0; (at = s.find(from, at)) != string::npos; at += to.size()) s.replace(at, from.size(), to);
}

// Removes ", std::allocator<...>" with whatever is inside the brackets.
void drop_argument(string& s, string_view start) {
    for (std::size_t at = 0; (at = s.find(start, at)) != string::npos;) {
        std::size_t end = at + start.size();
        for (int depth = 1; end < s.size() && depth > 0; ++end) depth += s[end] == '<' ? 1 : s[end] == '>' ? -1 : 0;
        s.erase(at, end - at);
        while (at < s.size() && s[at] == ' ') s.erase(at, 1);
    }
}

}  // namespace

string simplify(string m) {
    replace(m, "‘", "'");
    replace(m, "’", "'");
    erase_all(m, "__cxx11::");
    erase_all(m, "std::__1::__");  // keep going below for the rest
    replace(m, "std::__1::", "std::");
    drop_argument(m, ", std::allocator<");
    drop_argument(m, ", std::char_traits<");
    drop_argument(m, ", std::default_delete<");
    drop_argument(m, ", std::less<");
    drop_argument(m, ", std::hash<");
    drop_argument(m, ", std::equal_to<");
    for (auto name : {"string_view", "string", "ostream", "istream", "ostringstream", "istringstream", "stringstream", "ofstream", "ifstream"})
        replace(m, string("std::basic_") + name + "<char>", string("std::") + name);
    // "std::string {aka std::string}" says nothing any more.
    for (std::size_t at = 0; (at = m.find("' {aka '", at)) != string::npos;) {
        auto end = m.find("'}", at + 8);
        auto open = m.rfind('\'', at - 1);
        if (end == string::npos || open == string::npos) break;
        if (m.compare(open + 1, at - open - 1, m, at + 8, end - at - 8) == 0) m.erase(at + 1, end - at + 1);
        else at = end;
    }
    replace(m, "> >", ">>");
    return m;
}

Diagnostics parse_diagnostics(string_view output, string_view ours) {
    Diagnostics d;
    std::optional<Place> from;  // the learner's line that a template was used on
    Problem* last = nullptr;
    auto is_ours = [&](const string& f) { return f.starts_with(ours); };
    each_line(output, [&](string_view line) {
        if (auto p = leading_place(line); p && !p->file.empty() && !line.starts_with("CMake")) {
            string_view r = p->rest;
            string_view kind;
            for (string_view k : {"fatal error: ", "error: ", "warning: ", "note: "})
                if (r.starts_with(k)) kind = k;
            if (kind == "note: ") {
                auto text = trimmed(r.substr(kind.size()));
                if (!last) return true;
                if (is_ours(p->file) && text.starts_with("in instantiation of") && !is_ours(last->file)) {  // Clang says it afterwards
                    last->file = p->file;
                    last->line = p->line;
                    last->column = p->column;
                    return true;
                }
                // These say why something doesn't fit, wherever they come from.
                bool reason = false;
                for (string_view k : {"because ", "the required", "deduced conflicting", "couldn't deduce", "couldn't infer", "candidate expects", "no known conversion", "unsatisfied"}) reason |= text.contains(k);
                if (last->warning || last->notes.size() >= 3 || text.starts_with("in instantiation")) return true;
                if (reason || (is_ours(p->file) && last->notes.empty())) last->notes.push_back(simplify(string(text)));
                return true;
            }
            if (!kind.empty()) {
                Problem q{p->file, p->line, p->column, simplify(string(r.substr(kind.size()))), kind == "warning: ", "", {}};
                if (from && !is_ours(q.file)) {
                    q.file = from->file;
                    q.line = from->line;
                    q.column = 0;
                }
                from.reset();
                auto& list = q.warning ? d.warnings : d.errors;
                // One mistake in a header shows up once per file that includes it.
                auto same = std::ranges::find_if(list, [&](auto& o) { return o.file == q.file && o.line == q.line && o.message == q.message; });
                if (same == list.end()) {
                    list.push_back(std::move(q));
                    last = &list.back();
                } else {
                    last = nullptr;
                }
                return true;
            }
            if (is_ours(p->file) && r.contains("required from")) from = p;
        }
        for (string_view k : {"undefined reference to", "multiple definition of", "duplicate symbol", "undefined symbol: ", "cannot find -l", "library not found for", "ld: library '"}) {
            auto at = line.find(k);
            if (at == npos) continue;
            Problem q{"", 0, 0, string(line.substr(at)), false, "", {}};
            if (auto p = place_in(line.substr(0, at), ours)) {
                q.file = p->file;
                q.line = p->line;
            }
            // The mangled leftovers help nobody: "...; /tmp/x.o:x.cpp:3: first defined here"
            if (auto semi = q.message.find("; "); semi != string::npos) q.message.resize(semi);
            q.message = simplify(q.message);
            if (std::ranges::none_of(d.errors, [&](auto& o) { return o.message == q.message; })) {
                d.errors.push_back(std::move(q));
                last = nullptr;
            }
            return true;
        }
        // The macOS linker: Undefined symbols for architecture arm64:\n  "add(int, int)", referenced from:
        if (auto t = trimmed(line); t.starts_with('"') && t.ends_with("\", referenced from:")) {
            d.errors.push_back({"", 0, 0, "undefined reference to '" + string(t.substr(1, t.rfind('"') - 1)) + "'", false, "", {}});
            last = nullptr;
        }
        return true;
    });
    return d;
}

bool is_sanitizer_report(string_view s) {
    return s.contains("Sanitizer: ") || s.contains("Sanitizer:DEADLYSIGNAL") || s.contains(": runtime error: ");
}

std::vector<Problem> parse_sanitizer(string_view output, string_view ours) {
    std::vector<Problem> out;
    enum { looking, inside, done } state = looking;
    string label;
    bool labelled = false;  // a frame was already taken for this label
    each_line(output, [&](string_view line) {
        if (state == looking) {
            if (auto at = line.find(": runtime error: "); at != npos) {
                Problem p{"", 0, 0, simplify(string(line.substr(at + 17))), false, "", {}};
                if (auto w = place_in(line, ours)) {
                    p.file = w->file;
                    p.line = w->line;
                    p.column = w->column;
                }
                out.push_back(p);
                state = p.file.empty() ? inside : done;  // in a library: the stack leads to the learner's line
                return state != done;
            }
            for (string_view tool : {"AddressSanitizer: ", "LeakSanitizer: ", "ThreadSanitizer: ", "MemorySanitizer: "}) {
                auto at = line.find(tool);
                if (at == npos) continue;
                auto text = line.substr(at + tool.size());
                for (string_view stop : {" on address", " on unknown address", " (pid=", " (pc ", ": 0x"})
                    text = text.substr(0, text.find(stop));
                out.push_back({"", 0, 0, string(text), false, "", {}});
                state = inside;
                return true;
            }
            return true;
        }
        auto t = trimmed(line);
        if (t.empty()) return true;
        if (t.starts_with("SUMMARY:") || t.starts_with("Shadow bytes")) return false;
        if (t.starts_with('#')) {
            auto w = place_in(line, ours);
            if (!w || labelled) return true;
            labelled = true;
            if (out[0].file.empty() && label.empty()) {
                out[0].file = w->file;
                out[0].line = w->line;
                out[0].column = w->column;
            } else if (!label.empty() && label != "-" && out.size() < 4) {
                out.push_back({w->file, w->line, w->column, "", false, label, {}});
            }
            return true;
        }
        // A heading: it says what the next stack is about.
        auto has = [&](string_view s) { return t.contains(s); };
        labelled = false;
        if (has("<== Memory access")) {
            auto a = t.find('\''), b = t.find('\'', a + 1);
            if (a != npos && b != npos) out[0].notes.push_back("the variable is " + string(t.substr(a, b - a + 1)));
        } else if (has("freed by thread")) {
            label = "The memory was freed here";
        } else if (has("previously allocated by") || has("allocated by thread")) {
            label = "It was allocated here";
        } else if (has("leak of") && has("allocated from")) {
            label = "";
            if (out[0].file.empty()) {
                auto from = t.find("leak of ") + 8, to = t.find(" allocated from");
                out[0].notes.push_back(string(t.substr(from, to - from)) + " never freed");
            } else {
                label = "This is never freed either";
            }
        } else if (has("Previous ") || has("previous ")) {
            label = "Another thread was here at the same time";
            if (has("write")) label = "Another thread writes here at the same time";
            else if (has("read")) label = "Another thread reads here at the same time";
        } else if (t.starts_with("Mutex ") && has("acquired here while holding")) {
            label = out[0].file.empty() ? "" : "Here the mutexes are locked in the opposite order";
        } else if (t.starts_with("READ of") || t.starts_with("WRITE of") || t.starts_with("Write of") || t.starts_with("Read of")) {
            label = "";
            auto size = t.substr(t.find("of size ") + 8);
            int n = number(size);
            out[0].notes.push_back(string(t[0] == 'R' ? "reading " : "writing ") + std::to_string(n) + (n == 1 ? " byte" : " bytes"));
        } else if (t.starts_with("Location is heap block")) {
            label = "The shared memory was allocated here";
        } else if (t.starts_with("Location is ") || has("is located in stack of")) {
            label = "The variable lives in this function";
            if (auto a = t.find("global '"); a != npos) out[0].notes.push_back("the variable is " + string(t.substr(a + 7, t.find('\'', a + 8) - a - 6)));
        } else if (t.starts_with("Thread ") || t.starts_with("Hint") || t.starts_with("Mutex ") || t.starts_with("As if synchronized")) {
            label = "-";  // where the threads were started matters less
        }
        return true;
    });
    if (!out.empty()) {
        // "in f" and "at a.cpp:3" twice add nothing.
        for (std::size_t i = 1; i < out.size();)
            if (std::any_of(out.begin(), out.begin() + static_cast<long>(i), [&](auto& o) { return o.label == out[i].label && o.file == out[i].file && o.line == out[i].line; }))
                out.erase(out.begin() + static_cast<long>(i));
            else ++i;
    }
    return out;
}

TestReport parse_tests(string_view output) {
    TestReport r;
    string test;
    Problem* open = nullptr;
    std::vector<string> sections;
    bool after_test = false;
    each_line(output, [&](string_view line) {
        auto t = trimmed(line);
        // Our own doctest reporter, see support/doctest_main.cpp.
        if (line.starts_with("  Test: ")) {
            test = string(line.substr(8));
            open = nullptr;
            after_test = true;
            return true;
        }
        if (after_test && line.starts_with("        ") && !t.empty()) {
            test += " › " + string(t);
            return true;
        }
        after_test = false;
        if (line.starts_with("  ✗ ")) {
            if (auto p = leading_place(line.substr(string_view("  ✗ ").size()))) {
                r.failures.push_back({p->file, p->line, 0, "", false, test, {}});
                open = &r.failures.back();
                return true;
            }
        }
        // GoogleTest.
        if (line.starts_with("[ RUN      ] ")) {
            test = string(line.substr(13));
            ++r.total;
            open = nullptr;
            return true;
        }
        if (line.starts_with("[")) {
            if (line.starts_with("[  FAILED  ] ") && line.contains(" (") && line.contains(" ms)")) ++r.failed;
            for (string_view k : {"[==========]", "[----------]", "[       OK ]", "[  FAILED  ]", "[  PASSED  ]"})
                if (line.starts_with(k)) {
                    open = nullptr;
                    return true;
                }
        }
        if (line.ends_with(": Failure") || line.ends_with(": FAILED")) {
            if (auto p = leading_place(line)) {
                r.failures.push_back({p->file, p->line, 0, "", false, test, {}});
                open = &r.failures.back();
                return true;
            }
        }
        if (line.starts_with("  ") && t.ends_with("tests failed")) {
            int a = number(t);
            if (t.starts_with(" of ")) {
                t.remove_prefix(4);
                r.failed = a;
                r.total = number(t);
                open = nullptr;
                return true;
            }
        }
        if (t.starts_with("Running main() from") || t.starts_with("Note: Google Test filter")) return true;
        bool gtest = output.contains("[ RUN      ]");
        if (open && (line.starts_with("    ") || (gtest && !t.empty()))) {
            open->message += (open->message.empty() ? "" : "\n") + string(line.starts_with("    ") ? line.substr(4) : line);
            return true;
        }
        open = nullptr;
        if (t.empty() && r.printed.empty()) return true;
        if (line.ends_with("FAILED TEST") || line.ends_with("FAILED TESTS")) return true;
        (r.printed += line) += '\n';
        return true;
    });
    while (r.printed.ends_with('\n')) r.printed.pop_back();
    return r;
}

string uncaught_exception(string_view out) {
    auto until = [](string_view s, string_view stop) { return s.substr(0, s.find(stop)); };
    constexpr string_view gnu = "terminate called after throwing an instance of '", llvm = "uncaught exception of type ";
    if (auto at = out.find(gnu); at != npos) {
        auto rest = out.substr(at + gnu.size());
        string name = simplify(string(until(rest, "'\n")));
        if (auto w = rest.find("what():  "); w != npos) name += ": " + string(until(rest.substr(w + 9), "\n"));
        return name;
    }
    if (auto at = out.find(llvm); at != npos) return simplify(string(until(out.substr(at + llvm.size()), "\n")));
    return "";
}

}  // namespace cppling
