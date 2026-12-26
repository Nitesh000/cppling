#include "cli/dev.hpp"

#include <algorithm>
#include <atomic>
#include <future>
#include <iostream>
#include <mutex>
#include <sstream>

#include "core/check.hpp"

namespace cppling {
namespace {

// Every exercise must start unsolved, and every solution must pass.
int verify(const Course& c, const std::vector<std::string>& filters) {
    std::vector<Exercise*> todo;
    for (auto* e : c.all)
        if (filters.empty() || std::ranges::any_of(filters, [&](auto& f) { return (e->rel_dir() + " " + e->id).contains(f); })) todo.push_back(e);
    if (todo.empty()) {
        std::cerr << "nothing matches\n";
        return 1;
    }
    std::mutex m;
    std::atomic<std::size_t> next = 0;
    std::vector<std::string> failures;
    auto worker = [&] {
        for (std::size_t i; (i = next++) < todo.size();) {
            const auto& e = *todo[i];
            std::string problem;
            try {
                if (auto s = check_solution(c, e); !s.passed())
                    problem = "the solution doesn't pass: " + s.summary + "\n" + (s.raw.empty() ? s.detail : s.raw);
                else if (!s.warnings.empty())
                    problem = "the solution compiles with warnings:\n" + s.warnings.front();
                else if (check(c, e).passed())
                    problem = "the exercise passes before anybody solved it";
            } catch (const std::exception& err) {
                problem = err.what();
            }
            std::scoped_lock l(m);
            std::cout << (problem.empty() ? "ok    " : "FAIL  ") << e.rel_dir() << " (" << e.id << ")" << std::endl;
            if (!problem.empty()) {
                std::cout << problem.substr(0, 6000) << std::endl;
                failures.push_back(e.id);
            }
        }
    };
    std::vector<std::future<void>> pool;
    for (unsigned i = 0; i < std::max(2u, std::thread::hardware_concurrency() / 2); ++i) pool.push_back(std::async(std::launch::async, worker));
    for (auto& p : pool) p.get();
    std::cout << "\n" << todo.size() - failures.size() << " of " << todo.size() << " exercises are fine\n";
    for (auto& f : failures) std::cout << "  fix: " << f << "\n";
    return failures.empty() ? 0 : 1;
}

}  // namespace

int dev_command(const Course& c, const std::vector<std::string>& args) {
    std::string cmd = args.empty() ? "" : args[0];
    std::vector<std::string> rest(args.empty() ? args.end() : args.begin() + 1, args.end());
    if (cmd == "verify") return verify(c, rest);
    if (cmd == "snapshot") {
        write_originals(c);
        std::cout << "Stored " << c.all.size() << " exercises in curriculum/originals\n";
        return 0;
    }
    if (cmd == "snapshot-check") {
        auto diff = originals_diff(c);
        for (auto& d : diff) std::cout << "differs from its original: " << d << "\n";
        return diff.empty() ? 0 : 1;
    }
    std::cerr << "usage: ./cppling dev verify [filter...] | snapshot | snapshot-check\n";
    return 2;
}

}  // namespace cppling
