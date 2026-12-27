#include "cli/cli.hpp"

#include <unistd.h>

#include <algorithm>
#include <csignal>
#include <cstdlib>
#include <iostream>

#include "cli/dev.hpp"
#include "core/check.hpp"
#include "core/editor.hpp"
#include "core/process.hpp"
#include "core/state.hpp"
#include "tui/tui.hpp"
#include "ui/logo.hpp"
#include "ui/render.hpp"
#include "ui/ui.hpp"

namespace cppling {
namespace {

using std::string;
using Strings = std::vector<string>;

struct Command {
    const char *name, *arguments, *help;
};
constexpr Command commands[] = {
    {"", "", "open the dashboard"},
    {"watch", "[exercise]", "open the current exercise and check it on every save"},
    {"check", "[exercise]", "check once (--raw: everything the tools print, --all: all you solved)"},
    {"hint", "[exercise]", "show the next hint (--all: all of them)"},
    {"solution", "[exercise]", "show our solution"},
    {"next", "", "go to the next unsolved exercise"},
    {"goto", "<exercise>", "go to any exercise"},
    {"open", "[exercise]", "open the file in your editor"},
    {"list", "[chapter]", "the exercises, and what you have solved"},
    {"stats", "", "XP, rank, streak and progress per chapter"},
    {"reset", "<exercise>", "start an exercise over (your version is backed up)"},
    {"doctor", "", "check that your setup works"},
    {"version", "", "the version of cppling and of your compiler"},
    {"help", "", "show this"},
};

struct Failure : std::runtime_error {
    using std::runtime_error::runtime_error;
};

string usage() {
    string out = ui::bold("Usage") + "\n";
    for (auto& c : commands) {
        string left = string("./cppling ") + c.name + (*c.name ? " " : "") + c.arguments;
        out += "  " + ui::accent(ui::pad(left, 32)) + c.help + "\n";
    }
    return out + "\nLeave out the exercise to use the current one, or name it by its id (vectors1),\nits number (23) or its path (exercises/04_collections/01_vectors1).\n";
}

int edit_distance(std::string_view a, std::string_view b) {
    std::vector<int> row(b.size() + 1);
    for (std::size_t j = 0; j <= b.size(); ++j) row[j] = static_cast<int>(j);
    for (std::size_t i = 1; i <= a.size(); ++i) {
        int diagonal = row[0];
        row[0] = static_cast<int>(i);
        for (std::size_t j = 1; j <= b.size(); ++j) {
            int up = row[j];
            row[j] = std::min({up + 1, row[j - 1] + 1, diagonal + (a[i - 1] != b[j - 1])});
            diagonal = up;
        }
    }
    return row[b.size()];
}

// The most similar word, or "" when nothing is close.
string closest(const string& word, const Strings& options) {
    string best;
    int distance = std::max(2, static_cast<int>(word.size()) / 3) + 1;
    for (auto& o : options)
        if (int d = edit_distance(word, o); d < distance) {
            distance = d;
            best = o;
        }
    return best;
}

class App {
public:
    App(Course& c, State& s) : c_(c), s_(s), columns_(ui::terminal_width()) {}

    Exercise& find(const string& query) const {
        try {
            return c_.find(query);
        } catch (const std::exception& e) {
            Strings ids;
            for (auto* x : c_.all) ids.push_back(x->id);
            auto guess = closest(query, ids);
            throw Failure(string(e.what()) + (guess.empty() || string(e.what()).contains("several") ? "\nSee them all: ./cppling list" : "\nDid you mean " + guess + "?"));
        }
    }
    Exercise& pick(const Strings& args) const { return args.empty() ? s_.current_exercise(c_) : find(args[0]); }

    int check(const Strings& args, bool raw) {
        auto& e = pick(args);
        std::cout << ui::header(c_, e) << "\n" << ui::accent(e.main_file()) << "\n\n" << std::flush;
        bool tty = isatty(STDOUT_FILENO) && ui::colors() != ui::Colors::none;
        if (tty) std::cout << ui::dim("Checking...") << std::flush;
        CheckResult r;
        try {
            r = cppling::check(c_, e);
        } catch (...) {
            if (tty) std::cout << "\r\x1b[K" << std::flush;
            throw;
        }
        if (tty) std::cout << "\r\x1b[K";
        if (raw) std::cout << ui::trim(r.raw) << "\n\n";
        std::cout << ui::result(c_, e, r, columns_) << "\n\n";
        if (!r.passed()) {
            s_.update([&](State& s) {
                s.current = e.id;
                s.advanced = false;
                if (!s.solved(e.id)) ++s.edit(e.id).attempts;
            });
            std::cout << ui::dim("Stuck? ./cppling hint " + e.id) << "\n";
            return 1;
        }
        int xp = 0;
        Exercise* next = nullptr;
        s_.update([&](State& s) {
            xp = s.mark_solved(e);
            next = s.next_unsolved(c_, &e);
            s.current = next ? next->id : e.id;
            s.advanced = next != nullptr;
        });
        if (xp > 0) std::cout << ui::warn("+" + std::to_string(xp) + " XP") << "   " << ui::stats(c_, s_, columns_ - 10) << "\n";
        if (xp > 0 && s_.solved_in(*e.chapter) == static_cast<int>(e.chapter->exercises.size())) std::cout << ui::good("Chapter complete: " + e.chapter->title + " 🎉") << "\n";
        std::cout << ui::dim("Compare with ours: ./cppling solution " + e.id) << "\n";
        if (next) std::cout << "Next up: " << ui::bold(next->title) << "  " << ui::accent(next->main_file()) << "\n";
        else std::cout << "\n" << ui::good("That was the last one. You finished the whole course!") << "\n";
        return 0;
    }

    int check_all() {
        int bad = 0, n = 0;
        for (auto* e : c_.all) {
            if (!s_.solved(e->id)) continue;
            ++n;
            bool ok = cppling::check(c_, *e).passed();
            bad += !ok;
            std::cout << (ok ? ui::good("✓") : ui::bad("✗")) << " " << ui::pad(e->id, 20) << " " << ui::dim(e->title) << std::endl;
        }
        if (n == 0) std::cout << "You haven't solved anything yet. Start with: ./cppling\n";
        else if (bad) std::cout << "\n" << ui::count(static_cast<std::size_t>(bad), "solved exercise") << " no longer pass" << (bad == 1 ? "es" : "") << ".\n";
        else std::cout << "\nEverything you solved still passes.\n";
        return bad ? 1 : 0;
    }

    int hint(const Strings& args, bool all) {
        auto& e = pick(args);
        int total = static_cast<int>(e.hints.size()), shown = 0;
        s_.update([&](State& s) {
            auto& r = s.edit(e.id);
            r.hints = shown = all ? total : std::min(r.hints + 1, total);
        });
        std::cout << ui::header(c_, e) << "\n\n" << ui::hints(e, shown, columns_) << "\n\n";
        if (int left = total - shown) std::cout << ui::dim(std::to_string(left) + " more. Run the command again for the next one.") << "\n";
        else std::cout << ui::dim("That was the last hint. Still stuck? ./cppling solution " + e.id) << "\n";
        return 0;
    }

    int solution(const Strings& args) {
        auto& e = pick(args);
        std::cout << ui::solution(c_, e) << "\n";
        if (!s_.solved(e.id)) {
            s_.update([&](State& s) { s.edit(e.id).peeked = true; });
            std::cout << "\n" << ui::dim("Now close it and write it from memory. That is where the learning happens.") << "\n";
        }
        return 0;
    }

    int next() {
        auto& now = s_.current_exercise(c_);
        if (s_.advanced && !s_.solved(now.id)) return show(now);  // `check` moved on already, so don't skip one
        auto* e = s_.next_unsolved(c_, &now);
        if (e) return show(*e);
        std::cout << "Nothing left: you solved everything!\n";
        return 0;
    }

    int show(const Exercise& e) {
        s_.update([&](State& s) {
            s.current = e.id;
            s.advanced = false;
        });
        std::cout << ui::header(c_, e) << "\n\nOpen  " << ui::accent(e.main_file()) << "\nThen  ./cppling check\n";
        return 0;
    }

    int open(const Strings& args) {
        auto& e = pick(args);
        auto cmd = editor_command(c_.root / e.main_file());
        if (!cmd) throw Failure("I don't know your editor. Set CPPLING_EDITOR (for example: export CPPLING_EDITOR=code), or open " + e.main_file() + " yourself.");
        show(e);
        std::cout << std::flush;
        if (!run_editor(*cmd)) throw Failure("the editor '" + cmd->argv[0] + "' couldn't be started, or it reported an error");
        return 0;
    }

    int list(const Strings& args) {
        auto& now = s_.current_exercise(c_);
        bool any = false;
        int i = 0;
        for (auto& ch : c_.chapters) {
            ++i;
            if (!args.empty() && args[0] != std::to_string(i) && !ui::lower(ch->id + " " + ch->title).contains(ui::lower(args[0]))) continue;
            std::cout << (any ? "\n" : "") << ui::title(std::to_string(i) + ". " + ch->title) << "  " << ui::dim(std::to_string(s_.solved_in(*ch)) + "/" + std::to_string(ch->exercises.size())) << "\n";
            any = true;
            for (auto& e : ch->exercises) {
                auto number = std::to_string(e->number);
                std::cout << "  " << ui::mark(s_, *e, &now) << " " << string(3 - std::min<std::size_t>(3, number.size()), ' ') << number << "  " << ui::pad(e->id, 18) << " " << ui::dim(e->title) << "\n";
            }
        }
        if (!any) throw Failure("no chapter matches '" + args[0] + "'. See them all: ./cppling list");
        return 0;
    }

    int stats() {
        std::cout << ui::stats(c_, s_, columns_) << "\n";
        string part;
        for (auto& ch : c_.chapters) {
            if (ch->part != part) std::cout << "\n" << ui::bold(part = ch->part) << "\n";
            int done = s_.solved_in(*ch), total = static_cast<int>(ch->exercises.size());
            std::cout << "  " << ui::pad(ch->title, 30) << " " << ui::bar(done, total, 20) << " " << done << "/" << total << "\n";
        }
        return 0;
    }

    int reset(const Strings& args) {
        if (args.empty()) throw Failure("which exercise? For example: ./cppling reset hello");
        auto& e = find(args[0]);
        auto backup = reset_exercise(c_, e);
        s_.update([&](State& s) {
            s.records.erase(e.id);
            s.current = e.id;
            s.advanced = false;
        });
        std::cout << ui::good("✓") << " " << e.id << " is back to its starting point.\n";
        std::cout << ui::dim("  Your version is saved in " + fs::relative(backup, c_.root).string()) << "\n";
        return 0;
    }

    int doctor() {
        bool ready = true;
        auto report = [&](bool ok, bool needed, const string& what, const string& help = "") {
            std::cout << (ok ? ui::good("✓") : needed ? ui::bad("✗") : ui::warn("!")) << " " << what << "\n";
            if (!ok) std::cout << ui::indent(ui::prose(help, columns_ - 4), "    ") << "\n";
            if (!ok && needed) ready = false;
            std::cout << std::flush;
        };
        auto& t = toolchain();
        report(true, true, "Compiler: " + t.cxx + ", " + t.version + (t.libcxx ? " (libc++)" : " (libstdc++)"));

        fs::path dir = c_.root / ".cppling" / ("doctor-" + std::to_string(getpid()));
        fs::create_directories(dir);
        auto build_and_run = [&](const string& name, const string& source, const Strings& flags) {
            write_file(dir / (name + ".cpp"), source);
            Strings cmd{t.cxx, "-std=c++23", "-g", "-pthread"};
            cmd.insert(cmd.end(), flags.begin(), flags.end());
            cmd.insert(cmd.end(), t.link.begin(), t.link.end());
            cmd.insert(cmd.end(), {name + ".cpp", "-o", name});
            ProcessOptions o;
            o.cwd = dir;
            auto r = run_process(cmd, o);
            if (!r.ok()) return r;
            o.fixed_addresses = true;
            o.timeout = std::chrono::seconds(20);
            return run_process({(dir / name).string()}, o);
        };
        auto cxx23 = build_and_run("cxx23", "#include <expected>\n#include <format>\n#include <iostream>\n#include <ranges>\nint main() {\n    std::expected<int, int> e = 42;\n    std::cout << std::format(\"{}\", *e);\n}\n", {});
        report(cxx23.ok() && cxx23.output == "42", true, "C++23 works",
               "The compiler or its standard library is too old. You need GCC 13 or newer, or Clang 19 or newer. If you have one under another name: `CPPLING_CXX=g++-14 ./cppling doctor`\n" + ui::clip(cxx23.output, 6));
        // Each program has the mistake its sanitizer must find.
        auto asan = build_and_run("asan", "int main() {\n    int* p = new int(1);\n    delete p;\n    return *p;\n}\n", {"-fsanitize=address,undefined"});
        report(asan.output.contains("heap-use-after-free"), true, "AddressSanitizer finds memory errors", "Install the compiler's sanitizer libraries (Fedora: `sudo dnf install libasan libubsan`).\n" + ui::clip(asan.output, 6));
        auto ubsan = build_and_run("ubsan", "#include <climits>\nint main(int n, char**) {\n    return INT_MAX + n;\n}\n", {"-fsanitize=address,undefined"});
        report(ubsan.output.contains("signed integer overflow"), true, "UndefinedBehaviorSanitizer finds undefined behaviour", "Install the compiler's sanitizer libraries (Fedora: `sudo dnf install libasan libubsan`).\n" + ui::clip(ubsan.output, 6));
#ifndef __APPLE__
        auto lsan = build_and_run("lsan", "int main() {\n    int* volatile p = new int(1);\n    p = nullptr;\n    return p != nullptr;\n}\n", {"-fsanitize=address"});
        report(lsan.output.contains("detected memory leaks"), false, "LeakSanitizer finds memory leaks", "Optional. It can't run inside a debugger and in some containers, so leaks may go unnoticed.\n" + ui::clip(lsan.output, 6));
#endif
        auto tsan = build_and_run("tsan", "#include <thread>\nint n;\nvoid count() {\n    for (int i = 0; i < 100000; ++i) ++n;\n}\nint main() {\n    std::thread a(count), b(count);\n    a.join();\n    b.join();\n}\n", {"-fsanitize=thread"});
        report(tsan.output.contains("data race"), false, "ThreadSanitizer finds data races", "The concurrency chapters need it. On Fedora: `sudo dnf install libtsan`. If it says \"unexpected memory mapping\": `sudo sysctl vm.mmap_rnd_bits=28`\n" + ui::clip(tsan.output, 6));
        std::error_code ec;
        fs::remove_all(dir, ec);

        auto first_line = [](const Strings& cmd) {
            auto out = run_process(cmd).output;
            return out.substr(0, out.find('\n'));
        };
        bool cmake = have_program("cmake");
        report(cmake, false, cmake ? "CMake: " + first_line({"cmake", "--version"}) : "CMake isn't installed", "Only the CMake chapter needs it. Ubuntu/Debian: `sudo apt install cmake`, macOS: `brew install cmake`");
        bool git = have_program("git");
        report(git, false, git ? "Git: " + first_line({"git", "--version"}) : "Git isn't installed", "You need it to get new exercises.");
        auto editor = editor_command("x");
        report(editor.has_value(), false, editor ? "Editor: " + editor->argv[0] : "No editor found", "Optional. Set `CPPLING_EDITOR` (for example `export CPPLING_EDITOR=code`), so cppling can open files for you.");
        report(true, true, "Course: " + ui::count(c_.all.size(), "exercise") + " in " + ui::count(c_.chapters.size(), "chapter"));
        std::cout << "\n" << (ready ? "You're ready. Start with: " + ui::bold("./cppling") : ui::bad("Fix the lines marked ✗, then run this again.")) << "\n";
        return ready ? 0 : 1;
    }

private:
    Course& c_;
    State& s_;
    int columns_;
};

extern "C" void stop_processes(int) {
    if (cancel_requested) _exit(130);  // the second Ctrl+C doesn't wait
    cancel_requested = true;
}

int run(Strings args) {
    string name = args.empty() ? "" : args[0];
    if (!args.empty()) args.erase(args.begin());
    if (name == "help" || name == "-h" || name == "--help") {
        std::cout << ui::banner() << "\n\nLearn C++ by fixing small programs, in your own editor.\n\n" << usage();
        return 0;
    }
    if (name == "version" || name == "--version" || name == "-v") {
        std::cout << "cppling " << version << "\n" << toolchain().version << "\n";
        return 0;
    }
    static const std::pair<const char*, const char*> aliases[] = {{"run", "check"}, {"test", "check"}, {"verify", "check"}, {"hints", "hint"}, {"start", "goto"}, {"edit", "open"}, {"ls", "list"}, {"progress", "stats"}, {"tui", ""}};
    for (auto& [from, to] : aliases)
        if (name == from) name = to;
    Strings names{"dev"};
    for (auto& c : commands) names.push_back(c.name);
    const char* set = std::getenv("CPPLING_ROOT");
    auto root = set && *set ? fs::path(set) : find_root(fs::current_path());
    if (std::ranges::find(names, name) == names.end()) {
        auto guess = closest(name, names);
        string message = "there is no command '" + name + "'.";
        if (!guess.empty()) message += " Did you mean ./cppling " + guess + "?";
        throw Failure(message + "\nSee all commands: ./cppling help");
    }

    auto c = load_course(root);
    if (name == "dev") return dev_command(c, args);

    bool raw = false, all = false;
    for (auto& a : args) {
        if (!a.starts_with("-")) continue;
        if (a == "--raw" && name == "check") raw = true;
        else if (a == "--all" && (name == "check" || name == "hint")) all = true;
        else throw Failure("'" + a + "' isn't an option of " + (name.empty() ? "the dashboard" : "'" + name + "'") + ".\nSee all commands: ./cppling help");
    }
    std::erase_if(args, [](auto& a) { return a.starts_with("-"); });
    if (args.size() > 1 && name != "list") throw Failure("one exercise at a time, please: ./cppling " + name + " " + args[0]);

    if (c.all.empty()) throw Failure("the course has no exercises");
    auto s = State::load(root);
    if (!s.warning.empty()) std::cerr << ui::warn(s.warning) << "\n\n";
    App app(c, s);
    if (name.empty() || name == "watch") {
        if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO)) throw Failure("the dashboard needs an interactive terminal.\nWithout one, use for example: ./cppling check, ./cppling next, ./cppling help");
        if (!args.empty()) {
            auto& e = app.find(args[0]);
            s.update([&](State& now) { now.current = e.id; });
        }
        return tui::run(c, s, name == "watch" || !args.empty());
    }
    if (name == "check") return all ? app.check_all() : app.check(args, raw);
    if (name == "hint") return app.hint(args, all);
    if (name == "solution") return app.solution(args);
    if (name == "next") return app.next();
    if (name == "goto") {
        if (args.empty()) throw Failure("which exercise? For example: ./cppling goto hello");
        return app.show(app.find(args[0]));
    }
    if (name == "open") return app.open(args);
    if (name == "list") return app.list(args);
    if (name == "stats") return app.stats();
    if (name == "reset") return app.reset(args);
    return app.doctor();
}

}  // namespace

int run_cli(const std::vector<std::string>& args) {
    ui::set_colors(ui::detect_colors());
    for (int s : {SIGINT, SIGTERM, SIGHUP}) std::signal(s, stop_processes);
    try {
        return run(args);
    } catch (const Cancelled&) {
        std::cerr << "\nStopped.\n";
        return 130;
    } catch (const std::exception& e) {
        std::cerr << ui::bad("cppling: ") << e.what() << "\n";
        return 1;
    }
}

}  // namespace cppling
