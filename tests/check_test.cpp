// Real compilers, tiny exercises.
#include <doctest/doctest.h>

#include "core/check.hpp"
#include "helpers.hpp"
#include "ui/render.hpp"

using namespace cppling;

namespace {
CheckResult run(const std::string& code, const std::string& more = "expect = 'hi'") {
    TempCourse t(TempCourse::exercise("e", "run", "e.cpp", more));
    fs::create_directories(t.root / "third_party");
    t.file("exercises/01_a/01_e/e.cpp", code);
    auto c = t.load();
    auto r = check(c, *c.all[0]);
    r.printed = ui::result(c, *c.all[0], r, 90);  // drawing it must work as well
    return r;
}
}  // namespace

TEST_CASE("check: output") {
    CHECK(run("#include <iostream>\nint main() { std::cout << \"hi  \\n\\n\"; }").stage == Stage::passed);
    auto r = run("#include <iostream>\nint main() { std::cout << \"Hi\\n\"; }");
    CHECK(r.stage == Stage::output);
    CHECK(r.printed.contains("got  Hi"));
    CHECK(r.printed.contains("want hi"));
    CHECK(r.printed.contains("capital letters"));
}

TEST_CASE("check: a mistake shows the line") {
    auto r = run("int main() {\n    int x = 1\n    return x;\n}\n");
    CHECK(r.stage == Stage::build);
    REQUIRE(r.problems.size() >= 1);
    CHECK(r.problems[0].file == "exercises/01_a/01_e/e.cpp");
    CHECK(r.printed.contains("int x = 1"));
    CHECK(r.printed.contains("▲"));
    CHECK(r.printed.contains("`;`"));
}

TEST_CASE("check: linker") {
    auto r = run("int add(int);\nint main() { return add(1); }\n");
    CHECK(r.stage == Stage::build);
    REQUIRE(r.problems.size() == 1);
    CHECK(r.problems[0].message.contains("add"));
}

TEST_CASE("check: sanitizers") {
    auto r = run("int main() {\n    int* p = new int(1);\n    delete p;\n    return *p;\n}\n");
    CHECK(r.stage == Stage::sanitizer);
    REQUIRE(r.problems.size() == 3);
    CHECK(r.problems[0].line == 4);
    CHECK(r.problems[1].line == 3);
    CHECK(r.problems[2].line == 2);
    r = run("#include <climits>\nint main(int n, char**) {\n    return INT_MAX + n;\n}\n");
    CHECK(r.stage == Stage::sanitizer);
    REQUIRE(r.problems.size() == 1);
    CHECK(r.problems[0].line == 3);
    r = run("#include <vector>\nint main() {\n    std::vector<int> v;\n    return v.front();\n}\n");
    CHECK(r.stage == Stage::sanitizer);
    REQUIRE(!r.problems.empty());
    CHECK(r.problems[0].line == 4);
    r = run("#include <thread>\nint n;\nvoid f() {\n    for (int i = 0; i < 100000; ++i) ++n;\n}\nint main() {\n    std::thread a(f), b(f);\n    a.join();\n    b.join();\n}\n",
            "expect = 'hi'\nsanitize = \"thread\"");
    CHECK(r.stage == Stage::sanitizer);
    REQUIRE(!r.problems.empty());
    CHECK(r.problems[0].message == "data race");
    CHECK(r.problems[0].line == 4);
}

TEST_CASE("check: exceptions and endless loops") {
    auto r = run("#include <vector>\nint main() { std::vector<int> v; return v.at(3); }\n");
    CHECK(r.stage == Stage::crash);
    CHECK(r.summary.contains("std::out_of_range"));
    r = run("int main() { for (volatile int i = 0;; i = 0) {} }\n", "expect = 'hi'\ntimeout = 1");
    CHECK(r.stage == Stage::timeout);
}

TEST_CASE("check: solutions are laid over the exercise") {
    TempCourse t(TempCourse::exercise("e", "run", "e.cpp", "expect = '5'"));
    fs::create_directories(t.root / "third_party");
    t.file("exercises/01_a/01_e/e.cpp", "int five() { return 4; }\n");
    t.file("exercises/01_a/01_e/main.cpp", "#include <iostream>\nint five();\nint main() { std::cout << five(); }\n");
    t.file("solutions/01_a/01_e/e.cpp", "int five() { return 5; }\n");
    auto c = t.load();
    CHECK(check(c, *c.all[0]).stage == Stage::output);
    CHECK(check_solution(c, *c.all[0]).passed());
}

TEST_CASE("check: tests and planted bugs") {
    TempCourse t(TempCourse::exercise("t", "test", "t.hpp") +
                 TempCourse::exercise("m", "mutate", "m_test.cpp", "[[exercise.mutant]]\ndesc = 'adds one'\nfile = 'm.hpp'\nold = 'x * 2'\nnew = 'x * 2 + 1'\n[[exercise.mutant]]\ndesc = 'wrong for zero'\nfile = 'm.hpp'\nold = 'return'\nnew = 'if (x == 0) return 7; return'\n"));
    fs::path repo = fs::current_path();
    t.file("support/doctest_main.cpp", read_file(repo / "support" / "doctest_main.cpp"));
    fs::create_directories(t.root / "third_party");
    fs::create_directory_symlink(repo / "third_party" / "doctest", t.root / "third_party" / "doctest");
    t.file("exercises/01_a/01_t/t.hpp", "#pragma once\n#include <iostream>\ninline int two() { std::cout << \"debugging\\n\"; return 1; }\n");
    t.file("exercises/01_a/01_t/t_test.cpp", "#include \"t.hpp\"\n#include <doctest/doctest.h>\nTEST_CASE(\"two\") { CHECK(two() == 2); }\nTEST_CASE(\"fine\") { CHECK(true); }\n");
    t.file("exercises/01_a/01_m/m.hpp", "#pragma once\ninline int twice(int x) { return x * 2; }\n");
    t.file("exercises/01_a/01_m/m_test.cpp", "#include \"m.hpp\"\n#include <doctest/doctest.h>\nTEST_CASE(\"twice\") { CHECK(twice(2) == 4); }\n");
    auto c = t.load();
    auto r = check(c, *c.all[0]);
    CHECK(r.stage == Stage::tests);
    CHECK(r.summary == "It builds, and 1 of 2 tests pass");
    REQUIRE(r.problems.size() == 1);
    CHECK(r.problems[0].label == "two");
    CHECK(r.problems[0].message.contains("1 == 2"));
    CHECK(r.printed == "debugging");
    r = check(c, *c.all[1]);
    CHECK(r.stage == Stage::survived);
    REQUIRE(r.bugs.size() == 2);
    CHECK(r.bugs[0].caught);
    CHECK_FALSE(r.bugs[1].caught);
}
