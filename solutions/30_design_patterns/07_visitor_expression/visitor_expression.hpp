// visitor_expression: solution

#pragma once

#include <memory>
#include <string>
#include <utility>
#include <variant>

struct Expr;
// A unique_ptr may point to a type that isn't complete yet. A std::variant
// needs complete types, so the pointers break the circle.
using Child = std::unique_ptr<Expr>;

struct Number { int value; };
struct Add { Child left, right; };
struct Multiply { Child left, right; };
struct Negate { Child operand; };

struct Expr {
    std::variant<Number, Add, Multiply, Negate> node;
};

inline Child box(Expr e) { return std::make_unique<Expr>(std::move(e)); }

inline Expr num(int v) { return {Number{v}}; }
inline Expr add(Expr l, Expr r) { return {Add{box(std::move(l)), box(std::move(r))}}; }
inline Expr mul(Expr l, Expr r) { return {Multiply{box(std::move(l)), box(std::move(r))}}; }
inline Expr neg(Expr o) { return {Negate{box(std::move(o))}}; }

template <class... Fs>
struct overloaded : Fs... {
    using Fs::operator()...;
};

// Try it: delete one line below and compile. That error is the whole point.
inline int evaluate(const Expr& e) {
    return std::visit(overloaded{
                          [](const Number& n) { return n.value; },
                          [](const Add& a) { return evaluate(*a.left) + evaluate(*a.right); },
                          [](const Multiply& m) { return evaluate(*m.left) * evaluate(*m.right); },
                          [](const Negate& n) { return -evaluate(*n.operand); },
                      },
                      e.node);
}

inline std::string to_text(const Expr& e) {
    return std::visit(overloaded{
                          [](const Number& n) { return std::to_string(n.value); },
                          [](const Add& a) { return "(" + to_text(*a.left) + " + " + to_text(*a.right) + ")"; },
                          [](const Multiply& m) { return to_text(*m.left) + " * " + to_text(*m.right); },
                          [](const Negate& n) { return "-" + to_text(*n.operand); },
                      },
                      e.node);
}

inline int count_numbers(const Expr& e) {
    return std::visit(overloaded{
                          [](const Number&) { return 1; },
                          [](const Add& a) { return count_numbers(*a.left) + count_numbers(*a.right); },
                          [](const Multiply& m) { return count_numbers(*m.left) + count_numbers(*m.right); },
                          [](const Negate& n) { return count_numbers(*n.operand); },
                      },
                      e.node);
}

// The trade-off is called the "expression problem":
//   variant + visit      a new OPERATION is easy, a new KIND touches them all
//   virtual functions    a new KIND is easy, a new OPERATION touches them all
// So ask what will change more often. Clang's syntax tree has hundreds of kinds
// and thousands of operations, and generates visitors with macros.
