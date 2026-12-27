#include "cli/dev.hpp"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <future>
#include <iostream>
#include <mutex>
#include <thread>

#include "core/check.hpp"
#include "core/process.hpp"
#include "core/state.hpp"
#include "site/site.hpp"
#include "tui/terminal.hpp"
#include "tui/tui.hpp"
#include "ui/ui.hpp"

namespace cppling {
namespace {

using Strings = std::vector<std::string>;

unsigned workers() { return std::max(2u, std::thread::hardware_concurrency() / 2); }

// Every exercise must start unsolved, and every solution must pass.
int verify(const Course& c, const Strings& filters) {
    std::vector<Exercise*> todo;
    for (auto* e : c.all)
        if (filters.empty() || std::ranges::any_of(filters, [&](auto& f) { return (e->rel_dir() + " " + e->id).contains(f); })) todo.push_back(e);
    if (todo.empty()) {
        std::cerr << "nothing matches\n";
        return 1;
    }
    std::mutex m;
    std::atomic<std::size_t> next = 0;
    std::size_t finished = 0;
    Strings failures;
    auto worker = [&] {
        for (std::size_t i; (i = next++) < todo.size();) {
            const auto& e = *todo[i];
            std::string problem;
            try {
                if (auto s = check_solution(c, e); !s.passed())
                    problem = "the solution doesn't pass: " + s.summary + "\n" + (s.raw.empty() ? s.detail : s.raw);
                else if (!s.warnings.empty())
                    problem = "the solution compiles with warnings:\n" + s.warnings[0].file + ":" + std::to_string(s.warnings[0].line) + ": " + s.warnings[0].message;
                else if (auto r = check(c, e); r.passed())
                    problem = "the exercise passes before anybody solved it";
                else if (r.stage == Stage::setup)
                    problem = "the exercise can't be checked: " + r.summary + "\n" + r.detail;
            } catch (const Cancelled&) {
                throw;
            } catch (const std::exception& err) {
                problem = err.what();
            }
            std::scoped_lock l(m);
            std::cout << (problem.empty() ? "ok    " : "FAIL  ") << ++finished << "/" << todo.size() << "  " << e.rel_dir() << " (" << e.id << ")" << std::endl;
            if (!problem.empty()) {
                std::cout << problem.substr(0, 6000) << std::endl;
                failures.push_back(e.id);
            }
        }
    };
    std::vector<std::future<void>> pool;
    for (unsigned i = 0; i < workers(); ++i) pool.push_back(std::async(std::launch::async, worker));
    for (auto& p : pool) p.get();
    std::cout << "\n" << todo.size() - failures.size() << " of " << todo.size() << " exercises are fine\n";
    for (auto& f : failures) std::cout << "  fix: " << f << "\n";
    return failures.empty() ? 0 : 1;
}

// The list of chapters in the README. False when it has no place for it.
enum class Table { missing, current, outdated };
Table course_table(const Course& c, bool write) {
    constexpr std::string_view begin = "<!-- course:begin -->\n", end = "<!-- course:end -->";
    auto path = c.root / "README.md";
    if (!fs::exists(path)) return Table::missing;
    auto text = read_file(path);
    auto a = text.find(begin), b = text.find(end);
    if (a == std::string::npos || b == std::string::npos || b < a) return Table::missing;
    std::string t = "**" + ui::count(c.all.size(), "exercise") + " in " + ui::count(c.chapters.size(), "chapter") + ".**\n", part;
    int i = 0;
    for (auto& ch : c.chapters) {
        if (ch->part != part) t += "\n### " + (part = ch->part) + "\n\n| | Chapter | Exercises | You'll meet |\n|--:|---|--:|---|\n";
        std::string topics;
        Strings seen;
        for (auto& e : ch->exercises) {
            if (e->concepts.empty() || std::ranges::find(seen, e->concepts.front()) != seen.end()) continue;
            seen.push_back(e->concepts.front());
            topics += (topics.empty() ? "" : ", ") + ui::replace_all(e->concepts.front(), "|", "\\|");
        }
        topics = ui::replace_all(ui::replace_all(topics, "<", "&lt;"), "*", "\\*");
        t += "| " + std::to_string(++i) + " | [" + ch->title + "](exercises/" + ch->id + ") | " + std::to_string(ch->exercises.size()) + " | " + topics + " |\n";
    }
    auto updated = text.substr(0, a + begin.size()) + t + "\n" + text.substr(b);
    if (updated == text) return Table::current;
    if (write) write_file(path, updated);
    return Table::outdated;
}

int snapshot(const Course& c) {
    if (std::getenv("CPPLING_CHAPTERS")) {
        write_originals(c);
        std::cout << "Stored " << c.all.size() << " exercises. The README stays as it is, because CPPLING_CHAPTERS is set\n";
        return 0;
    }
    write_originals(c);
    std::cout << "Stored " << ui::count(c.all.size(), "exercise") << " in curriculum/originals\n";
    switch (course_table(c, true)) {
        case Table::missing: std::cout << "README.md has no course:begin and course:end markers, so no table was written\n"; break;
        case Table::current: std::cout << "The course table in README.md was up to date\n"; break;
        case Table::outdated: std::cout << "Updated the course table in README.md\n"; break;
    }
    return 0;
}

int snapshot_check(const Course& c) {
    auto diff = originals_diff(c);
    for (auto& d : diff) std::cout << "differs from its original: " << d << "\n";
    bool table = !std::getenv("CPPLING_CHAPTERS") && course_table(c, false) == Table::outdated;
    if (table) std::cout << "the course table in README.md is out of date\n";
    if (diff.empty() && !table) {
        std::cout << "The originals and the README are up to date\n";
        return 0;
    }
    std::cout << "Run: ./cppling dev snapshot\n";
    return 1;
}

// Builds tests/*.cpp with everything in src except main.cpp, and runs them.
int run_tests(const Course& c, const Strings& args) {
    fs::path dir = c.root / ".cppling" / "tests";
    fs::create_directories(dir);
    std::vector<std::pair<fs::path, fs::path>> todo;  // source, object
    fs::file_time_type newest_header{};
    for (const char* folder : {"src", "tests"})
        for (auto& f : fs::recursive_directory_iterator(c.root / folder)) {
            if (f.path().extension() == ".hpp") newest_header = std::max(newest_header, f.last_write_time());
            if (f.path().extension() != ".cpp" || f.path() == c.root / "src" / "main.cpp") continue;
            auto name = ui::replace_all(fs::relative(f.path(), c.root).generic_string(), "/", "_");
            todo.emplace_back(f.path(), dir / (name + ".o"));
        }
    std::ranges::sort(todo);
    Strings link{toolchain().cxx, "-fsanitize=address,undefined", "-pthread"};
    for (auto& [_, obj] : todo) link.push_back(obj.string());
    std::erase_if(todo, [&](auto& t) { return fs::exists(t.second) && fs::last_write_time(t.second) > std::max(fs::last_write_time(t.first), newest_header); });

    std::cout << "Compiling " << ui::count(todo.size(), "file") << " with " << toolchain().cxx << "...\n" << std::flush;
    std::atomic<std::size_t> next = 0;
    std::atomic<bool> ok = true;
    std::mutex m;
    std::vector<std::future<void>> pool;
    for (unsigned i = 0; i < std::max(2u, std::thread::hardware_concurrency()); ++i)
        pool.push_back(std::async(std::launch::async, [&] {
            for (std::size_t k; (k = next++) < todo.size();) {
                auto r = run_process({toolchain().cxx, "-std=c++23", "-O0", "-g", "-Wall", "-Wextra", "-Wno-missing-field-initializers", "-fsanitize=address,undefined", "-fno-sanitize-recover=undefined", "-Isrc",
                                      "-isystem", "third_party/doctest/include", "-c", todo[k].first.string(), "-o", todo[k].second.string()},
                                     {.cwd = c.root, .input = "", .timeout = std::chrono::seconds(600), .env = {}});
                std::scoped_lock l(m);
                if (!r.output.empty()) std::cout << r.output << std::flush;
                if (!r.ok()) {
                    std::cout << "Could not compile " << todo[k].first.string() << "\n";
                    ok = false;
                    std::error_code ec;
                    fs::remove(todo[k].second, ec);
                }
            }
        }));
    for (auto& p : pool) p.get();
    if (!ok) return 1;
    auto binary = (dir / "tests").string();
    std::ranges::copy(toolchain().link, std::back_inserter(link));
    link.insert(link.end(), {"-o", binary});
    if (auto r = run_process(link); !r.ok()) {
        std::cout << r.output << "The tests could not be linked\n";
        return 1;
    }
    Strings cmd{binary};
    cmd.insert(cmd.end(), args.begin(), args.end());
    ProcessOptions o;
    o.cwd = c.root;
    o.timeout = std::chrono::seconds(300);
    o.fixed_addresses = true;
    auto r = run_process(cmd, o);
    std::cout << r.output << std::flush;
    if (r.timed_out) std::cout << "The tests were stopped after " << o.timeout.count() << " seconds\n";
    if (r.signal) std::cout << "The tests crashed with signal " << r.signal << "\n";
    return r.ok() ? 0 : 1;
}

// dev --render 120x40 [keys...]: one frame of the dashboard as text.
int render(const Course& c, const Strings& args) {
    int w = 0, h = 0;
    if (args.empty() || std::sscanf(args[0].c_str(), "%dx%d", &w, &h) != 2 || w < 1 || h < 1 || w > 500 || h > 500) {
        std::cerr << "usage: ./cppling dev --render 120x40 [key...]   (keys: down, enter, esc, h, /, ...)\n";
        return 2;
    }
    auto s = State::load(c.root);
    std::cout << tui::render(c, s, w, h, {args.begin() + 1, args.end()});
    return 0;
}

}  // namespace

int dev_command(const Course& c, const std::vector<std::string>& args) {
    std::string cmd = args.empty() ? "" : args[0];
    Strings rest(args.empty() ? args.end() : args.begin() + 1, args.end());
    if (cmd == "verify") return verify(c, rest);
    if (cmd == "snapshot") return snapshot(c);
    if (cmd == "snapshot-check") return snapshot_check(c);
    if (cmd == "test") return run_tests(c, rest);
    if (cmd == "site" && !rest.empty()) return build_site(c, rest[0], rest.size() > 1 ? rest[1] : "");
    if (cmd == "--render" || cmd == "render") return render(c, rest);
    std::cerr << "For authors of exercises, see CONTRIBUTING.md:\n"
                 "  ./cppling dev verify [filter...]      exercises start unsolved, solutions pass\n"
                 "  ./cppling dev snapshot                store the originals, update the README\n"
                 "  ./cppling dev snapshot-check          are both up to date?\n"
                 "  ./cppling dev test [doctest options]  the tests of cppling itself\n"
                 "  ./cppling dev site <folder> [url]     build the website\n"
                 "  ./cppling dev --render 120x40 [key..] print one frame of the dashboard\n";
    return 2;
}

}  // namespace cppling
