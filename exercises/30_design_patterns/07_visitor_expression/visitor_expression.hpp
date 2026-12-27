// visitor_expression: The kind that somebody forgot
//
// Compilers, databases and spreadsheets all store expressions as trees:
//
//     1 + 2 * 3      Add
//                     +-- Number 1
//                     +-- Multiply
//                          +-- Number 2
//                          +-- Number 3
//
// Many operations walk such a tree: calculate it, print it, count something.
// Below, every operation asks each node "are you a Number? are you an Add?"
// with dynamic_cast. Last week somebody added Negate and updated only one of
// the three functions. The compiler was silent, and now the program is wrong.
//
// A VISITOR has one function for each kind of node, and the compiler checks that
// none is missing. The classic version needs a virtual `accept` in every class.
// With a closed set of kinds, a std::variant and std::visit do it for you. A
// tree refers to itself, and that works through pointers to an incomplete type:
//
//     struct Folder;
//     struct Link { std::unique_ptr<Folder> target; };
//     struct Folder { std::variant<File, Link> entry; };
//
// YOUR TASK: refactor.
//   - Expr becomes a struct with a member `node`, a std::variant of all kinds
//   - evaluate, to_text and count_numbers use std::visit WITHOUT a generic
//     `auto` fallback, so that nobody can forget a kind again
//   - no virtual functions and no dynamic_cast are left
//   - num, add, mul and neg can still be called as before
//   - Negate works everywhere. As text it is "-" and then its operand: "-3",
//     "-(1 + 2)"
//
// Check it:  ./cppling check visitor_expression
// Stuck?     ./cppling hint visitor_expression

#pragma once

#include <memory>
#include <string>
#include <utility>

struct Node {
    virtual ~Node() = default;
};
using Expr = std::unique_ptr<Node>;

struct Number : Node {
    int value;
    explicit Number(int v) : value(v) {}
};
struct Add : Node {
    Expr left, right;
    Add(Expr l, Expr r) : left(std::move(l)), right(std::move(r)) {}
};
struct Multiply : Node {
    Expr left, right;
    Multiply(Expr l, Expr r) : left(std::move(l)), right(std::move(r)) {}
};
struct Negate : Node {
    Expr operand;
    explicit Negate(Expr o) : operand(std::move(o)) {}
};

inline Expr num(int v) { return std::make_unique<Number>(v); }
inline Expr add(Expr l, Expr r) { return std::make_unique<Add>(std::move(l), std::move(r)); }
inline Expr mul(Expr l, Expr r) { return std::make_unique<Multiply>(std::move(l), std::move(r)); }
inline Expr neg(Expr o) { return std::make_unique<Negate>(std::move(o)); }

inline int evaluate(const Expr& e) {
    if (auto* n = dynamic_cast<const Number*>(e.get())) return n->value;
    if (auto* a = dynamic_cast<const Add*>(e.get())) return evaluate(a->left) + evaluate(a->right);
    if (auto* m = dynamic_cast<const Multiply*>(e.get())) return evaluate(m->left) * evaluate(m->right);
    if (auto* n = dynamic_cast<const Negate*>(e.get())) return -evaluate(n->operand);
    return 0;
}

inline std::string to_text(const Expr& e) {
    if (auto* n = dynamic_cast<const Number*>(e.get())) return std::to_string(n->value);
    if (auto* a = dynamic_cast<const Add*>(e.get())) return "(" + to_text(a->left) + " + " + to_text(a->right) + ")";
    if (auto* m = dynamic_cast<const Multiply*>(e.get())) return to_text(m->left) + " * " + to_text(m->right);
    return "?";
}

inline int count_numbers(const Expr& e) {
    if (dynamic_cast<const Number*>(e.get())) return 1;
    if (auto* a = dynamic_cast<const Add*>(e.get())) return count_numbers(a->left) + count_numbers(a->right);
    if (auto* m = dynamic_cast<const Multiply*>(e.get())) return count_numbers(m->left) + count_numbers(m->right);
    return 0;
}
