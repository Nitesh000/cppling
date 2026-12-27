#include "tiny.hpp"

#include <string>
#include <vector>

#include "stages.hpp"

namespace {

// The printed lines, separated by spaces, and an error at the end if there was one.
std::string run(const std::string& source, const tiny::Limits& limits = {}) {
    std::string out, error;
    try {
        tiny::run(source, out, limits);
    } catch (const tiny::CompileError& e) {
        error = "compile error in line " + std::to_string(e.line);
    } catch (const tiny::RuntimeError& e) {
        error = "runtime error in line " + std::to_string(e.line);
    }
    std::string shown;
    for (char c : out) shown += c == '\n' ? ' ' : c;
    if (error.empty() && !shown.empty()) shown.pop_back();
    return shown + error;
}

std::string value(const std::string& expression) { return run("print " + expression + ";"); }

std::string tokens(const std::string& source) {
    std::string out;
    try {
        for (const auto& t : tiny::tokenize(source)) {
            if (t.kind == tiny::Kind::end) return out + "end@" + std::to_string(t.line);
            out += t.text + "@" + std::to_string(t.line) + " ";
        }
    } catch (const tiny::CompileError& e) {
        return "error@" + std::to_string(e.line);
    }
    return out + "(no end token)";
}

}  // namespace

STAGE(1, "tokens") {
    using enum tiny::Kind;
    CHECK(tokens("") == "end@1");
    CHECK(tokens("let x = 12 + 1.5;\nfoo_2(x)") == "let@1 x@1 =@1 12@1 +@1 1.5@1 ;@1 foo_2@2 (@2 x@2 )@2 end@2");
    CHECK(tokens("a // b c\n// d\nb") == "a@1 b@3 end@3");
    CHECK(tokens("a<=b>=c==d!=e<f>g=!h") == "a@1 <=@1 b@1 >=@1 c@1 ==@1 d@1 !=@1 e@1 <@1 f@1 >@1 g@1 =@1 !@1 h@1 end@1");
    std::vector<tiny::Kind> kinds;
    for (const auto& t : tiny::tokenize("12 \"12\" fn fnord while { } ( ) , ; + - * / % = == nil")) kinds.push_back(t.kind);
    CHECK((kinds == std::vector{number, string, fn_, name, while_, left_brace, right_brace, left_paren, right_paren, comma, semicolon, plus, minus, star, slash, percent, assign, equal, nil_, end}));
}

STAGE(1, "strings and unknown characters") {
    CHECK(tokens(R"("a b" "say \"hi\"" "back\\slash" "")") == R"(a b@1 say "hi"@1 back\slash@1 @1 end@1)");
    CHECK(tokens("\"x\\ny\"") == "x\ny@1 end@1");
    CHECK_MESSAGE(tokens("\"two\nlines\" b") == "two\nlines@1 b@2 end@2", "a string counts for the line where it starts");
    CHECK_MESSAGE(tokens("a\n\"no end\n\n") == "error@2", "the line where the string starts");
    CHECK(tokens("\"ends in a backslash\\") == "error@1");
    CHECK(tokens("\"\\x\"") == "error@1");
    CHECK(tokens("a\nb $ c") == "error@2");
}

STAGE(2, "printing and calculating") {
    CHECK(value("7") == "7");
    CHECK(value("1 + 2 * 3") == "7");
    CHECK(value("(1 + 2) * 3") == "9");
    CHECK_MESSAGE(value("10 - 3 - 2") == "5", "- groups from the left: (10 - 3) - 2");
    CHECK(value("100 / 10 / 4") == "2.5");
    CHECK(value("17 % 5 * 2") == "4");
    CHECK(value("-3 + 5") == "2");
    CHECK(value("- - 3") == "3");
    CHECK(value("2 * -3") == "-6");
    CHECK(value("-2 * -(3 - 4)") == "-2");
    CHECK(value("0.1 + 0.2") == "0.30000000000000004");
    CHECK(run("print 1; 2; print 3;") == "1 3");
    CHECK(run("") == "");
}

STAGE(2, "comparing numbers") {
    CHECK(value("1 < 2") == "true");
    CHECK(value("2 <= 1") == "false");
    CHECK(value("2 > 1 + 1") == "false");
    CHECK(value("2 >= 1 + 1") == "true");
    CHECK_MESSAGE(value("1 + 1 == 2") == "true", "== binds less than +");
    CHECK_MESSAGE(value("1 < 2 == 3 < 4") == "true", "== binds less than <");
    CHECK(value("1 != 1") == "false");
}

STAGE(3, "strings, truth and nil") {
    CHECK(value("\"foo\" + \"bar\" + \"!\"") == "foobar!");
    CHECK(value("\"a\" == \"a\"") == "true");
    CHECK(value("nil") == "nil");
    CHECK(value("nil == false") == "false");
    CHECK(value("\"1\" == 1") == "false");
    CHECK(value("nil == nil") == "true");
    CHECK(value("!true") == "false");
    CHECK(value("!nil") == "true");
    CHECK_MESSAGE(value("!0") == "false", "only false and nil count as false");
    CHECK(value("!\"\"") == "false");
    CHECK(value("!!1") == "true");
    CHECK_MESSAGE(value("!1 == 2") == "false", "(!1) == 2");
}

STAGE(4, "global variables") {
    CHECK(run("let a = 1; let b = a + 1; print a + b;") == "3");
    CHECK(run("let a = 1; a = a + 5; print a;") == "6");
    CHECK_MESSAGE(run("let a = 1; let b = 2; a = b = 7; print a; print b;") == "7 7", "an assignment has a value, and = groups from the right");
    CHECK(run("let a = 1; print a = 2; print a;") == "2 2");
    CHECK_MESSAGE(run("let a = 1; let a = a + 1; print a;") == "2", "a global may be defined again");
}

STAGE(4, "blocks and locals") {
    CHECK(run("let a = 1; { let a = 2; print a; { let a = 3; print a; } print a; } print a;") == "2 3 2 1");
    CHECK_MESSAGE(run("let a = 1; { let a = a + 10; print a; } print a;") == "11 1", "the new a begins after its let");
    CHECK(run("{ let a = 1; let b = 2; { let c = 3; a = a + c; } let d = 4; print a; print b; print d; }") == "4 2 4");
    CHECK(run("{ let a = 1; } { let b = 2; print b; }") == "2");
    CHECK(run("{ let a = 1; } print a;") == "runtime error in line 1");
}

STAGE(5, "if and else") {
    CHECK(run("if (1 < 2) print 1; else print 2; print 3;") == "1 3");
    CHECK(run("if (nil) print 1; else print 2; print 3;") == "2 3");
    CHECK(run("if (false) print 1; print 3;") == "3");
    CHECK_MESSAGE(run("if (true) if (false) print 1; else print 2;") == "2", "an else belongs to the nearest if");
    CHECK(run("let n = 5; if (n < 3) { print 1; } else if (n < 6) { print 2; } else { print 3; }") == "2");
    CHECK(run("{ let a = 1; if (true) { let b = 2; a = b; } else { let c = 3; } let d = 4; print a; print d; }") == "2 4");
}

STAGE(5, "while") {
    CHECK(run("let i = 0; while (i < 4) { print i; i = i + 1; } print \"end\";") == "0 1 2 3 end");
    CHECK(run("while (false) print 1;") == "");
    CHECK(run("{ let i = 0; let sum = 0; while (i < 100) { let square = i * i; sum = sum + square; i = i + 1; } print sum; }") == "328350");
}

STAGE(5, "and, or") {
    CHECK(value("1 and 2") == "2");
    CHECK(value("nil and 2") == "nil");
    CHECK(value("1 or 2") == "1");
    CHECK(value("false or \"x\"") == "x");
    CHECK_MESSAGE(value("true or false and false") == "true", "and binds more than or");
    CHECK(run("let a = 1; false and (a = 2); true or (a = 3); print a;") == "1");
    CHECK_MESSAGE(value("1 < 2 and 2 < 3 or nil") == "true", "comparisons bind more than and");
    CHECK(value("nil or nil or 3 and 4") == "4");
}

STAGE(6, "functions") {
    CHECK(run("fn add(a, b) { return a + b; } print add(1, 2) * add(3, 4);") == "21");
    CHECK(run("fn f() { print 1; } print f();") == "1 nil");
    CHECK(run("fn f() { return; print 1; } print f();") == "nil");
    CHECK(run("fn f() {} print f;") == "<fn f>");
    CHECK(run("fn fib(n) { if (n < 2) return n; return fib(n - 1) + fib(n - 2); } print fib(15);") == "610");
    CHECK_MESSAGE(run("fn even(n) { if (n == 0) return true; return odd(n - 1); } fn odd(n) { if (n == 0) return false; return even(n - 1); } print even(9);") == "false",
                  "odd is defined after even, but before even is called");
}

STAGE(6, "functions and variables") {
    CHECK(run("let a = 1; fn f(a) { a = a + 1; let b = a * 10; return b; } print f(5); print a;") == "60 1");
    CHECK(run("let count = 0; fn up() { count = count + 1; return count; } up(); up(); print up();") == "3");
    CHECK_MESSAGE(run("fn twice(f, x) { return f(f(x)); } fn inc(x) { return x + 1; } print twice(inc, 5);") == "7", "functions are values");
    CHECK(run("fn inc(x) { return x + 1; } fn get() { return inc; } print get()(4);") == "5");
    CHECK(run("fn f(n) { { let a = n; { let b = a; while (true) { let c = b; return c + 1; } } } } { let x = 1; let y = f(x); print x + y; }") == "3");
    CHECK(run("{ let a = 1; let b = 2; print a + (b + 3) * 2; }") == "11");
}

STAGE(7, "compile errors") {
    for (const std::string line3 : {"print 1", "print (1;", "print ;", "let = 3;", "let 3 = 3;", "let a;", "1 = 2;", "a + b = 3;", "(a) = 3;", "print 1 + ;", "if true print 1;", "else print 1;", "}", "return 1;",
                                    "{ let a = 1; let a = 2; }", "{ fn f() {} }", "fn (a) {}", "fn f(a, a) {}", "fn f(a,) {}", "fn f(1) {}", "fn f() print 1;", "f(1;", "f(1,);", "print 1 2;", "print and;", "@"}) {
        CAPTURE(line3);
        // Nothing may be printed: the whole program is compiled before it runs.
        CHECK(run("print 0;\n\n" + line3 + " }") == "compile error in line 3");
    }
    CHECK_MESSAGE(run("print 1\n\n;") == "1", "a statement may go over several lines");
    CHECK_MESSAGE(run("print 1\n\nprint 2;") == "compile error in line 3", "in line 1 all is well. The second print is what can't be right");
    CHECK(run("{\nprint 1;\n") == "compile error in line 3");
    CHECK(run("fn f(a) { let a = 1; }") == "compile error in line 1");
}

STAGE(7, "runtime errors") {
    for (const std::string line3 : {"1 + \"a\";", "\"a\" + 1;", "\"a\" - \"b\";", "-\"a\";", "nil < 1;", "\"a\" < \"b\";", "true * 2;", "1 / 0;", "1 % 0;", "nobody;", "nobody = 1;", "nobody();", "nil();", "\"f\"();", "3(4);", "f();", "f(1, 2);"}) {
        CAPTURE(line3);
        CHECK(run("fn f(a) { return a; }\nprint 0;\n" + line3 + "\nprint 1;") == "0 runtime error in line 3");
    }
    CHECK_MESSAGE(run("fn f(a) {\n  let b = 1;\n  return b +\n   a;\n}\nf(nil);") == "runtime error in line 3", "the line of the +");
    CHECK(run("fn f(a) { return a; }\nprint f(\n1,\n2);") == "runtime error in line 2");
}

STAGE(8, "programs that never end are stopped") {
    CHECK(run("let i = 0;\nwhile (true)\n  i = i + 1;", {.steps = 100'000}).starts_with("runtime error"));
    CHECK(run("fn f(n) {\nreturn f(n + 1);\n}\nf(0);") == "runtime error in line 2");
    CHECK(run("fn f(n) { if (n == 0) return 0; return 1 + f(n - 1); } print f(998);") == "998");
    CHECK(run("fn f(n) { if (n == 0) return 0; return 1 + f(n - 1); } print f(20);", {.steps = 1'000'000, .calls = 10}) == "runtime error in line 1");
}

STAGE(8, "hostile sources are errors, not crashes") {
    auto repeat = [](const std::string& s, int n) {
        std::string out;
        for (int i = 0; i < n; ++i) out += s;
        return out;
    };
    CHECK(run("print " + repeat("(", 50) + "1" + repeat(")", 50) + ";") == "1");
    for (const std::string s : {"(", "-", "!", "{", "a = ", "if (1) ", "f(", "1 + ("}) CHECK_MESSAGE(run(repeat(s, 100'000)) == "compile error in line 1", "100 000 times " << s);
    CHECK_MESSAGE(run("print 0" + repeat(" + 1", 5000) + ";") == "5000", "a long sum isn't nested");
    const std::string good = "fn f(a, b) { if (a < b and !nil) { let c = \"x\\n\"; return c; } else return -1.5; } let i = 0; while (i < 3) { print f(i, 1) == nil; i = i + 1; }";
    CHECK(run(good) == "false false false");
    for (std::size_t n = 0; n < good.size(); ++n) {
        const auto result = run(good.substr(0, n), {.steps = 10'000});  // each result is fine, a crash isn't
        CHECK(result.size() < 1'000'000);
        std::string changed = good;
        changed.erase(n, 1);
        CHECK(run(changed, {.steps = 10'000}).size() < 1'000'000);
    }
}

STAGE(8, "prime numbers") {
    CHECK(run(R"(
        // A complete program at the end.
        fn is_prime(n) {
            let d = 2;
            while (d * d <= n) {
                if (n % d == 0) return false;
                d = d + 1;
            }
            return n > 1;
        }
        let n = 0;
        let count = 0;
        let list = "";
        while (n < 3000) {
            if (is_prime(n)) count = count + 1;
            n = n + 1;
        }
        print count;
    )") == "430");
}
