#include "core/check.hpp"

#include <unistd.h>

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <future>
#include <mutex>
#include <thread>
#include <sstream>

#include "core/process.hpp"

namespace cppling {
namespace {

using Strings = std::vector<std::string>;

struct Library {
    const char* name;
    Strings sources;       // relative to the root
    Strings private_flags; // only for compiling the library itself
    Strings link;
    bool plain = false;    // compiled once, without sanitizers, for everybody
};

const std::vector<Library>& libraries() {
    static const std::vector<Library> all{
        {"doctest_main", {"support/doctest_main.cpp"}, {}, {}},
        {"gtest",
         {"third_party/googletest/gtest_src/src/gtest-all.cc", "third_party/googletest/gmock_src/src/gmock-all.cc",
          "third_party/googletest/gmock_src/src/gmock_main.cc"},
         {"-Ithird_party/googletest/gtest_src", "-Ithird_party/googletest/gmock_src"},
         {}},
        {"benchmark", {"third_party/benchmark/src/*.cc"}, {"-DHAVE_STD_REGEX", "-DBENCHMARK_VERSION=\"1.9.1\""}, {}},
        {"sqlite3", {"third_party/sqlite3/sqlite3.c"}, {"-DSQLITE_THREADSAFE=1"}, {"-ldl"}, true},
    };
    return all;
}

const Library& library(const std::string& name) {
    for (auto& l : libraries())
        if (name == l.name) return l;
    throw std::runtime_error("unknown library '" + name + "'");
}

std::string strip_right(std::string s) {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.pop_back();
    return s;
}

// Trailing spaces and blank lines at the end never decide right or wrong.
std::string normalize(const std::string& text) {
    std::istringstream in(text);
    std::string out;
    for (std::string line; std::getline(in, line);) out += strip_right(line) + "\n";
    return strip_right(out);
}

Strings sanitizer_flags(const Exercise& e) {
    if (e.optimize || e.sanitize == "none") return {};
    if (e.sanitize == "thread") return {"-fsanitize=thread"};
    return {"-fsanitize=address,undefined", "-fno-sanitize-recover=undefined"};
}

Strings base_flags(const Exercise& e) {
    Strings f{e.optimize ? "-O2" : (e.sanitize == "thread" ? "-O1" : "-O0"), "-g", "-pthread", "-fno-omit-frame-pointer"};
    std::ranges::copy(sanitizer_flags(e), std::back_inserter(f));
    return f;
}

Strings include_flags(const Course& c) {
    Strings f{"-I" + (c.root / "support" / "include").string()};
    std::vector<std::string> dirs;
    for (auto& d : fs::directory_iterator(c.root / "third_party"))
        if (fs::exists(d.path() / "include")) dirs.push_back((d.path() / "include").string());
    std::ranges::sort(dirs);
    for (auto& d : dirs) {
        f.push_back("-isystem");
        f.push_back(d);
    }
    f.insert(f.end(), {"-DASIO_STANDALONE", "-DSPDLOG_FMT_EXTERNAL", "-DFMT_HEADER_ONLY"});
    return f;
}

Strings standard_flags() {
    Strings f{"-std=c++23"};
    if (toolchain().libcxx) f.push_back("-fexperimental-library");  // std::jthread on older libc++
    return f;
}

std::vector<fs::path> expand(const fs::path& root, const std::string& pattern) {
    if (!pattern.contains('*')) return {root / pattern};
    fs::path p(pattern);
    std::vector<fs::path> out;
    for (auto& e : fs::directory_iterator(root / p.parent_path()))
        if (e.path().extension() == p.extension() && e.path().filename() != "benchmark_main.cc") out.push_back(e.path());
    std::ranges::sort(out);
    return out;
}

// Compiled libraries are kept in .cppling/cache, one set per combination of
// flags, so only the first exercise that needs one waits for it.
Strings library_objects(const Course& c, const Exercise& e, const Library& lib) {
    static std::mutex m;
    std::scoped_lock lock(m);
    auto flags = lib.plain ? Strings{"-O1", "-pthread"} : base_flags(e);
    // No debug information for libraries: next to theirs, GCC's sanitizers fail
    // to find the line numbers of the learner's own header files.
    std::erase(flags, "-g");
    std::string key = toolchain().cxx + toolchain().version;
    for (auto& f : flags) key += f;
    std::ostringstream name;
    name << lib.name << "-" << std::hex << std::hash<std::string>{}(key);
    fs::path dir = c.root / ".cppling" / "cache" / name.str();
    Strings objects;
    std::vector<std::pair<Strings, fs::path>> jobs;
    for (auto& pattern : lib.sources)
        for (auto& src : expand(c.root, pattern)) {
            fs::path obj = dir / (src.stem().string() + ".o");
            objects.push_back(obj.string());
            if (fs::exists(obj) && fs::last_write_time(obj) >= fs::last_write_time(src)) continue;
            bool is_c = src.extension() == ".c";
            Strings cmd{is_c ? toolchain().cc : toolchain().cxx};
            if (!is_c) std::ranges::copy(standard_flags(), std::back_inserter(cmd));
            std::ranges::copy(flags, std::back_inserter(cmd));
            std::ranges::copy(lib.private_flags, std::back_inserter(cmd));
            std::ranges::copy(include_flags(c), std::back_inserter(cmd));
            // Write to a private name first, so parallel runs never see half a file.
            fs::path tmp = obj.string() + "." + std::to_string(getpid());
            cmd.insert(cmd.end(), {"-w", "-c", src.string(), "-o", tmp.string()});
            jobs.emplace_back(std::move(cmd), tmp);
        }
    if (jobs.empty()) return objects;
    fs::create_directories(dir);
    std::vector<std::future<ProcessResult>> running;
    for (auto& [cmd, tmp] : jobs)
        running.push_back(std::async(std::launch::async, [&c, &cmd] { return run_process(cmd, {.cwd = c.root, .timeout = std::chrono::seconds(600)}); }));
    for (std::size_t i = 0; i < jobs.size(); ++i) {
        auto r = running[i].get();
        if (!r.ok()) throw std::runtime_error(std::string("could not build the library ") + lib.name + ":\n" + r.output);
        fs::path obj = jobs[i].second.string().substr(0, jobs[i].second.string().rfind('.'));
        fs::rename(jobs[i].second, obj);
    }
    return objects;
}

// Every path in the tools' output that points into the build copy is shown
// as the path in exercises/ that the learner has open.
struct Workspace {
    const Course& course;
    const Exercise& exercise;
    fs::path dir;          // where the sources are
    std::string shown_as;  // the folder to show instead

    std::string relocate(std::string text) const {
        auto replace = [&text](const std::string& from, const std::string& to) {
            for (std::size_t at = 0; !from.empty() && (at = text.find(from, at)) != std::string::npos; at += to.size())
                text.replace(at, from.size(), to);
        };
        replace(dir.string(), shown_as);
        replace(course.root.string() + "/", "");
        return text;
    }
};

// Messages in English and with plain quotes, whatever the learner's language.
Strings compiler_env() { return {"LC_ALL=C", "LANGUAGE="}; }

// "CMake Error at CMakeLists.txt:3 (add_executable):", and the text below it.
std::vector<Problem> parse_cmake_errors(const std::string& output, const std::string& ours) {
    std::vector<Problem> out;
    std::istringstream in(output);
    bool reading = false;
    for (std::string line; std::getline(in, line);) {
        constexpr std::string_view at = "CMake Error at ", plain = "CMake Error: ";
        if (line.starts_with(at)) {
            auto colon = line.find(':', at.size());
            if (colon == std::string::npos) continue;
            std::string file = line.substr(at.size(), colon - at.size());
            if (!file.contains('/') || !fs::path(file).is_absolute()) file = file.starts_with(ours) ? file : ours + "/" + file;
            out.push_back({file, std::atoi(line.c_str() + colon + 1), 0, "", false, "", {}});
            reading = true;
        } else if (line.starts_with(plain)) {
            out.push_back({"", 0, 0, line.substr(plain.size()), false, "", {}});
            reading = false;
        } else if (reading) {
            auto first = line.find_first_not_of(' ');
            auto& text = out.back().message;
            if (first == std::string::npos) reading = text.empty();
            else if (first == 0) reading = false;
            else text += (text.empty() ? "" : " ") + strip_right(line.substr(first));
        }
    }
    return out;
}

CheckResult check_cmake(const Workspace& w) {
    CheckResult r;
    if (!have_program("cmake")) {
        r.summary = "This exercise needs CMake (3.25 or newer), and it isn't installed.";
        r.detail = "Ubuntu/Debian: sudo apt install cmake\nmacOS:         brew install cmake";
        return r;
    }
    fs::path build = w.dir.parent_path() / "cmake-build";
    fs::remove_all(build);
    Strings env{"CXX=" + toolchain().cxx, "CC=" + toolchain().cc, "CPPLING_ROOT=" + w.course.root.string(), "CTEST_OUTPUT_ON_FAILURE=1", "LC_ALL=C", "NO_COLOR=1"};
    struct Step {
        const char* what;
        Strings cmd;
        Stage stage;
    };
    const Step steps[] = {
        {"CMake could not configure the project", {"cmake", "-S", w.dir.string(), "-B", build.string()}, Stage::build},
        {"The project doesn't build yet", {"cmake", "--build", build.string(), "--parallel", "4"}, Stage::build},
        {"The project builds, but a check on it fails", {"ctest", "--test-dir", build.string(), "--output-on-failure", "--no-tests=error"}, Stage::tests},
    };
    for (auto& s : steps) {
        auto p = run_process(s.cmd, {.cwd = w.dir, .timeout = std::chrono::seconds(300), .env = env});
        std::string text = w.relocate(p.output);
        r.raw += text;
        if (p.ok()) continue;
        r.stage = p.timed_out ? Stage::timeout : s.stage;
        r.summary = s.what;
        r.detail = text;
        auto d = parse_diagnostics(text, w.shown_as);
        r.problems = d.errors.empty() ? parse_cmake_errors(text, w.shown_as) : std::move(d.errors);
        return r;
    }
    r.stage = Stage::passed;
    r.summary = "It configures, builds and passes its checks";
    return r;
}

struct Built {
    bool ok = false;
    std::string binary;
};

Built build(const Workspace& w, CheckResult& r) {
    const auto& e = w.exercise;
    Strings sources;
    for (auto& f : fs::recursive_directory_iterator(w.dir))
        if (f.is_regular_file() && f.path().extension() == ".cpp") sources.push_back(f.path().string());
    std::ranges::sort(sources);
    const bool own_main = e.mode == Mode::run || std::ranges::find(e.libs, "gtest") != e.libs.end();
    std::vector<const Library*> libs;
    if (!own_main) libs.push_back(&library("doctest_main"));
    for (auto& l : e.libs) libs.push_back(&library(l));

    fs::path out = w.dir.parent_path() / "out";
    fs::remove_all(out);
    fs::create_directories(out);
    Strings objects(sources.size());
    std::vector<std::future<ProcessResult>> jobs;
    auto flags = compile_flags(w.course, e);
    for (std::size_t i = 0; i < sources.size(); ++i) {
        objects[i] = (out / (std::to_string(i) + "_" + fs::path(sources[i]).stem().string() + ".o")).string();
        Strings cmd{toolchain().cxx};
        cmd.insert(cmd.end(), flags.begin(), flags.end());
        cmd.insert(cmd.end(), {"-I" + w.dir.string(), "-c", sources[i], "-o", objects[i]});
        jobs.push_back(std::async(std::launch::async, [cmd, dir = w.dir] { return run_process(cmd, {.cwd = dir, .env = compiler_env()}); }));
    }
    bool ok = true;
    for (auto& j : jobs) {
        auto p = j.get();
        r.raw += w.relocate(p.output);
        if (p.not_found) throw std::runtime_error("the compiler '" + toolchain().cxx + "' can't be started. Try: ./cppling doctor");
        ok &= p.ok();
    }
    std::string binary = (out / "program").string();
    if (ok) {
        Strings cmd{toolchain().cxx};
        std::ranges::copy(base_flags(e), std::back_inserter(cmd));
        cmd.insert(cmd.end(), objects.begin(), objects.end());
        for (auto* l : libs) std::ranges::copy(library_objects(w.course, e, *l), std::back_inserter(cmd));
        for (auto* l : libs) std::ranges::copy(l->link, std::back_inserter(cmd));
        std::ranges::copy(toolchain().link, std::back_inserter(cmd));
        if (toolchain().libcxx && !std::string(toolchain().version).contains("Apple")) cmd.push_back("-lc++experimental");
        cmd.insert(cmd.end(), {"-o", binary});
        auto p = run_process(cmd, {.cwd = w.dir, .env = compiler_env()});
        r.raw += w.relocate(p.output);
        ok = p.ok();
    }
    auto found = parse_diagnostics(r.raw, w.shown_as);
    r.problems = std::move(found.errors);
    std::erase_if(found.warnings, [&](auto& p) { return !p.file.starts_with(w.shown_as); });
    r.warnings = std::move(found.warnings);
    if (!ok) {
        r.stage = Stage::build;
        auto n = r.problems.size();
        r.summary = "Doesn't build yet: " + (n == 1 ? std::string("1 problem to fix") : std::to_string(n) + " problems to fix");
        if (n == 0) r.detail = r.raw;
        return {};
    }
    r.problems.clear();
    return {true, binary};
}

ProcessResult execute(const Workspace& w, const std::string& binary) {
    return run_process({binary}, {.cwd = w.dir,
                                  .input = w.exercise.input,
                                  .timeout = std::chrono::seconds(w.exercise.timeout),
                                  .env = {"ASAN_OPTIONS=color=never:detect_stack_use_after_return=1:abort_on_error=0:handle_segv=2:handle_sigbus=2:handle_sigfpe=2",
                                          "UBSAN_OPTIONS=print_stacktrace=1:color=never", "TSAN_OPTIONS=color=never:halt_on_error=1",
                                          "GTEST_COLOR=no", "NO_COLOR=1", "CPPLING_ROOT=" + w.course.root.string()},
                                  .fixed_addresses = !sanitizer_flags(w.exercise).empty()});
}

// Fills in the result of running a built program. True when it ended well.
bool judge(const Workspace& w, const ProcessResult& p, CheckResult& r) {
    std::string text = w.relocate(p.output);
    r.raw += text;
    if (p.timed_out) {
        r.stage = Stage::timeout;
        r.summary = "Still running after " + std::to_string(w.exercise.timeout) + " seconds, so it was stopped";
        r.detail = text.substr(0, 4000);
        return false;
    }
    if (p.ok()) {
        r.detail = text;
        return true;
    }
    r.detail = text;
    auto tests = parse_tests(text);
    if (is_sanitizer_report(text)) {
        r.stage = Stage::sanitizer;
        r.problems = parse_sanitizer(text, w.shown_as);
        if (text.contains("FATAL: ThreadSanitizer: unexpected memory mapping") || text.contains("Shadow memory range interleaves")) {
            r.stage = Stage::setup;
            r.problems.clear();
            r.summary = "The sanitizer can't start on this system";
            r.detail = "The kernel spreads addresses too widely for this version of the sanitizer.\nTry: sudo sysctl vm.mmap_rnd_bits=28";
            return false;
        }
        r.summary = r.problems.empty() ? "A sanitizer stopped the program" : r.problems.front().message;
        return false;
    }
    r.problems = std::move(tests.failures);
    r.printed = std::move(tests.printed);
    r.tests_failed = tests.failed;
    r.tests_total = tests.total;
    if (p.signal) {
        r.stage = Stage::crash;
        auto e = uncaught_exception(text);
        r.summary = e.empty() ? std::string("The program crashed: ") + strsignal(p.signal) : "Nobody caught this exception: " + e;
        return false;
    }
    r.stage = Stage::tests;
    if (w.exercise.mode == Mode::run) r.summary = "The program ended with exit code " + std::to_string(p.exit_code) + ", which means an error";
    else if (tests.total > 0) r.summary = "It builds, and " + std::to_string(tests.total - tests.failed) + " of " + std::to_string(tests.total) + " tests pass";
    else r.summary = "It builds, but the tests aren't happy yet";
    return false;
}

CheckResult check_mutants(const Workspace& w) {
    CheckResult r;
    auto b = build(w, r);
    if (!b.ok) return r;
    if (!judge(w, execute(w, b.binary), r)) {
        if (r.stage == Stage::tests) r.summary = "Your tests fail on the correct code, so they expect the wrong thing";
        return r;
    }
    const auto& mutants = w.exercise.mutants;
    // True when the learner's tests notice the bug.
    auto caught = [&w](const Mutant& m, std::size_t i) {
        fs::path base = w.dir.parent_path() / ("mutant" + std::to_string(i));
        fs::create_directories(base);
        fs::copy(w.dir, base / "src", fs::copy_options::recursive);
        std::string text = read_file(base / "src" / m.file);
        auto at = text.find(m.old_text);
        if (m.old_text.empty() || at == std::string::npos || text.find(m.old_text, at + 1) != std::string::npos)
            throw std::runtime_error("mutant '" + m.desc + "': `old` must occur exactly once in " + m.file);
        text.replace(at, m.old_text.size(), m.new_text);
        write_file(base / "src" / m.file, text);
        Workspace mw{w.course, w.exercise, base / "src", w.shown_as};
        CheckResult mr;
        auto mb = build(mw, mr);
        if (!mb.ok) throw std::runtime_error("mutant '" + m.desc + "' doesn't compile:\n" + mr.raw);
        bool survived = judge(mw, execute(mw, mb.binary), mr);
        fs::remove_all(base);
        return !survived;
    };
    std::size_t missed = 0;
    const std::size_t at_once = std::clamp(std::thread::hardware_concurrency() / 2, 1u, 4u);
    for (std::size_t i = 0; i < mutants.size(); i += at_once) {
        std::vector<std::future<bool>> batch;
        for (std::size_t k = i; k < std::min(i + at_once, mutants.size()); ++k) batch.push_back(std::async(std::launch::async, caught, std::cref(mutants[k]), k));
        for (std::size_t k = 0; k < batch.size(); ++k) {
            r.bugs.push_back({mutants[i + k].desc, batch[k].get()});
            if (!r.bugs.back().caught) {
                ++missed;
                r.detail = "Not caught: " + r.bugs.back().desc;
            }
        }
    }
    if (missed) {
        r.stage = Stage::survived;
        r.summary = "Your tests pass, but caught only " + std::to_string(mutants.size() - missed) + " of " + std::to_string(mutants.size()) + " planted bugs";
        return r;
    }
    r.stage = Stage::passed;
    r.summary = "Your tests caught " + (mutants.size() == 1 ? std::string("the planted bug") : "all " + std::to_string(mutants.size()) + " planted bugs");
    return r;
}

CheckResult check_workspace(const Workspace& w) {
    if (w.exercise.mode == Mode::cmake) return check_cmake(w);
    if (w.exercise.mode == Mode::mutate) return check_mutants(w);
    CheckResult r;
    auto b = build(w, r);
    if (!b.ok) return r;
    if (!judge(w, execute(w, b.binary), r)) return r;
    if (w.exercise.mode == Mode::run) {
        r.actual = normalize(r.detail);
        r.expected = normalize(w.exercise.expect);
        if (r.actual != r.expected) {
            r.stage = Stage::output;
            r.summary = "It runs, but prints something else";
            return r;
        }
    }
    r.stage = Stage::passed;
    r.summary = w.exercise.mode == Mode::run ? "The output is exactly right" : "All tests pass";
    return r;
}

struct TemporaryFolder {
    fs::path path;
    explicit TemporaryFolder(fs::path p) : path(std::move(p)) {
        fs::remove_all(path);
        fs::create_directories(path);
    }
    ~TemporaryFolder() {
        std::error_code ec;
        fs::remove_all(path, ec);
    }
    TemporaryFolder(const TemporaryFolder&) = delete;
    TemporaryFolder& operator=(const TemporaryFolder&) = delete;
};

// Folders that an interrupted check left behind.
void sweep(const fs::path& builds) {
    std::error_code ec;
    for (auto& d : fs::directory_iterator(builds, ec)) {
        auto changed = fs::last_write_time(d, ec);
        if (!ec && fs::file_time_type::clock::now() - changed > std::chrono::hours(2)) fs::remove_all(d, ec);
    }
}

// Everything is built from a copy, so exercises/ stays free of build files.
CheckResult check_copy(const Course& c, const Exercise& e, bool solution) {
    auto start = std::chrono::steady_clock::now();
    if (!fs::exists(c.root / e.rel_dir())) throw std::runtime_error("the folder " + e.rel_dir() + " is missing");
    sweep(c.root / ".cppling" / "build");
    // The number keeps a dashboard and a command in another terminal apart.
    TemporaryFolder folder(c.root / ".cppling" / "build" / (e.id + (solution ? "-solution-" : "-") + std::to_string(getpid())));
    const fs::path& base = folder.path;
    fs::copy(c.root / e.rel_dir(), base / "src", fs::copy_options::recursive);
    if (solution) {
        for (auto& f : e.edit)
            if (!fs::exists(c.root / e.rel_solution() / f)) throw std::runtime_error("missing file " + e.rel_solution() + "/" + f);
        fs::copy(c.root / e.rel_solution(), base / "src", fs::copy_options::recursive | fs::copy_options::overwrite_existing);
    }
    auto r = check_workspace({c, e, base / "src", solution ? e.rel_solution() : e.rel_dir()});
    r.took = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start);
    return r;
}

}  // namespace

const Toolchain& toolchain() {
    static const Toolchain t = [] {
        Toolchain t;
        Strings candidates;
        if (const char* p = std::getenv("CPPLING_CXX")) candidates.push_back(p);
        candidates.insert(candidates.end(), {"g++-15", "g++-14", "g++", "g++-13", "clang++", "c++"});
        for (auto& cand : candidates)
            if (have_program(cand)) {
                t.cxx = cand;
                break;
            }
        if (t.cxx.empty()) throw std::runtime_error("no C++ compiler found. Install g++ 13 or newer, or clang++ 19 or newer");
        auto v = run_process({t.cxx, "--version"}).output;
        t.version = v.substr(0, v.find('\n'));
        t.clang = v.contains("clang");
        t.libcxx = run_process({t.cxx, "-std=c++23", "-x", "c++", "-E", "-dM", "-include", "version", "/dev/null"}).output.contains("_LIBCPP_VERSION");
#ifdef __APPLE__
        // Homebrew's LLVM needs to be told to use its own standard library.
        std::istringstream dirs(t.cxx.contains('/') ? "" : std::getenv("PATH"));
        fs::path binary = t.cxx;
        for (std::string d; !binary.has_parent_path() && std::getline(dirs, d, ':');)
            if (have_program(d + "/" + t.cxx)) binary = fs::path(d) / t.cxx;
        if (auto lib = binary.parent_path().parent_path() / "lib" / "c++"; fs::exists(lib / "libc++.dylib"))
            t.link = {"-L" + lib.string(), "-Wl,-rpath," + lib.string()};
#endif
        t.cc = t.cxx;
        if (auto at = t.cc.rfind("clang++"); at != std::string::npos) t.cc.replace(at, 7, "clang");
        else if (at = t.cc.rfind("g++"); at != std::string::npos) t.cc.replace(at, 3, "gcc");
        else if (at = t.cc.rfind("c++"); at != std::string::npos) t.cc.replace(at, 3, "cc");
        return t;
    }();
    return t;
}

std::vector<std::string> compile_flags(const Course& c, const Exercise& e) {
    Strings f = standard_flags();
    f.insert(f.end(), {"-Wall", "-Wextra", "-fdiagnostics-color=never"});
    if (!toolchain().clang) f.push_back("-fdiagnostics-column-unit=byte");
    std::ranges::copy(base_flags(e), std::back_inserter(f));
    std::ranges::copy(include_flags(c), std::back_inserter(f));
    std::ranges::copy(e.flags, std::back_inserter(f));
    return f;
}

CheckResult check(const Course& c, const Exercise& e) { return check_copy(c, e, false); }
CheckResult check_solution(const Course& c, const Exercise& e) { return check_copy(c, e, true); }

}  // namespace cppling
