#include "site/site.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <format>
#include <iostream>
#include <map>
#include <stdexcept>
#include <vector>

#include "core/toml.hpp"
#include "ui/logo.hpp"

namespace cppling {
namespace {

constexpr std::string_view repo = "https://github.com/Nitesh000/cppling";
constexpr std::string_view official = "https://nitesh000.github.io/cppling";

// ---- text -------------------------------------------------------------------

std::string escape(std::string_view s) {
    std::string out;
    for (char ch : s) switch (ch) {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            case '"': out += "&quot;"; break;
            case '\'': out += "&#39;"; break;
            default: out += ch;
        }
    return out;
}

// Escapes the text and turns `code` into <code>.
std::string inline_html(std::string_view s) {
    std::string out;
    while (true) {
        auto open = s.find('`');
        auto close = open == s.npos ? s.npos : s.find('`', open + 1);
        if (close == s.npos || close == open + 1) return out + escape(s);
        out += escape(s.substr(0, open)) + "<code>" + escape(s.substr(open + 1, close - open - 1)) + "</code>";
        s.remove_prefix(close + 1);
    }
}

// For titles, descriptions and search: no markup at all.
std::string plain(std::string s) {
    std::erase(s, '`');
    std::ranges::replace(s, '\n', ' ');
    return s;
}

// Search engines cut descriptions after about 160 characters.
std::string clip(std::string s, std::size_t max = 160) {
    if (s.size() <= max) return s;
    auto end = s.rfind(". ", max - 1);
    if (end != s.npos && end > max / 2) return s.substr(0, end + 1);
    return s.substr(0, s.rfind(' ', max - 4)) + " ...";
}

std::string json(std::string_view s) {
    std::string out = "\"";
    for (char ch : s) switch (ch) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '<': out += "\\u003c"; break;  // so "</script>" can't end the script element
            case '>': out += "\\u003e"; break;
            case '&': out += "\\u0026"; break;
            default:
                if (static_cast<unsigned char>(ch) < 0x20) out += std::format("\\u{:04x}", static_cast<int>(ch));
                else out += ch;
        }
    return out + "\"";
}

std::string trim(std::string_view s) {
    auto a = s.find_first_not_of(" \t\r\n");
    return a == s.npos ? "" : std::string(s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1));
}

std::string slug(std::string_view s) {
    std::string out;
    for (char ch : s) {
        if (ch >= 'A' && ch <= 'Z') out += static_cast<char>(ch - 'A' + 'a');
        else if ((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9')) out += ch;
        else if (ch == '+') out += 'p';
        else if (!out.empty() && out.back() != '-') out += '-';
    }
    while (out.ends_with('-')) out.pop_back();
    return out;
}

std::string count(std::size_t n, std::string_view one) { return std::format("{} {}{}", n, one, n == 1 ? "" : "s"); }

std::string join(const std::vector<std::string>& v, std::string_view sep) {
    std::string out;
    for (auto& s : v) out += (out.empty() ? "" : std::string(sep)) + s;
    return out;
}

std::vector<std::string> lines_of(std::string_view s) {
    std::vector<std::string> out;
    while (!s.empty()) {
        auto end = s.find('\n');
        out.emplace_back(s.substr(0, end));
        if (end == s.npos) break;
        s.remove_prefix(end + 1);
    }
    return out;
}

// ---- the comment at the top of an exercise ----------------------------------

// The first comment block of a source file, without comment marks. Understands
// C++, CMake, YAML and Dockerfiles, which all appear in the course.
std::vector<std::string> first_comment(std::string_view text) {
    std::vector<std::string> out;
    bool block = false;
    for (auto& line : lines_of(text)) {
        auto t = trim(line);
        if (block) {
            auto end = t.find("*/");
            if (end != t.npos) t.resize(end);
            if (t.starts_with("* ") || t == "*") t.erase(0, std::min<std::size_t>(2, t.size()));
            out.push_back(t);
            if (end != t.npos) return out;
            continue;
        }
        std::string_view mark;
        if (t.starts_with("//")) mark = "//";
        else if (t.starts_with("/*")) {
            block = true;
            out.push_back(trim(t.substr(2)));
            continue;
        } else if (t == "#" || t.starts_with("# ")) mark = "#";
        if (mark.empty()) {
            if (!out.empty()) return out;
            if (t.empty() || t.starts_with('#')) continue;  // #pragma once, #!/bin/sh
            return {};
        }
        std::string body = t.substr(mark.size());
        if (body.starts_with(' ')) body.erase(0, 1);
        out.push_back(body);
    }
    return out;
}

std::size_t indent_of(const std::string& s) { return std::min(s.find_first_not_of(' '), s.size()); }

// What kind of list item a line begins: '-', '1' or 'a', or 0 for none.
char list_kind(std::string_view s) {
    if (s.starts_with("- ") || s.starts_with("* ")) return '-';
    if (s.size() > 2 && s[0] >= 'a' && s[0] <= 'z' && s[1] == ')' && s[2] == ' ') return 'a';
    const auto n = s.find_first_not_of("0123456789");
    return n != s.npos && n > 0 && n < 3 && (s[n] == '.' || s[n] == ')') && s.substr(n + 1).starts_with(' ') ? '1' : 0;
}
// The length of the mark and the spaces after it, or 0.
std::size_t list_mark(std::string_view s) {
    if (!list_kind(s)) return 0;
    const auto text = s.find_first_not_of(' ', s.find(' '));
    return text == s.npos ? 0 : text;
}

// Columns lined up with spaces: a table or a diagram, not a sentence.
bool lined_up(const std::string& s) { return s.find("   ", indent_of(s)) != s.npos; }

// Turns a comment into HTML: paragraphs, lists (also inside lists) and code.
// Indented text is code, unless list marks say otherwise.
class CommentHtml {
public:
    explicit CommentHtml(std::vector<std::string> lines) : lines_(std::move(lines)) {
        for (auto& l : lines_)
            while (l.ends_with(' ')) l.pop_back();
    }

    // Inside a list item a single paragraph needs no <p>.
    std::string html(bool in_item = false) {
        while (at_ < lines_.size()) {
            const auto& l = lines_[at_];
            if (l.empty()) ++at_;
            else if (is_list()) list();
            else if (is_terms(at_, in_item && at_ == 0)) terms(in_item && at_ == 0);
            else if (indent_of(l) == 0 ? lined_up(l) : !is_label() && !is_prose(at_)) code();
            else paragraph(in_item && at_ == 0);
        }
        return out_;
    }

private:
    std::vector<std::string> lines_;
    std::size_t at_ = 0, block_end_ = 0;
    std::string out_;

    std::size_t mark(std::size_t i) const { return list_mark(std::string_view(lines_[i]).substr(indent_of(lines_[i]))); }

    // Program output such as "* Welcome *" can look like a list. A real one
    // has nothing but items and their continuation lines, and says something.
    bool is_list() const {
        if (!mark(at_)) return false;
        const auto left = indent_of(lines_[at_]);
        if (left < 4) return true;
        bool sentence = false;
        for (auto i = at_; i < lines_.size() && !lines_[i].empty() && indent_of(lines_[i]) >= left; ++i) {
            if (indent_of(lines_[i]) == left && !mark(i)) return false;
            sentence |= std::ranges::count(lines_[i].substr(left), ' ') >= 4;
        }
        return sentence;
    }

    // "  place(order)" with its own list or table below it.
    bool is_label() const {
        return at_ + 1 < lines_.size() && indent_of(lines_[at_ + 1]) > indent_of(lines_[at_]) && !lined_up(lines_[at_]) && (mark(at_ + 1) || is_terms(at_ + 1, false));
    }

    // Slightly indented sentences are still sentences.
    bool is_prose(std::size_t i) const {
        const auto& l = lines_[i];
        const bool follows_block = i > 0 && i == block_end_ && !lines_[i - 1].empty();
        if ((indent_of(l) >= 4 && !follows_block) || lined_up(l)) return false;
        const auto spaces = std::ranges::count(l.substr(indent_of(l)), ' ');
        bool in_code = false;
        for (char ch : l) {
            if (ch == '`') in_code = !in_code;
            else if (!in_code && std::string_view(";{}=|").contains(ch) && (ch != '=' || spaces < 9)) return false;
        }
        return spaces >= (l.ends_with('.') || l.ends_with(':') ? 3 : 6);
    }

    // "push   waits while the queue is full, and gives up\n
    //         when it is closed": where the explanation starts, or 0.
    std::size_t explanation(std::size_t i) const {
        const auto& l = lines_[i];
        auto gap = l.find("  ", indent_of(l));
        if (gap == l.npos && !l.contains("TASK")) {  // "UDP: packets that may arrive\n      in another order"
            if (auto colon = l.find(": "); colon != l.npos && i + 1 < lines_.size() && indent_of(lines_[i + 1]) == colon + 2) gap = colon + 1;
        }
        if (gap == l.npos) return 0;
        const auto at = l.find_first_not_of(' ', gap);
        return at == l.npos || std::string_view("/[|-<>^_").contains(l[at]) ? 0 : at;
    }
    // Something explained on the right, over several lines somewhere. Without
    // such a line it may as well be a table or the output of a program.
    bool is_terms(std::size_t i, bool item) const {
        if (!explanation(i)) return false;
        if (item && lined_up(lines_[i])) return true;
        const auto left = indent_of(lines_[i]);
        std::size_t column = 0;
        for (; i < lines_.size() && !lines_[i].empty(); ++i) {
            if (indent_of(lines_[i]) == left) column = explanation(i);
            else return column && indent_of(lines_[i]) == column;
            if (!column) return false;
        }
        return false;
    }
    void terms(bool item) {
        const auto left = indent_of(lines_[at_]);
        std::string all;
        int n = 0;
        while (at_ < lines_.size() && !lines_[at_].empty() && indent_of(lines_[at_]) == left && explanation(at_)) {
            const auto& l = lines_[at_];
            const auto column = explanation(at_);
            const auto term = inline_html(trim(l.substr(left, column - left)));
            std::string text = l.substr(column);
            for (++at_; at_ < lines_.size() && !lines_[at_].empty() && indent_of(lines_[at_]) == column; ++at_) text += " " + lines_[at_].substr(column);
            ++n;
            if (item) {
                out_ += "<strong>" + term + "</strong> " + inline_html(text);
                for (auto i = at_; i < lines_.size(); ++i) lines_[i].erase(0, std::min(column, indent_of(lines_[i])));
                return;
            }
            all += "<dt>" + term + "</dt><dd>" + inline_html(text) + "</dd>";
        }
        block_end_ = at_;
        out_ += "<dl>" + all + "</dl>\n";
    }

    void list() {
        const auto left = indent_of(lines_[at_]);
        const char kind = list_kind(lines_[at_].substr(left));
        const int first = kind == '1' ? std::stoi(lines_[at_].substr(left)) : 1;
        out_ += kind == '-' ? "<ul>" : kind == 'a' ? "<ol type=\"a\">" : first == 1 ? "<ol>" : std::format("<ol start=\"{}\">", first);
        while (at_ < lines_.size() && indent_of(lines_[at_]) == left && mark(at_) && list_kind(lines_[at_].substr(left)) == kind) {
            const auto text = left + mark(at_);
            std::vector<std::string> item{lines_[at_++].substr(text)};
            while (at_ < lines_.size()) {
                auto next = at_;  // blank lines belong to the item if it goes on after them
                while (next < lines_.size() && lines_[next].empty()) ++next;
                if (next == lines_.size() || indent_of(lines_[next]) <= left) {
                    // Between two items they mean nothing.
                    if (next < lines_.size() && indent_of(lines_[next]) == left && mark(next)) at_ = next;
                    break;
                }
                for (; at_ < next; ++at_) item.emplace_back();
                item.push_back(lines_[at_].substr(std::min(text, indent_of(lines_[at_]))));
                ++at_;
            }
            out_ += "<li>" + CommentHtml(std::move(item)).html(true) + "</li>";
        }
        out_ += kind == '-' ? "</ul>\n" : "</ol>\n";
    }

    void code() {
        const bool flat = indent_of(lines_[at_]) == 0;
        std::vector<std::string> code;
        std::size_t least = 99;
        for (; at_ < lines_.size(); ++at_) {
            const auto& l = lines_[at_];
            if (l.empty() ? flat : !flat && indent_of(l) == 0) break;
            // Prose or a list that follows without being as far to the right.
            if (!l.empty() && !flat && !code.empty() && indent_of(l) < std::min<std::size_t>(least, 4) && is_list()) break;
            // "enabled(flag, user), the first rule that fits decides:" and then the rules.
            if (!code.empty() && indent_of(l) == least && l.ends_with(':') && std::ranges::count(l.substr(least), ' ') >= 3 && is_label()) break;
            if (!l.empty() && !code.empty() && (code.back().empty() ? is_terms(at_, false) : indent_of(l) == least && lined_up(code.back()) && !lined_up(l) && std::ranges::count(l, ' ') >= 12)) break;
            if (!l.empty()) least = std::min(least, indent_of(l));
            code.push_back(l);
        }
        block_end_ = at_;
        while (code.back().empty()) code.pop_back();
        out_ += "<pre tabindex=\"0\"><code>";
        for (std::size_t i = 0; i < code.size(); ++i) out_ += (i ? "\n" : "") + escape(code[i].empty() ? "" : code[i].substr(least));
        out_ += "</code></pre>\n";
    }

    void paragraph(bool bare) {
        const auto left = indent_of(lines_[at_]);
        std::string text = lines_[at_].substr(left);
        // "YOUR TASK:" and "TASK 2:" are what the learner looks for.
        std::string label;
        if (auto colon = text.find(':'); colon < 24 && text.substr(0, colon).contains("TASK")) {
            label = text.substr(0, colon);
            for (std::size_t i = 1; i < label.size(); ++i)
                if (label[i] >= 'A' && label[i] <= 'Z') label[i] = static_cast<char>(label[i] - 'A' + 'a');
            label = "<strong>" + escape(label) + ":</strong>";
            const auto rest = std::min(text.find_first_not_of(' ', colon + 1), text.size());
            text.erase(0, rest);
            if (list_mark(text)) {  // the list begins on this very line
                out_ += "<p class=\"task\">" + label + "</p>\n";
                lines_[at_] = std::string(left + rest, ' ') + text;
                return list();
            }
        }
        const auto hanging = left + lines_[at_].size() - left - text.size();
        for (++at_; at_ < lines_.size() && !lines_[at_].empty(); ++at_) {
            const auto& l = lines_[at_];
            const auto indent = indent_of(l);
            const bool ended = text.size() < 40 || std::string_view(":.!?)").contains(text.back());
            if (mark(at_) && (indent > left || ended) && is_list()) break;
            const bool wrapped = !label.empty() && indent == hanging;
            // Paragraphs with hanging indents: "Part 1: words\n  go on here\nPart 2: ..."
            if (left > 0 && indent == left && indent_of(lines_[at_ - 1]) > left) break;
            const bool hangs = left > 0 && !lined_up(l) && indent < left + 4;
            if (indent > left && !wrapped && !hangs && (indent >= left + 4 || (indent >= left + 2 && (ended || lined_up(l))) || is_terms(at_, false))) break;
            text += (text.empty() ? "" : " ") + l.substr(indent);
        }
        if (!label.empty()) out_ += "<p class=\"task\">" + label + (text.empty() ? "" : " ") + inline_html(text) + "</p>\n";
        else if (bare) out_ += inline_html(text);
        else out_ += "<p>" + inline_html(text) + "</p>\n";
    }
};

std::string introduction(const Course& c, const Exercise& e) {
    for (auto& f : e.edit) {
        auto path = c.root / e.rel_dir() / f;
        if (!fs::exists(path)) continue;
        auto lines = first_comment(read_file(path));
        // Skip "hello: Hello, C++!", which is the heading, and the commands at the end.
        if (!lines.empty() && lines.front().starts_with(e.id)) lines.erase(lines.begin());
        auto end = std::ranges::find_if(lines, [](auto& l) { return l.starts_with("Check it") || l.starts_with("Stuck?") || l.contains("./cppling check"); });
        lines.erase(end, lines.end());
        if (auto html = CommentHtml(lines).html(); !html.empty()) return html;
    }
    return "";
}

// ---- templates --------------------------------------------------------------

using Vars = std::map<std::string, std::string, std::less<>>;

// {{name}} inserts escaped text, {{{name}}} inserts HTML.
std::string fill(std::string_view text, const Vars& vars) {
    std::string out;
    while (true) {
        auto at = text.find("{{");
        if (at == text.npos) return out + std::string(text);
        out += text.substr(0, at);
        text.remove_prefix(at);
        const bool raw = text.starts_with("{{{");
        const std::string_view close = raw ? "}}}" : "}}";
        const auto end = text.find(close);
        if (end == text.npos) throw std::runtime_error("a {{ in a template is never closed");
        const auto name = text.substr(raw ? 3 : 2, end - (raw ? 3 : 2));
        const auto it = vars.find(name);
        if (it == vars.end()) throw std::runtime_error("a template uses the unknown name '" + std::string(name) + "'");
        out += raw ? it->second : escape(it->second);
        text.remove_prefix(end + close.size());
    }
}

struct Page {
    std::string path;      // below the site, "" or "roadmap/"
    std::string tmpl;
    std::string title, description;
    std::string schema;    // JSON-LD objects, separated by commas
    std::string here;      // which menu entry is the current one
    Vars vars;
};

struct Part {
    std::string name;
    std::vector<const Chapter*> chapters;
    std::size_t exercises = 0;
};

class Site {
public:
    Site(const Course& c, fs::path out, std::string base) : c_(c), out_(std::move(out)), base_(std::move(base)), templates_(c.root / "src/site/templates") {
        while (base_.ends_with('/')) base_.pop_back();
        texts_ = toml::parse(read_file(templates_ / "texts.toml"));
        for (auto& ch : c.chapters) {
            auto it = std::ranges::find(parts_, ch->part, &Part::name);
            if (it == parts_.end()) it = parts_.insert(parts_.end(), Part{ch->part, {}, 0});
            it->chapters.push_back(ch.get());
            it->exercises += ch->exercises.size();
        }
        // Browsers keep the style sheet; a new address makes them fetch a new version.
        std::uint32_t h = 2166136261u;
        for (unsigned char ch : read_file(templates_ / "style.css")) h = (h ^ ch) * 16777619u;
        version_ = std::format("{:08x}", h);
    }

    void build() {
        fs::create_directories(out_);
        index();
        for (std::size_t i = 0; i < c_.chapters.size(); ++i) chapter(i);
        roadmap();
        exercises();
        start();
        not_found();
        write_file(out_ / "sitemap.xml", sitemap());
        write_file(out_ / "robots.txt", "User-agent: *\nAllow: /\n\nSitemap: " + base_ + "/sitemap.xml\n");
        write_file(out_ / "site.webmanifest", manifest());
        write_file(out_ / ".nojekyll", "");
        for (auto name : {"style.css", "favicon.svg"}) write_file(out_ / name, read_file(templates_ / name));
        for (auto name : {"social.png", "dashboard.png"})
            if (auto from = c_.root / "assets" / name; fs::exists(from)) fs::copy_file(from, out_ / name, fs::copy_options::overwrite_existing);
    }

    std::size_t pages() const { return urls_.size() + 1; }

private:
    const Course& c_;
    fs::path out_;
    std::string base_;
    fs::path templates_;
    toml::Table texts_;
    std::vector<Part> parts_;
    std::vector<std::string> urls_;
    std::string version_;

    static std::string chapter_path(const Chapter& ch) {
        auto at = ch.id.find('_');
        return "learn/cpp-" + slug(at == ch.id.npos ? ch.id : ch.id.substr(at + 1)) + "/";
    }
    std::size_t number(const Chapter& ch) const {
        return static_cast<std::size_t>(std::ranges::find(c_.chapters, &ch, [](auto& p) -> const Chapter* { return p.get(); }) - c_.chapters.begin()) + 1;
    }
    const Chapter* chapter_by_id(std::string_view id) const {
        for (auto& ch : c_.chapters)
            if (ch->id == id) return ch.get();
        return nullptr;
    }

    void render(Page p) {
        std::string root = "..";
        if (p.path.empty()) root = ".";
        else if (std::ranges::count(p.path, '/') == 2) root = "../..";
        const bool missing = p.path == "404.html";
        if (missing) root = base_;  // it is shown for addresses of any depth

        auto& v = p.vars;
        v["root"] = root;
        v["base"] = base_;
        v["repo"] = repo;
        v["version"] = version_;
        v["title"] = p.title;
        v["description"] = p.description;
        v["url"] = base_ + "/" + p.path;
        v["total"] = std::to_string(c_.all.size());
        v["chapters"] = std::to_string(c_.chapters.size());
        v["total_text"] = count(c_.all.size(), "exercise");
        v["chapters_text"] = count(c_.chapters.size(), "chapter");
        for (auto name : {"roadmap", "exercises", "start"}) v[std::string("nav_") + name] = p.here == name ? " aria-current=\"page\"" : "";
        v["schema"] = "{\"@context\":\"https://schema.org\",\"@graph\":[" + p.schema + "]}";
        v["meta"] = missing ? "<meta name=\"robots\" content=\"noindex\">" : fill(read_file(templates_ / "meta.html"), v);
        v["body"] = fill(read_file(templates_ / p.tmpl), v);
        write_file(out_ / (missing ? p.path : p.path + "index.html"), fill(read_file(templates_ / "base.html"), v));
        if (!missing) urls_.push_back(v["url"]);
    }

    // ---- small pieces

    static std::string stars(int level) {
        std::string s;
        for (int i = 1; i <= 5; ++i) s += i <= level ? "★" : "☆";
        return std::format(R"(<span class="stars" role="img" aria-label="Difficulty {} of 5">{}</span>)", level, s);
    }

    static std::string hex_class(const Exercise& e) { return e.kind == "project" ? "pj" : "l" + std::to_string(e.level); }

    // Every exercise as a hexagon, one column per chapter, first exercise at the bottom.
    std::string honeycomb() const {
        const double s = 10, dx = 1.5 * s, dy = std::sqrt(3.0) * s;
        std::size_t most = 0;
        for (auto& ch : c_.chapters) most = std::max(most, ch->exercises.size());
        const double w = dx * static_cast<double>(c_.chapters.size()) + s / 2, h = dy * (static_cast<double>(most) + 0.5);
        std::string out = std::format(
            R"(<svg class="comb" viewBox="0 0 {:.1f} {:.1f}" role="img" aria-label="{} in {}, one hexagon each. The list below has the same links."><defs><path id="hx" d="M9.300 0 4.650 8.054H-4.650L-9.300 0-4.650-8.054H4.650Z"/></defs>)",
            w, h, count(c_.all.size(), "exercise"), count(c_.chapters.size(), "chapter"));
        for (std::size_t i = 0; i < c_.chapters.size(); ++i) {
            const auto& ch = *c_.chapters[i];
            const double x = s + dx * static_cast<double>(i);
            for (std::size_t k = 0; k < ch.exercises.size(); ++k) {
                const auto& e = *ch.exercises[k];
                const double y = h - dy * (static_cast<double>(k) + (i % 2 ? 1.0 : 0.5));
                out += std::format(R"(<a href="{}#{}" tabindex="-1"><use href="#hx" x="{:.1f}" y="{:.1f}" class="{}"><title>{}: {}</title></use></a>)", chapter_path(ch), escape(e.id), x, y,
                                   hex_class(e), escape(ch.title), escape(plain(e.title)));
            }
        }
        return out + "</svg>";
    }

    // Under the honeycomb: a line as wide as each part, with its first chapter
    // number. The names are in the list below, where they always have room.
    std::string comb_axis() const {
        std::string out;
        for (auto& p : parts_) out += std::format(R"(<i style="flex:{}">{}</i>)", p.chapters.size(), number(*p.chapters.front()));
        return out;
    }

    std::string comb_legend() const {
        std::string out;
        for (auto& p : parts_) {
            const auto from = number(*p.chapters.front()), to = number(*p.chapters.back());
            out += std::format(R"(<li><a href="#{}"><span>{}</span>{}</a></li>)", slug(p.name), from == to ? std::to_string(from) : std::format("{}–{}", from, to), escape(p.name));
        }
        return out;
    }

    static std::string topics(const Chapter& ch, std::size_t most = 7) {
        std::vector<std::string> v;
        for (auto& e : ch.exercises)
            if (!e->concepts.empty() && v.size() < most)
                if (auto t = plain(e->concepts.front()); std::ranges::find(v, t) == v.end()) v.push_back(t);
        return join(v, ", ");
    }

    std::string course_list() const {
        std::string out;
        for (auto& p : parts_) {
            out += std::format(R"(<section class="part" id="{}"><header><h3>{}</h3><p>{}</p></header><ol>)", slug(p.name), escape(p.name),
                               count(p.exercises, "exercise"));
            for (auto* ch : p.chapters) {
                std::string dots;
                for (auto& e : ch->exercises) dots += "<i class=\"" + hex_class(*e) + "\"></i>";
                out += std::format(
                    R"(<li><a href="{}"><span class="num">{}</span><span class="ch"><strong>{}</strong><span class="topics">{}</span></span><span class="size"><span class="hexes" aria-hidden="true">{}</span><span>{}</span></span></a></li>)",
                    chapter_path(*ch), number(*ch), escape(ch->title), escape(topics(*ch)), dots, count(ch->exercises.size(), "exercise"));
            }
            out += "</ol></section>\n";
        }
        return out;
    }

    std::string questions_html() const {
        std::string out;
        for (auto* q : toml::tables(texts_, "question"))
            out += "<details><summary>" + inline_html(toml::str(*q, "q")) + "</summary><p>" + inline_html(toml::str(*q, "a")) + "</p></details>\n";
        return out;
    }

    std::string kinds_html() const {
        std::string out;
        for (auto* k : toml::tables(texts_, "kind")) {
            const auto name = toml::str(*k, "name");
            const auto n = std::ranges::count(c_.all, name, &Exercise::kind);
            if (n == 0) continue;
            std::string query = name;
            if (auto at = query.find(' '); at != query.npos) query.replace(at, 1, "+");
            out += std::format(R"(<li><a href="exercises/?kind={}"><strong>{}</strong><span class="n">{}</span><span>{}</span></a></li>)", query, escape(name), n,
                               inline_html(toml::str(*k, "text")));
        }
        return out;
    }

    std::string libraries_html() const {
        std::string out;
        for (auto* l : toml::tables(texts_, "library"))
            out += std::format(R"(<li><a href="{}">{}</a><span>{}</span></li>)", escape(toml::str(*l, "url")), escape(toml::str(*l, "name")), escape(toml::str(*l, "text")));
        return out;
    }

    std::string breadcrumbs(const std::vector<std::pair<std::string, std::string>>& steps) const {
        std::string out = "{\"@type\":\"BreadcrumbList\",\"itemListElement\":[";
        int i = 0;
        for (auto& [name, path] : steps)
            out += std::format("{}{{\"@type\":\"ListItem\",\"position\":{},\"name\":{},\"item\":{}}}", i ? "," : "", i + 1, json(name), json(base_ + "/" + path)), ++i;
        return out + "]}";
    }

    std::string resource(const std::string& type, const std::string& name, const std::string& description, const std::string& path) const {
        return std::format(
            R"({{"@type":"LearningResource","name":{},"description":{},"url":{},"learningResourceType":{},"inLanguage":"en","isAccessibleForFree":true,"isPartOf":{{"@type":"Course","@id":{},"name":"cppling","description":"A free, hands-on C++23 course","provider":{{"@type":"Organization","name":"cppling","url":{}}}}}}})",
            json(name), json(description), json(base_ + "/" + path), json(type), json(base_ + "/#course"), json(base_ + "/"));
    }

    // ---- pages

    void index() {
        Page p{.path = "", .tmpl = "index.html", .title = "cppling: learn C++ by fixing small programs", .description = {}, .schema = {}, .here = {}, .vars = {}};
        p.description = std::format("A free, open source C++23 course: {} you solve in your own editor, from your first program to concurrency, networking and distributed systems.",
                                    count(c_.all.size(), "small program"));
        std::string sections, faq;
        for (auto& ch : c_.chapters)
            sections += (sections.empty() ? "" : ",") + std::format(R"({{"@type":"Syllabus","name":{},"description":{},"url":{}}})", json(ch->title), json(plain(ch->summary)), json(base_ + "/" + chapter_path(*ch)));
        for (auto* q : toml::tables(texts_, "question"))
            faq += (faq.empty() ? "" : ",") + std::format(R"({{"@type":"Question","name":{},"acceptedAnswer":{{"@type":"Answer","text":{}}}}})", json(plain(toml::str(*q, "q"))), json(plain(toml::str(*q, "a"))));
        p.schema = std::format(
            R"({{"@type":"Course","@id":{},"name":"cppling","url":{},"description":{},"inLanguage":"en","isAccessibleForFree":true,"educationalLevel":"Beginner to advanced","teaches":"C++","provider":{{"@type":"Organization","name":"cppling","url":{},"sameAs":{}}},"offers":{{"@type":"Offer","price":0,"priceCurrency":"USD","category":"Free"}},"hasCourseInstance":{{"@type":"CourseInstance","courseMode":"Online"}},"syllabusSections":[{}]}},)"
            R"({{"@type":"WebSite","name":"cppling","url":{}}},{{"@type":"SoftwareSourceCode","name":"cppling","codeRepository":{},"programmingLanguage":"C++","license":"https://opensource.org/license/mit"}},{{"@type":"FAQPage","mainEntity":[{}]}})",
            json(base_ + "/#course"), json(base_ + "/"), json(p.description), json(base_ + "/"), json(repo), sections, json(base_ + "/"), json(repo), faq);
        std::size_t cols = 1;
        for (auto& l : lines_of(ui::logo)) cols = std::max(cols, l.size());
        p.vars = {{"logo", logo_html()},
                  {"logo_cols", std::to_string(cols)},
                  {"terminal", read_file(templates_ / "terminal.html")},
                  {"honeycomb", honeycomb()},
                  {"comb_axis", comb_axis()},
                  {"comb_legend", comb_legend()},
                  {"course", course_list()},
                  {"kinds", kinds_html()},
                  {"libraries", libraries_html()},
                  {"questions", questions_html()},
                  {"dashboard", fs::exists(c_.root / "assets/dashboard.png") ? dashboard_html() : ""}};
        render(std::move(p));
    }

    // The mascot and the lettering get their own colours.
    static std::string logo_html() {
        std::string out;
        for (auto& line : lines_of(ui::logo)) {
            const auto split = std::min<std::size_t>(ui::logo_split, line.size());
            out += (out.empty() ? "<b>" : "\n<b>") + escape(line.substr(0, split)) + "</b>" + escape(line.substr(split));
        }
        return out;
    }

    // The width and height keep the page from jumping while the picture loads.
    std::string dashboard_html() const {
        const auto png = read_file(c_.root / "assets/dashboard.png");
        auto number_at = [&](std::size_t at) {
            unsigned n = 0;
            for (std::size_t i = at; i < at + 4 && i < png.size(); ++i) n = n * 256 + static_cast<unsigned char>(png[i]);
            return n;
        };
        return std::format(
            R"(<figure class="shot"><img src="dashboard.png" width="{}" height="{}" loading="lazy" alt="The cppling dashboard in a terminal: chapters with progress bars on the left, details of the selected exercise on the right"></figure>)",
            number_at(16), number_at(20));
    }

    static std::string doc_label(std::string_view url) {
        auto rest = url;
        if (auto at = rest.find("://"); at != rest.npos) rest.remove_prefix(at + 3);
        for (std::string_view cut : {"www.", "en."})
            if (rest.starts_with(cut)) rest.remove_prefix(cut.size());
        if (constexpr std::string_view cpp = "cppreference.com/w/cpp/"; rest.starts_with(cpp)) return "cppreference: " + std::string(rest.substr(cpp.size()));
        if (auto at = rest.find_first_of("?#"); at != rest.npos) rest = rest.substr(0, at);
        if (rest.ends_with('/')) rest.remove_suffix(1);
        return std::string(rest);
    }

    std::string article(const Exercise& e) const {
        std::string docs;
        for (auto& d : e.docs) docs += "<li><a href=\"" + escape(d) + "\">" + escape(doc_label(d)) + "</a></li>";
        std::string concepts;
        for (auto& x : e.concepts) concepts += "<li>" + escape(plain(x)) + "</li>";
        return std::format(R"(<article id="{0}">
<h2><a href="#{0}">{1}</a></h2>
<p class="meta"><a class="kind k-{2}" href="../../exercises/?kind={3}">{4}</a>{5}</p>
<ul class="concepts" aria-label="Concepts">{6}</ul>
<div class="intro">{7}</div>
<p class="do"><code>./cppling check {0}</code><a href="{8}/blob/master/{9}">Source on GitHub</a></p>
<details class="hint"><summary>Show the first hint</summary><p>{10}</p>{11}</details>
{12}
</article>
)",
                           escape(e.id), inline_html(e.title), slug(e.kind), e.kind == "write tests" ? "write+tests" : e.kind, e.kind, stars(e.level), concepts, introduction(c_, e), repo,
                           escape(e.main_file()), e.hints.empty() ? "" : inline_html(e.hints.front()),
                           e.hints.size() > 1 ? std::format("<p>{} in the program: <code>./cppling hint {}</code></p>", e.hints.size() == 2 ? std::string("One more hint is") : std::format("{} more hints are", e.hints.size() - 1), escape(e.id)) : "",
                           docs.empty() ? "" : "<div class=\"docs\"><h3>Read more</h3><ul>" + docs + "</ul></div>");
    }

    void chapter(std::size_t i) {
        const auto& ch = *c_.chapters[i];
        Page p{.path = chapter_path(ch), .tmpl = "chapter.html", .title = ch.title + ": C++ exercises | cppling", .description = {}, .schema = {}, .here = {}, .vars = {}};
        p.description = clip(std::format("{} on {}. {}", count(ch.exercises.size(), "C++ exercise"), plain(ch.title), plain(ch.summary)));
        p.schema = resource("Exercise", ch.title, p.description, p.path) + "," + breadcrumbs({{"cppling", ""}, {ch.title, p.path}});
        std::string list, articles, pager;
        for (auto& e : ch.exercises) {
            list += std::format(R"(<li><a href="#{}"><i class="{}" aria-hidden="true"></i>{}</a></li>)", escape(e->id), hex_class(*e), inline_html(e->title));
            articles += article(*e);
        }
        auto link = [&](const Chapter& to, std::string_view rel, std::string_view label) {
            return std::format(R"(<a rel="{}" href="../../{}"><span>{}</span><strong>{}</strong></a>)", rel, chapter_path(to), label, escape(to.title));
        };
        pager = i > 0 ? link(*c_.chapters[i - 1], "prev", "Previous chapter") : "<span></span>";
        if (i + 1 < c_.chapters.size()) pager += link(*c_.chapters[i + 1], "next", "Next chapter");
        p.vars = {{"name", ch.title}, {"id", ch.id}, {"number", std::to_string(i + 1)}, {"part", ch.part}, {"part_slug", slug(ch.part)},
                  {"summary", inline_html(ch.summary)}, {"size", count(ch.exercises.size(), "exercise")}, {"list", list}, {"articles", articles}, {"pager", pager}};
        render(std::move(p));
    }

    // "Checkpoint: the coffee machine" is just "The coffee machine" in a list of projects.
    static std::string project_name(std::string title) {
        if (constexpr std::string_view cut = "Checkpoint: "; title.starts_with(cut)) title.erase(0, cut.size());
        if (!title.empty() && title[0] >= 'a' && title[0] <= 'z') title[0] = static_cast<char>(title[0] - 'a' + 'A');
        return title;
    }

    void roadmap() {
        Page p{.path = "roadmap/", .tmpl = "roadmap.html", .title = "C++ roadmap: from zero to industry expert | cppling", .description = {}, .schema = {}, .here = "roadmap", .vars = {}};
        p.description = std::format("What to learn in C++, in which order, and what you can do after each step: {} parts, {}, with exercises for every topic.", parts_.size(), count(c_.chapters.size(), "chapter"));
        p.schema = resource("Learning path", "C++ roadmap", p.description, p.path) + "," + breadcrumbs({{"cppling", ""}, {"Roadmap", p.path}});
        std::string steps, starts;
        for (auto& part : parts_) {
            const toml::Table* text = nullptr;
            for (auto* t : toml::tables(texts_, "part"))
                if (toml::str(*t, "name") == part.name) text = t;
            std::string can, chapters, projects;
            if (text)
                for (auto& x : toml::strings(*text, "can")) can += "<li>" + inline_html(x) + "</li>";
            for (auto* ch : part.chapters) {
                chapters += std::format(R"(<li><a href="../{}"><span class="num">{}</span>{}</a></li>)", chapter_path(*ch), number(*ch), escape(ch->title));
                for (auto& e : ch->exercises)
                    if (e->kind == "project") projects += std::format(R"(<li><a href="../{}#{}">{}</a></li>)", chapter_path(*ch), escape(e->id), inline_html(project_name(e->title)));
            }
            steps += std::format("<li class=\"step\" id=\"{}\"><div class=\"what\"><h2>{}</h2>{}<p class=\"amount\">{}, {}</p></div><div class=\"how\">", slug(part.name), escape(part.name),
                                 text ? "<p>" + inline_html(toml::str(*text, "text")) + "</p>" : "", count(part.chapters.size(), "chapter"), count(part.exercises, "exercise"));
            if (!can.empty()) steps += "<h3>Afterwards you can</h3><ul class=\"can\">" + can + "</ul>";
            steps += "<h3>Chapters</h3><ol class=\"chapters\">" + chapters + "</ol>";
            if (!projects.empty()) steps += "<h3>Projects you build</h3><ul class=\"projects\">" + projects + "</ul>";
            steps += "</div></li>\n";
        }
        for (auto* t : toml::tables(texts_, "start"))
            if (auto* ch = chapter_by_id(toml::str(*t, "chapter")))
                starts += std::format(R"(<li><a href="../{}"><span>{}</span><strong>Start with {}. {}</strong><span>{}</span></a></li>)", chapter_path(*ch), inline_html(toml::str(*t, "who")), number(*ch),
                                      escape(ch->title), inline_html(toml::str(*t, "why")));
        p.vars = {{"steps", steps}, {"starts", starts}, {"parts", std::to_string(parts_.size())}};
        render(std::move(p));
    }

    void exercises() {
        Page p{.path = "exercises/", .tmpl = "exercises.html", .title = std::format("All {} | cppling", count(c_.all.size(), "C++ exercise")), .description = {}, .schema = {}, .here = "exercises", .vars = {}};
        p.description = std::format("Search {} by topic, kind and difficulty: fix, complete, predict, debug, write tests, optimize, refactor and build projects.", count(c_.all.size(), "C++ exercise"));
        std::string items;
        for (std::size_t i = 0; i < c_.chapters.size(); ++i)
            items += std::format(R"({}{{"@type":"ListItem","position":{},"name":{},"url":{}}})", i ? "," : "", i + 1, json(c_.chapters[i]->title), json(base_ + "/" + chapter_path(*c_.chapters[i])));
        p.schema = resource("Exercise", "All C++ exercises", p.description, p.path) + "," + breadcrumbs({{"cppling", ""}, {"Exercises", p.path}}) + ",{\"@type\":\"ItemList\",\"itemListElement\":[" + items + "]}";
        std::string rows, kinds, chapters;
        for (auto& ch : c_.chapters) {
            rows += std::format(R"(<section><h2><a href="../{}"><span class="num">{}</span>{}</a></h2><ul>)", chapter_path(*ch), number(*ch), escape(ch->title));
            for (auto& e : ch->exercises) {
                std::string shown = join({e->concepts.begin(), e->concepts.begin() + static_cast<std::ptrdiff_t>(std::min<std::size_t>(4, e->concepts.size()))}, ", ");
                rows += std::format(
                    R"(<li data-k="{}" data-l="{}" data-t="{}"><a href="../{}#{}"><strong>{}</strong><span class="topics">{}</span></a><span class="kind k-{}">{}</span>{}</li>)", e->kind, e->level,
                    escape(plain(e->id + " " + join(e->concepts, " ") + " " + join(e->libs, " "))), chapter_path(*ch), escape(e->id), inline_html(e->title), escape(plain(shown)), slug(e->kind), e->kind, stars(e->level));
            }
            rows += "</ul></section>\n";
        }
        for (auto* k : toml::tables(texts_, "kind"))
            if (auto name = toml::str(*k, "name"); std::ranges::contains(c_.all, name, &Exercise::kind)) kinds += std::format("<option>{}</option>", escape(name));
        p.vars = {{"rows", rows}, {"kinds", kinds}};
        render(std::move(p));
    }

    void start() {
        Page p{.path = "start/", .tmpl = "start.html", .title = "Get started with cppling: install, commands, reading errors", .description = {}, .schema = {}, .here = "start", .vars = {}};
        p.description = "Install a C++23 compiler on Linux, macOS or Windows, run your first exercise, and learn to read compiler, test and sanitizer messages.";
        p.schema = resource("Guide", "Get started with cppling", p.description, p.path) + "," + breadcrumbs({{"cppling", ""}, {"Get started", p.path}});
        std::string commands;
        for (auto* t : toml::tables(texts_, "command")) commands += "<tr><td><code>" + escape(toml::str(*t, "run")) + "</code></td><td>" + inline_html(toml::str(*t, "text")) + "</td></tr>\n";
        p.vars = {{"commands", commands}};
        render(std::move(p));
    }

    void not_found() {
        render({.path = "404.html", .tmpl = "404.html", .title = "Page not found | cppling", .description = "This page doesn't exist.", .schema = {}, .here = {}, .vars = {}});
    }

    std::string sitemap() const {
        std::string out = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<urlset xmlns=\"http://www.sitemaps.org/schemas/sitemap/0.9\">\n";
        for (auto& u : urls_) out += "  <url><loc>" + escape(u) + "</loc></url>\n";
        return out + "</urlset>\n";
    }

    static std::string manifest() {
        return R"({
  "name": "cppling",
  "description": "Learn C++ by fixing small programs",
  "start_url": "./",
  "scope": "./",
  "display": "minimal-ui",
  "background_color": "#ffffff",
  "theme_color": "#004482",
  "icons": [{ "src": "favicon.svg", "sizes": "any", "type": "image/svg+xml" }]
}
)";
    }
};

}  // namespace

int build_site(const Course& c, const fs::path& out, const std::string& base_url) {
    Site site(c, out, base_url.empty() ? std::string(official) : base_url);
    site.build();
    std::cout << "Wrote " << site.pages() << " pages to " << out.string() << "\n";
    return 0;
}

}  // namespace cppling
