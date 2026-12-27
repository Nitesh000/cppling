#include "crash_fingerprint.hpp"

#include <doctest/doctest.h>

#include <string>
#include <string_view>
#include <utility>
#include <vector>

static std::string frame(std::string_view line) { return parse_frame(line).value_or("(not a frame)"); }

TEST_CASE("frames of a stack trace") {
    CHECK(frame("#0 0x00007f3a1c2 in __GI_raise () from /lib/libc.so.6") == "__GI_raise");
    CHECK(frame("#12  0x55d01a4 in Cart::remove(int) (this=0x7ffc12, i=7) at src/cart.cpp:42") == "Cart::remove(int)");
    CHECK_MESSAGE(frame("  #3  main () at src/main.cpp:9") == "main", "the innermost frame often has no address");
    CHECK(frame("#4 0x1 in ?? () from /lib/x.so") == "??");
    CHECK(frame("#5 0x1 in f(char const*, std::map<int, int (*)(int)>) (a=0x0) at a.cpp:1") == "f(char const*, std::map<int, int (*)(int)>)");
    CHECK(frame("#6 0x1 in Shop::name(int) const (this=0x1) at a.cpp:1") == "Shop::name(int) const");
}

TEST_CASE("other lines are not frames") {
    for (const char* l : {"", "Program received signal SIGSEGV", "No symbol table (sorry)", "# comment (x)", "#x f ()", "#1", "#1 0x12 in f"}) {
        CAPTURE(l);
        CHECK(frame(l) == "(not a frame)");
    }
}

TEST_CASE("names without parameters and template arguments") {
    CHECK(normalize("main") == "main");
    CHECK(normalize("Cart::remove(int)") == "Cart::remove");
    CHECK(normalize("std::vector<int, A<int> >::at(unsigned long) const") == "std::vector::at");
    CHECK(normalize("run<int (*)(char)>(std::function<void ()>)") == "run");
    CHECK(normalize("(anonymous namespace)::load(char const*)") == "(anonymous namespace)::load");
}

TEST_CASE("operators keep their names") {
    CHECK(normalize("operator<<(std::ostream&, Cart const&)") == "operator<<");
    CHECK(normalize("Cart::operator<(Cart const&) const") == "Cart::operator<");
    CHECK(normalize("Box<int>::operator->() const") == "Box::operator->");
    CHECK(normalize("Less<int>::operator()(int, int) const") == "Less::operator()");
    CHECK(normalize("operator<< <char>(int)") == "operator<<");
}

static const std::string crash =
    "Program terminated with signal SIGABRT\n"
    "#0 0x00007f3a1c2 in __GI_raise () from /lib/libc.so.6\n"
    "#1 0x00007f3a1c9 in abort () from /lib/libc.so.6\n"
    "#2 0x00007f3a1d9 in std::__throw_out_of_range(char const*) () from /lib/libstdc++.so\n"
    "#3 0x000055d01a4 in std::vector<int, std::allocator<int> >::at(unsigned long) (this=0x7ffc12, n=7) at vector:9\n"
    "#4 0x000055d01b4 in Cart::remove(int) (this=0x7ffc12, i=7) at src/cart.cpp:42\n"
    "#5 0x000055d01c4 in ?? ()\n"
    "#6 0x000055d01d4 in Shop::run() (this=0x1) at src/shop.cpp:5\n"
    "#7 0x000055d0200 in main () at src/main.cpp:9\n";

TEST_CASE("the first three interesting frames") {
    CHECK(fingerprint(crash) == "std::vector::at|Cart::remove|Shop::run");
    CHECK(fingerprint("#0 f () at a.cpp:1\n#1 0x1 in main () at a.cpp:2") == "f|main");
    CHECK(fingerprint("#0 0x1 in ?? ()\n#1 0x1 in std::terminate() ()\n#2 0x1 in std::rethrow_exception(std::__exception_ptr::exception_ptr) ()\n") == "unknown");
    CHECK(fingerprint("") == "unknown");
    CHECK_MESSAGE(fingerprint("#0 0x1 in abort_order(int) (i=1)\n") == "abort_order", "only the exact name abort is boring");
}

TEST_CASE("another address or line is still the same bug") {
    std::string other = crash;
    for (auto& [from, to] : std::vector<std::pair<std::string, std::string>>{{"0x000055d01b4", "0x0000abcd"}, {"i=7", "i=99"}, {"cart.cpp:42", "cart.cpp:57"}})
        other.replace(other.find(from), from.size(), to);
    CHECK(fingerprint(other) == fingerprint(crash));
}

TEST_CASE("groups, the biggest first") {
    const std::string b = "#0 b () at x:1", a = "#0 a () at x:1", c = "#0 c () at x:1";
    std::string out;
    for (auto& [f, n] : group({b, c, a, c, "nonsense", b, c})) out += f + "=" + std::to_string(n) + " ";
    CHECK(out == "c=3 b=2 a=1 unknown=1 ");
    CHECK(group({}).empty());
}
