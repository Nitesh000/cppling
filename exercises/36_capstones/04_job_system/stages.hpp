// Runs the tests stage by stage. You don't edit this file.
//
// STAGE(2, "strings") { ... } is a test that belongs to stage 2. It only runs
// if all earlier stages pass, so you always see the problems of the stage you
// are working on, and nothing else. At the end there is a list of all stages.
#pragma once

#include <doctest/doctest.h>

#include <cstdlib>
#include <map>
#include <ostream>
#include <string>

namespace stages {

inline int failed = 0;  // the first stage with a failed test, 0: none so far
inline bool open(int stage) { return failed == 0 || stage <= failed; }

struct Progress : doctest::IReporter {
    std::ostream& out;
    std::map<int, std::string> names;  // stage -> name of its first test
    int current = 0;

    explicit Progress(const doctest::ContextOptions& options) : out(*options.cout) {}

    void test_case_start(const doctest::TestCaseData& test) override {
        const std::string name = test.m_name;  // "stage 2: strings"
        current = std::atoi(name.c_str() + 6);
        names.emplace(current, name.substr(name.find(':') + 2));
    }
    void test_case_end(const doctest::CurrentTestCaseStats& stats) override {
        if (stats.failure_flags != 0 && failed == 0) failed = current;
    }
    void test_run_end(const doctest::TestRunStats&) override {
        if (failed == 0) return;
        out << "\n  Your progress:\n";
        for (const auto& [stage, name] : names)
            out << "    stage " << stage << "  " << (stage < failed ? "done     " : stage == failed ? "NOW      " : "waiting  ") << name << "\n";
    }

    void report_query(const doctest::QueryData&) override {}
    void test_run_start() override {}
    void test_case_reenter(const doctest::TestCaseData&) override {}
    void test_case_exception(const doctest::TestCaseException&) override {}
    void subcase_start(const doctest::SubcaseSignature&) override {}
    void subcase_end() override {}
    void log_assert(const doctest::AssertData&) override {}
    void log_message(const doctest::MessageData&) override {}
    void test_case_skipped(const doctest::TestCaseData&) override {}
};

}  // namespace stages

DOCTEST_REGISTER_LISTENER("stages", 1, stages::Progress);

#define STAGE_IMPL(function, number, name)          \
    static void function();                         \
    TEST_CASE("stage " #number ": " name) {         \
        if (stages::open(number)) function();       \
    }                                               \
    static void function()
#define STAGE(number, name) STAGE_IMPL(DOCTEST_ANONYMOUS(stage_test_), number, name)
