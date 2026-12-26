#include <iostream>

#include "cli/dev.hpp"
#include "core/check.hpp"

int main(int argc, char** argv) try {
    std::vector<std::string> args(argv + 1, argv + argc);
    auto c = cppling::load_course(cppling::find_root(std::filesystem::current_path()));
    if (args.size() >= 2 && args[0] == "check") {
        auto r = cppling::check(c, c.find(args[1]));
        std::cout << r.summary << "\n";
        for (auto& p : r.problems) std::cout << p.file << ":" << p.line << ":" << p.column << " " << p.message << "\n";
        std::cout << "--- raw\n" << r.raw;
        return r.passed() ? 0 : 1;
    }
    if (!args.empty() && args[0] == "dev") return cppling::dev_command(c, {args.begin() + 1, args.end()});
    return 2;
} catch (const std::exception& e) {
    std::cerr << "cppling: " << e.what() << "\n";
    return 1;
}
