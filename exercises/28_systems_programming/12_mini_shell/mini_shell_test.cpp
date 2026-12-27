#include "mini_shell.hpp"

#include <doctest/doctest.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cerrno>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using Words = std::vector<std::string>;

namespace {
// Works inside a new empty directory, and goes back at the end.
struct Playground {
    fs::path old = fs::current_path();
    fs::path dir;
    Shell shell;

    Playground() {
        std::string name = (fs::temp_directory_path() / "cppling_shell_XXXXXX").string();
        REQUIRE(::mkdtemp(name.data()) != nullptr);
        dir = fs::canonical(name);
        fs::current_path(dir);
    }
    ~Playground() {
        fs::current_path(old);
        fs::remove_all(dir);
    }
    std::string read(const std::string& name) const {
        std::ifstream in(dir / name, std::ios::binary);
        if (!in) return "(there is no file " + name + ")";
        return {std::istreambuf_iterator<char>(in), {}};
    }
    void write(const std::string& name, const std::string& text) const {
        std::ofstream(dir / name, std::ios::binary) << text;
    }
};

int lowest_free_fd() {
    const int fd = ::open("/dev/null", O_RDONLY);
    ::close(fd);
    return fd;
}
}  // namespace

// ---- Part 1 ----

TEST_CASE("part 1: words are separated by spaces") {
    const auto steps = parse("  ls  -l\t/tmp ");
    REQUIRE(steps.size() == 1);
    REQUIRE(steps[0].pipeline.size() == 1);
    CHECK(steps[0].pipeline[0].args == Words{"ls", "-l", "/tmp"});
    CHECK(steps[0].when == When::always);
}

TEST_CASE("part 1: an empty line has no steps") {
    CHECK(parse("").empty());
    CHECK(parse("   ").empty());
}

TEST_CASE("part 1: quotes keep text together") {
    const auto steps = parse(R"(echo 'a  b' "it's" x'y z'w '' "|>;&&")");
    REQUIRE(steps.size() == 1);
    REQUIRE(steps[0].pipeline.size() == 1);
    CHECK(steps[0].pipeline[0].args == Words{"echo", "a  b", "it's", "xy zw", "", "|>;&&"});
}

TEST_CASE("part 1: redirects belong to their command") {
    const auto steps = parse("sort -r <in.txt>>'my file'|cat >out");
    REQUIRE(steps.size() == 1);
    const auto& p = steps[0].pipeline;
    REQUIRE(p.size() == 2);
    CHECK(p[0].args == Words{"sort", "-r"});
    CHECK(p[0].input == "in.txt");
    CHECK(p[0].output == "my file");
    CHECK(p[0].append);
    CHECK(p[1].args == Words{"cat"});
    CHECK(p[1].output == "out");
    CHECK_FALSE(p[1].append);
}

TEST_CASE("part 1: steps know when they run") {
    const auto steps = parse("a&&b||c;d;");
    REQUIRE(steps.size() == 4);
    CHECK((steps[0].when == When::always));
    CHECK((steps[1].when == When::on_success));
    CHECK((steps[2].when == When::on_failure));
    CHECK((steps[3].when == When::always));
    REQUIRE(steps[3].pipeline.size() == 1);
    CHECK(steps[3].pipeline[0].args == Words{"d"});
}

TEST_CASE("part 1: nonsense is a SyntaxError") {
    for (const std::string& line : std::vector<std::string>{"echo 'open", "echo \"open", "cat <", "cat > | b", "| a", "a |", "a | | b", "&& a", "a &&",
                             "a || ", "a & b", "a ;; b", "; a", "> file"}) {
        CAPTURE(line);
        CHECK_THROWS_AS(parse(line), SyntaxError);
    }
}

// ---- Part 2 ----

TEST_CASE("part 2: exit codes come back") {
    Playground p;
    CHECK(p.shell.run("true") == 0);
    CHECK(p.shell.run("sh -c 'exit 7'") == 7);
    CHECK_MESSAGE(p.shell.run("sh -c 'kill -9 $$'") == 137, "killed by signal 9: 128 + 9");
}

TEST_CASE("part 2: an unknown program gives 127") {
    Playground p;
    CHECK(p.shell.run("no-such-program-here 2") == 127);
}

TEST_CASE("part 2: output goes into files") {
    Playground p;
    CHECK(p.shell.run("echo one > out") == 0);
    CHECK(p.read("out") == "one\n");
    p.shell.run("echo two >> out");
    CHECK(p.read("out") == "one\ntwo\n");
    p.shell.run("echo 3 > out");
    CHECK_MESSAGE(p.read("out") == "3\n", "> replaces the old content");
}

TEST_CASE("part 2: input comes from files") {
    Playground p;
    p.write("in", "b\nc\na\n");
    CHECK(p.shell.run("sort < in > out") == 0);
    CHECK(p.read("out") == "a\nb\nc\n");
}

TEST_CASE("part 2: a missing input file stops the command") {
    Playground p;
    CHECK(p.shell.run("touch ran < missing") == 1);
    CHECK_FALSE_MESSAGE(fs::exists(p.dir / "ran"), "the program must not run");
}

// ---- Part 3 ----

TEST_CASE("part 3: pipes connect programs") {
    Playground p;
    p.write("in", "pear\napple\npear\nfig\n");
    CHECK(p.shell.run("sort < in | uniq | tr a-z A-Z > out") == 0);
    CHECK(p.read("out") == "APPLE\nFIG\nPEAR\n");
}

TEST_CASE("part 3: the last command decides about the exit code") {
    Playground p;
    CHECK(p.shell.run("false | true") == 0);
    CHECK(p.shell.run("true | sh -c 'exit 4'") == 4);
}

TEST_CASE("part 3: more data than a pipe can hold") {
    Playground p;
    p.write("big", std::string(400'000, 'x'));
    CHECK(p.shell.run("cat big | cat | cat > copy") == 0);
    CHECK(p.read("copy").size() == 400'000);
}

TEST_CASE("part 3: an endless writer stops when nobody reads") {
    Playground p;
    CHECK(p.shell.run("yes | head -n 2 > out") == 0);
    CHECK(p.read("out") == "y\ny\n");
}

TEST_CASE("part 3: nothing is left behind") {
    Playground p;
    const int before = lowest_free_fd();
    for (int i = 0; i < 3; ++i) CHECK(p.shell.run("echo a | cat | cat > out") == 0);
    CHECK(p.read("out") == "a\n");
    CHECK_MESSAGE(lowest_free_fd() == before, "a pipe end is still open in the shell");
    errno = 0;
    CHECK_MESSAGE((::waitpid(-1, nullptr, WNOHANG) == -1 && errno == ECHILD), "a child was never waited for");
}

// ---- Part 4 ----

TEST_CASE("part 4: && and || look at the last exit code") {
    Playground p;
    p.shell.run("true && echo yes > a; false && echo no > b; false || echo yes > c; true || echo no > d");
    CHECK(p.read("a") == "yes\n");
    CHECK_FALSE(fs::exists(p.dir / "b"));
    CHECK(p.read("c") == "yes\n");
    CHECK_FALSE(fs::exists(p.dir / "d"));
}

TEST_CASE("part 4: a skipped step doesn't change the exit code") {
    Playground p;
    CHECK(p.shell.run("sh -c 'exit 3' && true") == 3);
    CHECK(p.shell.run("false && true || echo ok > out") == 0);
    CHECK(p.read("out") == "ok\n");
}

TEST_CASE("part 4: cd changes the directory of the shell itself") {
    Playground p;
    CHECK(p.shell.run("mkdir sub && cd sub && pwd > where") == 0);
    CHECK(p.read("sub/where") == (p.dir / "sub").string() + "\n");
    CHECK(p.shell.run("cd ..") == 0);
    CHECK(fs::current_path() == p.dir);
    CHECK(p.shell.run("cd no/such/dir") == 1);
}

TEST_CASE("part 4: exit stops the line") {
    Playground p;
    CHECK_FALSE(p.shell.exited());
    CHECK(p.shell.run("exit 5; echo no > out") == 5);
    CHECK(p.shell.exited());
    CHECK_FALSE(fs::exists(p.dir / "out"));
}

TEST_CASE("part 4: a syntax error runs nothing and gives 2") {
    Playground p;
    CHECK(p.shell.run("echo no > out; | cat") == 2);
    CHECK_FALSE(fs::exists(p.dir / "out"));
}
