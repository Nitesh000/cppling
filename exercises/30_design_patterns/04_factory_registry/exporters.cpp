// Two plug-ins. Nobody includes them, and no other file knows these classes:
// they sign themselves up before main starts.
#include "exporter.hpp"
#include "factory_registry.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace {

struct TextExporter : Exporter {
    explicit TextExporter(char) {}
    std::string row(const std::vector<std::string>& cells) const override {
        std::string out;
        for (auto& c : cells) out += "[" + c + "]";
        return out;
    }
};

struct CsvExporter : Exporter {
    char separator;
    explicit CsvExporter(char s) : separator(s) {}
    std::string row(const std::vector<std::string>& cells) const override {
        std::string out;
        for (std::size_t i = 0; i < cells.size(); ++i) {
            if (i) out += separator;
            out += cells[i];
        }
        return out;
    }
};

const SignUp<Exporter, TextExporter, char> text("text");
const SignUp<Exporter, CsvExporter, char> csv("csv");

}  // namespace
