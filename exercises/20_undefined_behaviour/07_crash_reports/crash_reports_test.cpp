#include "crash_reports.hpp"

#include <doctest/doctest.h>

#include <regex>
#include <string>
#include <string_view>
#include <vector>

#include "reports.hpp"

// The tests don't contain the answers. They find them in the reports, the same
// way as you do.
namespace {

std::string after(std::string_view text, std::string_view mark) {
    auto at = text.find(mark);
    return at == std::string_view::npos ? "" : std::string(text.substr(at));
}

// The number that the first group of the pattern finds.
int number(const std::string& text, const char* pattern) {
    std::smatch m;
    return std::regex_search(text, m, std::regex(pattern)) ? std::stoi(m[1]) : -999;
}

}  // namespace

TEST_CASE("report 1: memory that was already freed") {
    std::string report(report_1);
    CHECK_MESSAGE((read_in_line == number(after(report, "READ of size"), R"(#0 .*inbox\.cpp:(\d+))")),
                  "question 1: wrong. Look at frame #0 below 'READ of size'");
    CHECK_MESSAGE((freed_by_main_in_line == number(after(report, "freed by"), R"(in main .*inbox\.cpp:(\d+))")),
                  "question 2: wrong. The list below 'freed by' ends in main");
    CHECK_MESSAGE((freed_bytes == number(report, R"((\d+)-byte region)")),
                  "question 3: wrong. The report describes the region it lies in");
}

TEST_CASE("report 2: one step too far") {
    std::string report(report_2);
    int from = number(report, R"(\[(\d+), \d+\) 'hours')");
    int to = number(report, R"(\[\d+, (\d+)\) 'hours')");
    int access = number(report, R"(Memory access at offset (\d+))");
    CHECK_MESSAGE((overflow_in_line == number(report, R"(#0 .*week\.cpp:(\d+))")),
                  "question 1: wrong. Look at frame #0 of the first list");
    CHECK_MESSAGE((array_bytes == to - from), "question 2: wrong. Subtract the two numbers in front of 'hours'");
    CHECK_MESSAGE((value_of_i == (access - from) / 4),
                  "question 3: wrong. How far from the start of the array was the access, in ints?");
}

TEST_CASE("report 3: a null pointer on a journey") {
    std::string report(report_3);
    int own = -1;
    int receiver = -1;  // the outermost frame that received a null pointer
    std::regex frame(R"(#(\d+) +.*\((.*)\) at (\S+):)");
    for (std::sregex_iterator it(report.begin(), report.end(), frame), end; it != end; ++it) {
        int n = std::stoi((*it)[1]);
        if (own < 0 && (*it)[3] == "shop.cpp") own = n;
        if ((*it)[2].str().find("=0x0") != std::string::npos) receiver = n;
    }
    CHECK_MESSAGE((first_own_frame == own), "question 1: wrong. Go down from #0 until the file is shop.cpp");
    CHECK_MESSAGE((guilty_frame == receiver + 1),
                  "question 2: wrong. A function with the parameter 0x0 only received it. Who called with it first?");
}
