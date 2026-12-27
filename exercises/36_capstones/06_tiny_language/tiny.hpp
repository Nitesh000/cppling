// The pieces of the Tiny language that are the same for everybody. You don't
// edit this file; tokenize, compile and run are yours to write in tiny.cpp.
#pragma once

#include <charconv>
#include <cmath>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace tiny {

// ---------------------------------------------------------------- tokens

enum class Kind {
    number, string, name,
    // keywords: let fn return if else while print true false nil and or
    let_, fn_, return_, if_, else_, while_, print_, true_, false_, nil_, and_, or_,
    // ( ) { } , ; + - * / %
    left_paren, right_paren, left_brace, right_brace, comma, semicolon, plus, minus, star, slash, percent,
    // = == ! != < <= > >=
    assign, equal, not_, not_equal, less, less_equal, greater, greater_equal,
    end,  // always the last token
};

struct Token {
    Kind kind;
    std::string text;  // as in the source. For strings: the finished value, without quotes
    int line;          // starts at 1
};

// ---------------------------------------------------------------- values

struct Function;
using Value = std::variant<std::monostate, bool, double, std::string, std::shared_ptr<const Function>>;  // monostate is nil

// ---------------------------------------------------------------- bytecode

enum class Op {
    constant,       // push constants[arg]
    nil,            // push nil
    pop,            // throw the top away
    get_local,      // push a copy of slot arg of this call
    set_local,      // copy the top into slot arg. The top stays: an assignment has a value
    define_global,  // pop, and store it as the global with the name constants[arg]
    get_global,     // push the global with the name constants[arg]
    set_global,     // copy the top into this global. The top stays
    add, subtract, multiply, divide, modulo,                                 // pop b, pop a, push a op b
    equal, not_equal, less, less_equal, greater, greater_equal,              // the same
    negate, not_,   // replace the top
    jump,           // go on at instruction arg
    jump_if_false,  // the same, if the top is false or nil. The top stays
    call,           // call with arg arguments. The stack: function, argument 1, 2, ...
    return_,        // pop the result, drop everything of this call, push the result
    print,          // pop and print with a line break
};

// Real virtual machines pack this into 1 to 4 bytes.
struct Instruction {
    Op op;
    int arg = 0;
    int line = 0;  // for error messages
};

// The program itself is a function too, with an empty name.
struct Function {
    std::string name;
    int parameters = 0;
    std::vector<Instruction> code;
    std::vector<Value> constants;
};

// ---------------------------------------------------------------- errors

struct Error : std::runtime_error {
    Error(int l, const std::string& what) : std::runtime_error("line " + std::to_string(l) + ": " + what), line(l) {}
    int line;
};
struct CompileError : Error {
    using Error::Error;
};
struct RuntimeError : Error {
    using Error::Error;
};

// ---------------------------------------------------------------- the library

struct Limits {
    long long steps = 100'000'000;  // instructions
    std::size_t calls = 1000;       // functions inside each other
    int nesting = 200;              // expressions and statements inside each other
};

std::vector<Token> tokenize(std::string_view source);
std::shared_ptr<const Function> compile(std::string_view source, const Limits& limits = {});
// Compiles and runs. Adds everything that is printed to `output`, also if an error follows.
void run(std::string_view source, std::string& output, const Limits& limits = {});

// What print shows.
inline std::string show(const Value& value) {
    if (auto* b = std::get_if<bool>(&value)) return *b ? "true" : "false";
    if (auto* s = std::get_if<std::string>(&value)) return *s;
    if (auto* f = std::get_if<std::shared_ptr<const Function>>(&value)) return "<fn " + (*f)->name + ">";
    if (auto* n = std::get_if<double>(&value)) {
        if (std::abs(*n) < 1e15 && *n == std::floor(*n)) return std::to_string(static_cast<long long>(*n));
        char buffer[32];
        return {buffer, std::to_chars(buffer, buffer + sizeof buffer, *n).ptr};
    }
    return "nil";
}

}  // namespace tiny
