// The main function behind every exercise that has tests. It replaces
// doctest's own report with a shorter one: what failed, where and why.
#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest/doctest.h>

#include <cstdio>
#include <mutex>
#include <string>

namespace {

struct Reporter : doctest::IReporter {
    std::ostream& out;
    const doctest::TestCaseData* test = nullptr;
    bool announced = false;
    std::mutex m;
    std::vector<std::string> sections;

    explicit Reporter(const doctest::ContextOptions& o) : out(*o.cout) {}

    void announce() {
        if (!announced) {
            out << "\n  Test: " << test->m_name << "\n";
            for (auto& s : sections) out << "        " << s << "\n";
        }
        announced = true;
    }
    void context() {
        int n = get_num_active_contexts();
        auto* const* c = get_active_contexts();
        for (int i = 0; i < n; ++i) {
            out << "    with: ";
            c[i]->stringify(&out);
            out << "\n";
        }
    }
    static void indented(std::ostream& o, const std::string& text) {
        o << "    ";
        for (char c : text) {
            o << c;
            if (c == '\n') o << "    ";
        }
        o << "\n";
    }

    void report_query(const doctest::QueryData&) override {}
    void test_run_start() override {}
    void test_run_end(const doctest::TestRunStats& s) override {
        if (s.numTestCasesFailed)
            out << "\n  " << s.numTestCasesFailed << " of " << s.numTestCasesPassingFilters << " tests failed\n";
        out << std::flush;
    }
    void test_case_start(const doctest::TestCaseData& t) override {
        test = &t;
        announced = false;
        sections.clear();
    }
    void test_case_reenter(const doctest::TestCaseData&) override { sections.clear(); }
    void test_case_end(const doctest::CurrentTestCaseStats& s) override {
        if (s.failure_flags & doctest::TestCaseFailureReason::Timeout) {
            announce();
            out << "    took " << s.seconds << " s, the limit is " << test->m_timeout << " s\n";
        }
    }
    void test_case_exception(const doctest::TestCaseException& e) override {
        std::scoped_lock l(m);
        announce();
        out << "  ✗ " << test->m_file.c_str() << ":" << test->m_line << "\n";
        out << (e.is_crash ? "    crashed: " : "    threw an exception nobody caught: ") << e.error_string << "\n";
        out << std::flush;
    }
    void subcase_start(const doctest::SubcaseSignature& s) override { sections.push_back(s.m_name.c_str()); }
    void subcase_end() override {}
    void log_assert(const doctest::AssertData& a) override {
        if (!a.m_failed) return;
        std::scoped_lock l(m);
        announce();
        out << "  ✗ " << a.m_file << ":" << a.m_line << "\n";
        out << "    " << doctest::assertString(a.m_at) << "( " << a.m_expr << " )\n";
        namespace at = doctest::assertType;
        if (a.m_at & at::is_throws)
            out << "    but no exception was thrown\n";
        else if (a.m_at & at::is_throws_as || a.m_at & at::is_throws_with)
            out << "    but " << (a.m_threw ? "it threw: " : "it did not throw ") << a.m_exception << "\n";
        else if (a.m_threw)
            out << "    but it threw: " << a.m_exception << "\n";
        else if (std::string(a.m_decomp.c_str()) != a.m_expr)
            out << "    got: " << a.m_decomp << "\n";
        context();
        out << std::flush;
    }
    void log_message(const doctest::MessageData& d) override {
        std::scoped_lock l(m);
        announce();
        if (d.m_severity != doctest::assertType::is_warn) out << "  ✗ " << d.m_file << ":" << d.m_line << "\n";
        indented(out, d.m_string.c_str());
        context();
        out << std::flush;
    }
    void test_case_skipped(const doctest::TestCaseData&) override {}
};

}  // namespace

DOCTEST_REGISTER_REPORTER("cppling", 1, Reporter);

int main(int argc, char** argv) {
    doctest::Context context(argc, argv);
    context.setOption("reporters", "cppling");
    context.setOption("no-colors", true);
    return context.run();
}
