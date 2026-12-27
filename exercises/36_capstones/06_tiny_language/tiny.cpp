// tiny_language: Capstone: a programming language
//
// Tiny is a small language that looks like this:
//
//     fn fib(n) {
//         if (n < 2) return n;
//         return fib(n - 1) + fib(n - 2);
//     }
//     let i = 0;
//     while (i < 10) { print fib(i); i = i + 1; }
//
// You write it the way Python, Lua and Java work: source -> tokens -> bytecode
// -> a virtual machine that runs the bytecode. The machine has a stack:
//
//     1 + 2 * 3   becomes     constant 1      stack: 1
//                             constant 2             1 2
//                             constant 3             1 2 3
//                             multiply               1 6
//                             add                    7
//
// The parser produces bytecode directly, while it reads. For expressions, use
// PRECEDENCE CLIMBING (also called Pratt parsing): parse(level) reads one operand,
// then goes on as long as the next operator binds at least as strongly as
// `level`. Before the right side it calls itself with the next higher level.
//
// From weak to strong:  =   or   and   == !=   < <= > >=   + -   * / %   ! -(sign)   call()
// "=" groups from the right, the others from the left.
//
// YOUR TASK, in stages. tiny.hpp has tokens, values and all instructions.
//
//   1. tokenize. Numbers: 12 or 1.5. Strings in "...", with \n \" and \\, and
//      they may contain line breaks. Comments from // to the end of the line. Names:
//      letters, digits and _, not starting with a digit.
//   2. Statements `print expression;` and `expression;` with numbers, all operators
//      for them, and parentheses.
//   3. Strings (+ joins two of them), true, false, nil, ==, !=, !. Only false and
//      nil count as false. Values of different types are never equal.
//   4. `let x = value;` and assignment. Outside of blocks, x is global. Inside
//      { } it is a local, lives in a slot of the stack and ends with the block. An
//      inner x hides an outer one. `let x = x;` still sees the outer one.
//   5. if (c) s else s, while (c) s, and, or. The last two give one of their
//      operands back, and evaluate the right one only if necessary.
//   6. fn, return and calls. Functions are defined outside of blocks, are global
//      values, and see only their own locals and globals. Without return the
//      result is nil. Globals are looked up while running, so functions can call
//      each other in any order.
//   7. Errors with the right line: of the token that can't be right for
//      CompileError; of the operator, the name or the "(" of a call for RuntimeError.
//   8. The limits: a program from a stranger can't hang or crash the host.
//
// Compile errors: anything that doesn't fit the grammar, an unknown character, a
// string without end (the line where it starts), an assignment to something that isn't a
// name, two locals with one name in the same block, two parameters with one name,
// return outside of a function, fn inside a block, too deep nesting.
// Runtime errors: operands of the wrong type (< and arithmetic want numbers), / or
// % by zero, unknown global, calling something that isn't a function, wrong
// number of arguments, too many steps, too many calls inside each other.
//
// Check it:  ./cppling check tiny_language
// Stuck?     ./cppling hint tiny_language
#include "tiny.hpp"


namespace tiny {

std::vector<Token> tokenize(std::string_view source) {
    // TODO
    return {{Kind::end, "", 1}};
}

std::shared_ptr<const Function> compile(std::string_view source, const Limits& limits) {
    // TODO: a class Compiler, in an anonymous namespace above
    return std::make_shared<Function>();
}

void run(std::string_view source, std::string& output, const Limits& limits) {
    // TODO: a class Machine, with a stack of values and a stack of calls
}

}  // namespace tiny
