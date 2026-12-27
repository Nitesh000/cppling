#include "core/course.hpp"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>

#include "core/toml.hpp"

namespace cppling {

std::string Exercise::rel_dir() const { return "exercises/" + chapter->id + "/" + dir; }
std::string Exercise::rel_solution() const { return "solutions/" + chapter->id + "/" + dir; }
std::string Exercise::main_file() const { return rel_dir() + "/" + edit.front(); }

std::string read_file(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    if (!in) throw std::runtime_error("cannot read " + p.string());
    std::ostringstream out;
    out << in.rdbuf();
    return std::move(out).str();
}

void write_file(const fs::path& p, std::string_view text) {
    if (p.has_parent_path()) fs::create_directories(p.parent_path());
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    out << text;
    if (!out.flush()) throw std::runtime_error("cannot write " + p.string());
}

fs::path find_root(fs::path from) {
    from = fs::absolute(from);
    while (true) {
        if (fs::exists(from / "curriculum") && fs::exists(from / "exercises")) return from;
        if (from == from.parent_path())
            throw std::runtime_error("this doesn't look like a cppling folder: run the command from inside your clone");
        from = from.parent_path();
    }
}

namespace {

Mode parse_mode(const std::string& s) {
    if (s == "run") return Mode::run;
    if (s == "test") return Mode::test;
    if (s == "mutate") return Mode::mutate;
    if (s == "cmake") return Mode::cmake;
    throw std::runtime_error("unknown mode '" + s + "'");
}

std::vector<fs::path> sorted_files(const fs::path& dir, bool recursive) {
    std::vector<fs::path> out;
    if (!fs::exists(dir)) return out;
    if (recursive) {
        for (auto& e : fs::recursive_directory_iterator(dir))
            if (e.is_regular_file()) out.push_back(e.path());
    } else {
        for (auto& e : fs::directory_iterator(dir))
            if (e.is_regular_file()) out.push_back(e.path());
    }
    std::ranges::sort(out);
    return out;
}

std::unique_ptr<Exercise> read_exercise(const toml::Table& t) {
    static const std::set<std::string> kinds{"fix",         "complete", "predict",  "debug",
                                             "write tests", "optimize", "refactor", "project"};
    static const std::set<std::string, std::less<>> known{
        "id",    "dir",   "title",    "kind",     "mode",    "level", "edit", "concepts", "docs",  "hints",
        "expect", "input", "sanitize", "optimize", "timeout", "flags", "libs", "mutant"};
    auto e = std::make_unique<Exercise>();
    e->id = toml::str(t, "id");
    try {
        for (auto& [key, _] : t)
            if (!known.contains(key)) throw std::runtime_error("unknown key '" + key + "'");
        e->dir = toml::str(t, "dir");
        e->title = toml::str(t, "title");
        e->kind = toml::str(t, "kind");
        if (!kinds.contains(e->kind)) throw std::runtime_error("unknown kind '" + e->kind + "'");
        e->mode = parse_mode(toml::str(t, "mode"));
        e->level = static_cast<int>(toml::integer(t, "level", 1));
        if (e->level < 1 || e->level > 5) throw std::runtime_error("level must be 1 to 5");
        e->edit = toml::strings(t, "edit");
        e->concepts = toml::strings(t, "concepts");
        e->docs = toml::strings(t, "docs");
        e->hints = toml::strings(t, "hints");
        e->expect = toml::str(t, "expect");
        e->input = toml::str(t, "input");
        e->sanitize = toml::str(t, "sanitize", "address");
        if (e->sanitize != "address" && e->sanitize != "thread" && e->sanitize != "none")
            throw std::runtime_error("sanitize must be address, thread or none");
        e->optimize = toml::boolean(t, "optimize");
        e->timeout = static_cast<int>(toml::integer(t, "timeout", 10));
        e->flags = toml::strings(t, "flags");
        e->libs = toml::strings(t, "libs");
        for (auto* m : toml::tables(t, "mutant"))
            e->mutants.push_back({toml::str(*m, "desc"), toml::str(*m, "file"), toml::str(*m, "old"), toml::str(*m, "new")});
        if (e->id.empty() || e->dir.empty() || e->title.empty()) throw std::runtime_error("id, dir and title are required");
        if (e->edit.empty()) throw std::runtime_error("edit must name at least one file");
        if (e->hints.size() < 2 || e->hints.size() > 5) throw std::runtime_error("needs two to five hints");
        if (e->mode == Mode::run && e->expect.empty()) throw std::runtime_error("run mode needs expect");
        if (e->mode == Mode::mutate && e->mutants.empty()) throw std::runtime_error("mutate mode needs [[exercise.mutant]]");
    } catch (const std::exception& err) {
        throw std::runtime_error("exercise '" + e->id + "': " + err.what());
    }
    return e;
}

}  // namespace

Course load_course(const fs::path& root) {
    Course c;
    c.root = fs::absolute(root);
    std::set<std::string> seen;
    for (auto& file : sorted_files(c.root / "curriculum", false)) {
        if (file.extension() != ".toml") continue;
        // For authors: CPPLING_CHAPTERS=03_functions,04_collections loads only those.
        if (const char* only = std::getenv("CPPLING_CHAPTERS"); only && !std::string(only).contains(file.stem().string())) continue;
        try {
            auto t = toml::parse(read_file(file));
            auto ch = std::make_unique<Chapter>();
            ch->id = toml::str(t, "id");
            ch->title = toml::str(t, "title");
            ch->part = toml::str(t, "part");
            ch->summary = toml::str(t, "summary");
            if (ch->id != file.stem()) throw std::runtime_error("the chapter id must match the file name");
            for (auto* ex : toml::tables(t, "exercise")) {
                auto e = read_exercise(*ex);
                if (!seen.insert(e->id).second) throw std::runtime_error("duplicate exercise id '" + e->id + "'");
                e->chapter = ch.get();
                c.all.push_back(e.get());
                e->number = static_cast<int>(c.all.size());
                ch->exercises.push_back(std::move(e));
            }
            c.chapters.push_back(std::move(ch));
        } catch (const std::exception& err) {
            throw std::runtime_error("curriculum/" + file.filename().string() + ": " + err.what());
        }
    }
    if (c.chapters.empty()) throw std::runtime_error("no curriculum files found in " + (c.root / "curriculum").string());
    return c;
}

Exercise& Course::find(std::string_view query) const {
    std::string q(query);
    for (auto* e : all)
        if (e->id == q || std::to_string(e->number) == q) return *e;
    std::error_code ec;
    for (const auto& base : {fs::current_path(), root}) {
        auto rel = fs::relative(fs::weakly_canonical(base / q, ec), root, ec).generic_string();
        for (auto* e : all)
            if (rel == e->rel_dir() || rel.starts_with(e->rel_dir() + "/") || rel == e->rel_solution() || rel.starts_with(e->rel_solution() + "/")) return *e;
    }
    std::vector<Exercise*> hits;
    for (auto* e : all)
        if (e->id.contains(q)) hits.push_back(e);
    if (hits.size() == 1) return *hits.front();
    std::string msg = "there is no exercise called '" + q + "'";
    if (!hits.empty()) {
        msg = "'" + q + "' fits several exercises:";
        for (std::size_t i = 0; i < std::min<std::size_t>(hits.size(), 8); ++i) msg += " " + hits[i]->id;
    }
    throw std::runtime_error(msg);
}

// ---- originals ------------------------------------------------------------
// The archive format is Go's txtar: "-- path --" lines followed by content.

namespace {

fs::path archive_path(const Course& c, const Chapter& ch) { return c.root / "curriculum" / "originals" / (ch.id + ".txtar"); }

std::string make_archive(const Course& c, const Chapter& ch) {
    std::string out;
    for (auto& e : ch.exercises)
        for (auto& f : sorted_files(c.root / e->rel_dir(), true)) {
            std::string text = read_file(f);
            if (!text.ends_with('\n')) text += '\n';
            out += "-- " + fs::relative(f, c.root).generic_string() + " --\n" + text;
        }
    return out;
}

std::map<std::string, std::string> parse_archive(const std::string& text) {
    std::map<std::string, std::string> files;
    std::string* current = nullptr;
    std::istringstream in(text);
    for (std::string line; std::getline(in, line);) {
        if (line.starts_with("-- exercises/") && line.ends_with(" --"))
            current = &files[line.substr(3, line.size() - 6)];
        else if (current)
            *current += line + "\n";
    }
    return files;
}

}  // namespace

void write_originals(const Course& c) {
    for (auto& ch : c.chapters) write_file(archive_path(c, *ch), make_archive(c, *ch));
}

std::vector<std::string> originals_diff(const Course& c) {
    std::vector<std::string> out;
    for (auto& ch : c.chapters) {
        auto path = archive_path(c, *ch);
        auto stored = fs::exists(path) ? parse_archive(read_file(path)) : std::map<std::string, std::string>{};
        auto actual = parse_archive(make_archive(c, *ch));
        std::set<std::string> names;
        for (auto& [k, _] : stored) names.insert(k);
        for (auto& [k, _] : actual) names.insert(k);
        for (auto& n : names)
            if (!stored.contains(n) || !actual.contains(n) || stored[n] != actual[n]) out.push_back(n);
    }
    return out;
}

fs::path reset_exercise(const Course& c, const Exercise& e) {
    auto archive = parse_archive(read_file(archive_path(c, *e.chapter)));
    auto stamp = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    fs::path backup = c.root / ".cppling" / "backups" / (e.id + "-" + std::to_string(stamp));
    const std::string prefix = e.rel_dir() + "/";
    bool found = false;
    for (auto& [path, text] : archive) {
        if (!path.starts_with(prefix)) continue;
        found = true;
        if (fs::exists(c.root / path)) write_file(backup / path.substr(prefix.size()), read_file(c.root / path));
        write_file(c.root / path, text);
    }
    if (!found) throw std::runtime_error("no original is stored for '" + e.id + "'");
    return backup;
}

}  // namespace cppling
