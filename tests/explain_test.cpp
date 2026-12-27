#include <doctest/doctest.h>

#include "core/explain.hpp"
#include "core/report.hpp"

using namespace cppling;

namespace {
std::string why(std::string_view message) {
    auto t = explain(message);
    return t ? t->why + " " + t->fix : "";
}
}  // namespace

TEST_CASE("explain: has something to say about common messages") {
    CHECK(explain_rule_count() >= 100);
    struct {
        const char *message, *expected;
    } cases[] = {
        {"expected ',' or ';' before 'return'", "`;` is missing"},
        {"'cout' was not declared in this scope; did you mean 'std::cout'?", "`std::cout`"},
        {"‘foo’ was not declared in this scope", "`foo`"},
        {"use of undeclared identifier 'foo'", "`foo`"},
        {"no matching function for call to 'f(std::string)'", "none that accepts"},
        {"no matching function for call to 'A::A()'", "without arguments"},
        {"narrowing conversion of 'd' from 'double' to 'int' [-Wnarrowing]", "static_cast"},
        {"passing 'const A' as 'this' argument discards qualifiers [-fpermissive]", "mark it `const`"},
        {"use of deleted function 'A::A(const A&)'", "copy"},
        {"use of deleted function 'std::unique_ptr<_Tp, _Dp>::unique_ptr(const std::unique_ptr<_Tp, _Dp>&) [with _Tp = int]'", "only owner"},
        {"undefined reference to `add(int, int)'", "`add(int, int)`"},
        {"undefined reference to `main'", "no `main`"},
        {"undefined reference to `vtable for A'", "virtual"},
        {"multiple definition of `x'", "inline"},
        {"aggregate 'A a' has incomplete type and cannot be defined", "only declared"},
        {"constraints not satisfied", "requires"},
        {"static assertion failed: int must be big", "static_assert"},
        {"heap-use-after-free", "given back"},
        {"stack-use-after-scope", "outlived"},
        {"stack-use-after-return", "outlived its function"},
        {"heap-buffer-overflow", "size()"},
        {"detected memory leaks", "never released"},
        {"attempting double-free", "deleted twice"},
        {"signed integer overflow: 2147483647 + 1 cannot be represented in type 'int'", "long long"},
        {"member call on null pointer of type 'struct A'", "null"},
        {"load of misaligned address 0x1 for type 'int'", "memcpy"},
        {"data race", "Two threads"},
        {"lock-order-inversion (potential deadlock)", "opposite order"},
        {"member call on address 0x1 which does not point to an object of type 'A'", "destroyed"},
        {"Nobody caught this exception: std::bad_alloc: std::bad_alloc", "too much memory"},
        {"Nobody caught this exception: std::out_of_range: vector::_M_range_check", ".at()"},
        {"The program crashed: Segmentation fault", "null"},
        {"Still running after 10 seconds, so it was stopped", "never ends"},
        {"Cannot find source file: main.cpp", "doesn't exist"},
        {"Unknown CMake command \"add_exe\".", "add_exe"},
    };
    for (auto& c : cases) {
        CAPTURE(c.message);
        CAPTURE(why(c.message));
        CHECK(why(c.message).contains(c.expected));
    }
    CHECK(why("the weather is nice").empty());
    CHECK(why("").empty());
}

TEST_CASE("report: compiler messages") {
    auto d = parse_diagnostics(
        "In file included from exercises/a/x/x_test.cpp:1:\nexercises/a/x/x.hpp:3:5: warning: unused variable 'q' [-Wunused-variable]\n"
        "/usr/include/c++/13/bits/a.h:12:3: error: no type\n"
        "exercises/a/x/x.hpp:7:9:   required from here\n/usr/include/c++/13/bits/b.h:99:3: error: use of 'std::__cxx11::basic_string<char>'\n"
        "/usr/bin/ld: x.o: in function `f': exercises/a/x/x.cpp:4:(.text+0x5): undefined reference to `g()'\n",
        "exercises/a/x");
    REQUIRE(d.warnings.size() == 1);
    REQUIRE(d.errors.size() == 3);
    CHECK(d.errors[1].file == "exercises/a/x/x.hpp");
    CHECK(d.errors[1].line == 7);
    CHECK(d.errors[1].message == "use of 'std::string'");
    CHECK(d.errors[2].line == 4);
    CHECK(d.errors[2].message == "undefined reference to `g()'");
}

TEST_CASE("report: simplify") {
    CHECK(simplify("std::vector<std::__cxx11::basic_string<char>, std::allocator<std::__cxx11::basic_string<char> > >") == "std::vector<std::string>");
    CHECK(simplify("std::map<int, int, std::less<int>, std::allocator<std::pair<const int, int> > >") == "std::map<int, int>");
    CHECK(simplify("'std::string' {aka 'std::__cxx11::basic_string<char>'} x") == "'std::string' x");
}

TEST_CASE("report: address sanitizer") {
    auto p = parse_sanitizer(
        "==1==ERROR: AddressSanitizer: heap-use-after-free on address 0x60 at pc 0x55 bp 0x7f sp 0x7f\nREAD of size 4 at 0x60 thread T0\n"
        "    #0 0x55 in std::get /usr/include/c++/13/x.h:5\n    #1 0x55 in f(int) exercises/a/x/x.hpp:12\n    #2 0x55 in main exercises/a/x/m.cpp:30\n\n"
        "0x60 is located 0 bytes inside of 4-byte region\nfreed by thread T0 here:\n    #0 0x7f in operator delete(void*) ../x.cpp:1\n    #1 0x55 in g() exercises/a/x/x.hpp:20:3\n\n"
        "previously allocated by thread T0 here:\n    #0 0x7f in operator new(unsigned long)\n    #1 0x55 in g() exercises/a/x/x.hpp:18\n\nSUMMARY: AddressSanitizer: heap-use-after-free\n",
        "exercises/a/x");
    REQUIRE(p.size() == 3);
    CHECK(p[0].message == "heap-use-after-free");
    CHECK(p[0].notes == std::vector<std::string>{"reading 4 bytes"});
    CHECK(p[0].line == 12);
    CHECK(p[1].line == 20);
    CHECK(p[1].label.contains("freed"));
    CHECK(p[2].line == 18);
}

TEST_CASE("report: uncaught exceptions") {
    CHECK(uncaught_exception("terminate called after throwing an instance of 'std::out_of_range'\n  what():  too far\n") == "std::out_of_range: too far");
    CHECK(uncaught_exception("libc++abi: terminating due to uncaught exception of type std::out_of_range: too far\n") == "std::out_of_range: too far");
    CHECK(uncaught_exception("fine").empty());
}
