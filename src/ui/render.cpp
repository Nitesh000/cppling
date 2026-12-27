#include "ui/render.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>

#include "core/explain.hpp"
#include "ui/ui.hpp"

namespace cppling::ui {
namespace {

using std::string;

constexpr std::size_t max_problems = 3;

string seconds(std::chrono::milliseconds ms) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.1f s", static_cast<double>(ms.count()) / 1000);
    return buf;
}

// The line in question, one line of context, and a pointer.
string snippet(const Course& c, const Problem& p) {
    if (p.file.empty() || p.line < 1) return "";
    std::error_code ec;
    if (!fs::is_regular_file(c.root / p.file, ec)) return "";
    auto lines = split_lines(read_file(c.root / p.file));
    int last = static_cast<int>(lines.size());
    if (p.line > last) return "";
    string out;
    auto expand = [](std::string_view s) { return replace_all(string(s), "\t", "    "); };
    for (int n = std::max(1, p.line - 1); n <= std::min(last, p.line + 1); ++n) {
        const auto& raw = lines[static_cast<std::size_t>(n - 1)];
        string number = std::to_string(n);
        string gutter = dim(string(5 - std::min<std::size_t>(5, number.size()), ' ') + number + " │ ");
        if (n != p.line) {
            if (!trim(raw).empty()) out += gutter + dim(expand(raw)) + "\n";
            continue;
        }
        out += gutter + highlight(expand(raw)) + "\n";
        if (p.column > 0 && static_cast<std::size_t>(p.column - 1) <= raw.size()) {
            auto before = width(expand(raw.substr(0, static_cast<std::size_t>(p.column - 1))));
            out += dim("      │ ") + string(static_cast<std::size_t>(before), ' ') + bad("▲") + "\n";
        }
    }
    return out;
}

string where(const Problem& p) {
    string s = p.file;
    if (p.line) s += ":" + std::to_string(p.line);
    if (p.column) s += ":" + std::to_string(p.column);
    return accent(s);
}

string tip(const std::optional<Tip>& t, int columns) {
    if (!t) return "";
    auto fix = split_lines(prose(t->fix, columns - 6));
    string out = "\n" + indent(prose(t->why, columns - 4), "  ") + "\n";
    for (std::size_t i = 0; i < fix.size(); ++i) out += (i ? "    " : "  " + good("→ ")) + fix[i] + "\n";
    return out;
}

string message(const string& text, int columns) {
    string out;
    auto shown = text.size() > 420 ? text.substr(0, 400) + "…" : text;
    for (auto& l : wrap(shown, columns - 4)) out += "  " + bad(l) + "\n";
    return out;
}

string problem(const Course& c, const Problem& p, int columns) {
    string out;
    if (!p.file.empty()) out += where(p) + "\n" + snippet(c, p);
    out += message(p.message, columns);
    for (auto& n : p.notes) out += "  " + dim(cut(n, columns - 2)) + "\n";
    auto t = explain(p.message);
    if (p.message.contains("no matching"))  // the reason is more useful than the fact
        for (auto& n : p.notes)
            if (n.contains("because ") || n.contains("the required") || n.contains("conflicting")) t = explain(n.contains("conflicting") ? n : "constraints not satisfied");
    return out + tip(t, columns);
}

string gutter(std::string_view text) { return indent(text, dim("  │ ")); }

string test_failures(const CheckResult& r, int columns) {
    string out, test;
    for (std::size_t i = 0; i < std::min(r.problems.size(), max_problems); ++i) {
        auto& p = r.problems[i];
        out += "\n";
        if (p.label != test && !p.label.empty()) out += bad("✗ ") + bold(p.label) + "\n";
        test = p.label;
        out += "  " + where(p) + "\n";
        std::vector<string> lines;
        for (auto& l : split_lines(p.message))
            for (auto& w : wrap(l, columns - 6)) lines.push_back(w);
        for (auto& l : lines) {
            // "got:" is what people look for.
            bool got = l.starts_with("got: ") || l.starts_with("but ") || l.starts_with("threw ") || l.starts_with("crashed: ");
            l = got ? bad(l) : l;
        }
        if (!p.message.empty()) out += gutter(clip(join_lines(lines), 12)) + "\n";
        out += tip(p.message.contains("nobody caught") || p.message.contains("crashed: ") ? explain(p.message) : std::nullopt, columns);
    }
    if (r.problems.size() > max_problems)
        out += "\n" + dim("… and " + count(r.problems.size() - max_problems, "more failed check") + ". Start with these.") + "\n";
    return out;
}

string sanitizer(const Course& c, const CheckResult& r, int columns) {
    if (r.problems.empty()) return gutter(clip(trim(r.detail), 14)) + "\n";
    auto main = r.problems[0];
    string out;
    // The label already says the kind, so show the facts here.
    if (!main.file.empty()) out += where(main) + "\n" + snippet(c, main);
    string facts;
    for (auto& n : main.notes) facts += (facts.empty() ? "" : ", ") + n;
    out += message(main.message + (facts.empty() ? "" : " (" + facts + ")"), columns);
    out += tip(explain(main.message), columns);
    for (std::size_t i = 1; i < r.problems.size(); ++i) {
        auto& p = r.problems[i];
        out += "\n" + bold(p.label) + "  " + where(p) + "\n" + snippet(c, p);
    }
    return out;
}

// Which lines of `want` the program printed, by longest common subsequence.
string line_diff(const string& expected, const string& actual) {
    auto want = split_lines(expected), got = split_lines(actual);
    if (actual.empty()) got.clear();
    constexpr std::size_t limit = 400;
    want.resize(std::min(want.size(), limit));
    got.resize(std::min(got.size(), limit));
    auto n = got.size(), m = want.size();
    std::vector<std::vector<int>> best(n + 1, std::vector<int>(m + 1));
    for (auto i = n; i-- > 0;)
        for (auto j = m; j-- > 0;) best[i][j] = got[i] == want[j] ? best[i + 1][j + 1] + 1 : std::max(best[i + 1][j], best[i][j + 1]);

    std::vector<string> out;
    std::vector<string> extra, missing;
    int differences = 0;
    auto flush = [&] {
        for (std::size_t k = 0; k < std::max(extra.size(), missing.size()); ++k) {
            ++differences;
            const string* g = k < extra.size() ? &extra[k] : nullptr;
            const string* w = k < missing.size() ? &missing[k] : nullptr;
            out.push_back(bad("  ✗ got  ") + (g ? (g->empty() ? dim("(an empty line)") : *g) : dim("(nothing)")));
            out.push_back(warn("    want ") + (w ? (w->empty() ? dim("(an empty line)") : *w) : dim("(nothing here)")));
            if (g && w) {
                std::size_t same = 0;
                while (same < std::min(g->size(), w->size()) && (*g)[same] == (*w)[same]) ++same;
                while (same > 0 && same < g->size() && (static_cast<unsigned char>((*g)[same]) >> 6) == 2) --same;  // not inside a character
                if (same > 0) out.push_back(string(9 + static_cast<std::size_t>(width(g->substr(0, same))), ' ') + dim("▲ they differ from here"));
            }
        }
        extra.clear();
        missing.clear();
    };
    for (std::size_t i = 0, j = 0; i < n || j < m;) {
        if (i < n && j < m && got[i] == want[j]) {
            flush();
            out.push_back(good("  ✓      ") + got[i]);
            ++i;
            ++j;
        } else if (j >= m || (i < n && best[i + 1][j] >= best[i][j + 1])) {
            extra.push_back(got[i++]);
        } else {
            missing.push_back(want[j++]);
        }
    }
    flush();
    auto squash = [](const string& s) {
        string t;
        for (char ch : lower(s))
            if (!std::isspace(static_cast<unsigned char>(ch))) t += ch;
        return t;
    };
    string text = clip(join_lines(out), 30) + "\n";
    if (squash(expected) == squash(actual)) text += "\n  " + warn("Nearly there: only spaces, line breaks or capital letters differ.") + "\n";
    return text;
}

}  // namespace

std::string kind(const string& k) {
    static constexpr struct {
        const char *name, *icon;
    } icons[] = {{"fix", "🔧"}, {"complete", "📝"}, {"predict", "🔮"}, {"debug", "🐛"}, {"write tests", "🧪"}, {"optimize", "⚡"}, {"refactor", "🧹"}, {"project", "🏆"}};
    for (auto& i : icons)
        if (k == i.name) return string(i.icon) + " " + k;
    return k;
}

string header(const Course& c, const Exercise& e) {
    string concepts;
    for (auto& s : e.concepts) concepts += (concepts.empty() ? "" : ", ") + s;
    return title(e.title) + "  " + dim(e.id + " · " + std::to_string(e.number) + "/" + std::to_string(c.all.size()) + " · " + e.chapter->title) + "\n" + kind(e.kind) + "  " +
           stars(e.level) + "  " + dim(concepts);
}

string result(const Course& c, const Exercise& e, const CheckResult& r, int columns) {
    auto head = [&](std::string_view text) { return (r.passed() ? good("✓ " + string(text)) : bad("✗ " + string(text))) + "  " + dim(seconds(r.took)) + "\n"; };
    string out;
    switch (r.stage) {
        case Stage::passed:
            out = head("Solved! " + r.summary + ".");
            if (e.mode == Mode::run) out += "\n" + bold("Program output") + "\n" + gutter(clip(r.actual, 20)) + "\n";
            break;
        case Stage::build:
            out = head(r.summary);
            for (std::size_t i = 0; i < std::min(r.problems.size(), max_problems); ++i) out += "\n" + problem(c, r.problems[i], columns);
            if (r.problems.size() > max_problems)
                out += "\n" + dim("… and " + std::to_string(r.problems.size() - max_problems) + " more. Fix these first: the rest often disappear.") + "\n";
            if (r.problems.empty()) out += "\n" + gutter(clip(trim(r.detail), 20)) + "\n" + tip(explain(r.detail), columns);
            break;
        case Stage::output:
            out = head(r.summary) + "\n" + bold("Your output, line by line") + "\n" + line_diff(r.expected, r.actual);
            break;
        case Stage::tests:
            out = head(r.summary) + test_failures(r, columns);
            if (r.problems.empty()) out += "\n" + gutter(clip(trim(r.detail), 24)) + "\n";
            break;
        case Stage::sanitizer:
            out = head("It builds, but " + string(e.sanitize == "thread" ? "ThreadSanitizer" : "the sanitizers") + " stopped it") + "\n" + sanitizer(c, r, columns);
            break;
        case Stage::crash: {
            out = head(r.summary) + test_failures(r, columns);
            // The program's last words usually name the reason.
            if (r.problems.empty()) {
                if (auto text = trim(r.detail); !text.empty()) out += "\n" + bold("The last thing it printed") + "\n" + gutter(clip(text, 14)) + "\n";
                auto t = explain(r.summary.starts_with("Nobody") ? r.summary : r.detail);
                out += tip(t ? t : explain(r.summary), columns);
            }
            break;
        }
        case Stage::timeout:
            out = head(r.summary) + tip(explain(r.summary), columns);
            if (auto text = trim(r.detail); !text.empty()) out += "\n" + bold("What it printed so far") + "\n" + gutter(clip(text, 10)) + "\n";
            break;
        case Stage::survived:
            out = head(r.summary);
            break;
        case Stage::setup:
            out = head(r.summary) + "\n" + prose(r.detail, columns) + "\n";
            break;
    }
    if (!r.bugs.empty()) {
        out += "\n" + bold("Planted bugs") + "\n";
        for (auto& b : r.bugs) out += (b.caught ? good("✓") + " caught: " : bad("✗") + " missed: ") + b.desc + "\n";
        if (r.stage == Stage::survived) out += "\n" + prose("Write a test that passes on the correct code and fails when this bug is there. Think of the exact input for which the two behave differently.", columns) + "\n";
    }
    if (!r.printed.empty()) out += "\n" + bold("Your code printed") + "\n" + gutter(clip(r.printed, 12)) + "\n";
    if (r.stage != Stage::build && !r.warnings.empty()) {
        out += "\n" + warn("! The compiler also has " + (r.warnings.size() == 1 ? string("a warning") : count(r.warnings.size(), "warning"))) + "\n";
        auto p = r.warnings[0];
        if (auto flag = p.message.rfind(" [-W"); flag != string::npos) p.message.resize(flag);
        out += where(p) + "\n" + snippet(c, p) + "  " + warn(cut(p.message, columns - 2)) + "\n";
        if (!r.passed()) out += tip(explain(p.message), columns);
    }
    while (out.ends_with('\n')) out.pop_back();
    return out;
}

string hints(const Exercise& e, int shown, int columns) {
    string out;
    int total = static_cast<int>(e.hints.size());
    for (int i = 0; i < std::min(shown, total); ++i)
        out += warn("Hint " + std::to_string(i + 1) + " of " + std::to_string(total)) + "\n" + indent(prose(e.hints[static_cast<std::size_t>(i)], columns - 2), "  ") + "\n\n";
    if (shown >= total && !e.docs.empty()) {
        out += dim("Read more") + "\n";
        for (auto& d : e.docs) out += "  " + accent(d) + "\n";
    }
    while (out.ends_with('\n')) out.pop_back();
    return out;
}

string solution(const Course& c, const Exercise& e) {
    string out;
    for (auto& f : e.edit) {
        auto rel = e.rel_solution() + "/" + f;
        out += accent(rel) + "\n\n" + highlight(replace_all(read_file(c.root / rel), "\t", "    ")) + "\n";
    }
    while (out.ends_with('\n')) out.pop_back();
    return out;
}

string mark(const State& s, const Exercise& e, const Exercise* current) {
    if (s.solved(e.id)) return good("✓");
    if (current == &e) return accent("▶");
    if (s.record(e.id).attempts > 0) return warn("◐");
    return dim("·");
}

string stats(const Course& c, const State& s, int columns) {
    int done = s.solved_in(c.all), total = static_cast<int>(c.all.size()), streak = s.streak();
    int bar_columns = columns >= 90 ? 24 : columns >= 76 ? 14 : 8;
    string gap = columns >= 76 ? "   " : "  ";
    string out = bar(done, total, bar_columns) + " " + std::to_string(done) + "/" + std::to_string(total) + gap + accent(rank(done, total)) + gap + warn(std::to_string(s.xp()) + " XP");
    if (streak > 0) out += gap + warn("🔥 " + std::to_string(streak) + "-day streak");
    return out;
}

}  // namespace cppling::ui
