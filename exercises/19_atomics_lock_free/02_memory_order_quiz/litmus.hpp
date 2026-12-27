// A tiny model of the C++ memory rules for two threads. It tries every order in which the operations of each thread may be
// swapped, and every way to mix the two threads. Running the real programs a million times proves nothing: your
// processor may be stricter than C++.
#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <vector>

struct Op {
    bool store;
    int var;  // 0 or 1
    int reg;  // for loads: which result it fills
    std::memory_order order;
};

inline Op store_1(int var, std::memory_order o) { return {true, var, 0, o}; }
inline Op load_to(int reg, int var, std::memory_order o) { return {false, var, reg, o}; }

using Program = std::vector<Op>;
using Results = std::array<int, 2>;

// `first` comes before `second` in the source. May they swap?
inline bool may_swap(const Op& first, const Op& second) {
    using enum std::memory_order;
    if (first.var == second.var) return false;
    if (!first.store && (first.order == acquire || first.order == seq_cst)) return false;
    if (second.store && (second.order == release || second.order == seq_cst)) return false;
    return !(first.order == seq_cst && second.order == seq_cst);
}

inline std::vector<Program> allowed_orders(const Program& p) {
    if (p.size() == 2 && may_swap(p[0], p[1])) return {p, {p[1], p[0]}};
    return {p};
}

inline void interleave(const Program& a, std::size_t i, const Program& b, std::size_t j, std::array<int, 2> memory, Results r,
                       std::vector<Results>& out) {
    if (i == a.size() && j == b.size()) out.push_back(r);
    auto run = [&](const Op& op, std::size_t ni, std::size_t nj) {
        auto m = memory;
        auto results = r;
        if (op.store)
            m[op.var] = 1;
        else
            results[op.reg] = m[op.var];
        interleave(a, ni, b, nj, m, results, out);
    };
    if (i < a.size()) run(a[i], i + 1, j);
    if (j < b.size()) run(b[j], i, j + 1);
}

// Both threads have two operations each. Can the program end with these results?
inline bool possible(const Program& a, const Program& b, Results wanted) {
    std::vector<Results> out;
    for (auto& x : allowed_orders(a))
        for (auto& y : allowed_orders(b)) interleave(x, 0, y, 0, {0, 0}, {0, 0}, out);
    return std::ranges::find(out, wanted) != out.end();
}
