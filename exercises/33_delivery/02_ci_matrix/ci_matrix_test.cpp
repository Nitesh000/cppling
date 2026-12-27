#include "yaml_lite.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <regex>
#include <set>
#include <string>
#include <vector>

namespace {

Yaml workflow() { return YamlReader::file("ci.yml"); }

std::set<std::string> texts(const Yaml& y) {
    std::set<std::string> out;
    if (y.kind == Yaml::Kind::Text && !y.text.empty()) out.insert(y.text);
    for (auto& i : y.list) out.insert(i.text);
    for (auto& [k, _] : y.map) out.insert(k);
    return out;
}

// All commands of a job in one text, with a line for each.
std::string commands(const Yaml& job) {
    std::string out;
    for (auto& s : job["steps"].list) out += s["run"].text + "\n";
    return std::regex_replace(out, std::regex(R"(\\\n\s*)"), " ");
}

std::size_t position(const Yaml& job, const std::string& pattern) {
    std::smatch m;
    const std::string all = commands(job);
    return std::regex_search(all, m, std::regex(pattern)) ? static_cast<std::size_t>(m.position()) : std::string::npos;
}

void check_steps(const Yaml& job) {
    const auto& steps = job["steps"].list;
    REQUIRE_MESSAGE(!steps.empty(), "the job has no steps");
    const auto checkout = std::ranges::find_if(steps, [](auto& s) { return s["uses"].text.starts_with("actions/checkout@"); });
    REQUIRE_MESSAGE(checkout != steps.end(), "the machine is empty at first: it needs actions/checkout");
    const auto first_run = std::ranges::find_if(steps, [](auto& s) { return static_cast<bool>(s["run"]); });
    CHECK_MESSAGE(checkout < first_run, "check out the code before the first command");
    const auto configure = position(job, R"(cmake\s+(?!--build)[^\n]*-B)"), build = position(job, R"(cmake\s+--build)"),
               test = position(job, R"(ctest\b[^\n]*--output-on-failure)");
    CHECK_MESSAGE(configure != std::string::npos, "a step has to configure: cmake -S . -B ...");
    CHECK_MESSAGE(build != std::string::npos, "a step has to build: cmake --build ...");
    CHECK_MESSAGE(test != std::string::npos, "a step has to run ctest with --output-on-failure, otherwise the log doesn't say why a test failed");
    CHECK_MESSAGE((configure < build && build < test), "the order is: configure, build, test");
}

}  // namespace

TEST_CASE("the file is correct YAML") {
    std::string error;
    try {
        (void)workflow();
    } catch (const std::exception& e) {
        error = e.what();
    }
    CHECK_MESSAGE(error.empty(), error);
}

TEST_CASE("1. it runs for pull requests, and for pushes to main") {
    const auto w = workflow();
    const auto events = texts(w["on"]);
    CHECK_MESSAGE(events.contains("pull_request"), "`on` has no pull_request");
    REQUIRE_MESSAGE(events.contains("push"), "`on` has no push");
    CHECK_MESSAGE((texts(w["on"]["push"]["branches"]) == std::set<std::string>{"main"}), "push should have `branches` with only main");
}

TEST_CASE("2. the matrix has every combination") {
    const auto w = workflow();
    const auto& job = w["jobs"]["test"];
    const auto& matrix = job["strategy"]["matrix"];
    CHECK_MESSAGE((texts(matrix["os"]) == std::set<std::string>{"ubuntu-24.04", "macos-15"}), "matrix.os should be ubuntu-24.04 and macos-15");
    CHECK_MESSAGE((texts(matrix["build_type"]) == std::set<std::string>{"Debug", "Release"}), "matrix.build_type should be Debug and Release");
    CHECK_MESSAGE(std::regex_match(job["runs-on"].text, std::regex(R"(\$\{\{\s*matrix\.os\s*\}\})")), "runs-on is \"", job["runs-on"].text,
                  "\", so the matrix has no influence on the system");
    CHECK_MESSAGE(job["strategy"]["fail-fast"].text == "false", "by default the first failure cancels all others");
}

TEST_CASE("3. the job test does its work") {
    const auto w = workflow();
    check_steps(w["jobs"]["test"]);
    CHECK_MESSAGE(position(w["jobs"]["test"], R"(-DCMAKE_BUILD_TYPE=["']?\$\{\{\s*matrix\.build_type\s*\}\})") != std::string::npos,
                  "cmake has to get the build type of the matrix, or the same thing is built twice");
}

TEST_CASE("4. the job sanitizers") {
    const auto w = workflow();
    const auto& job = w["jobs"]["sanitizers"];
    REQUIRE_MESSAGE(static_cast<bool>(job), "there is no job with the name sanitizers");
    CHECK(job["runs-on"].text == "ubuntu-24.04");
    check_steps(job);
    CHECK_MESSAGE(position(job, R"(-DCMAKE_CXX_FLAGS=[^\n]*-fsanitize=(address,undefined|undefined,address))") != std::string::npos,
                  "the sanitizers aren't switched on for the compiler");
}

TEST_CASE("5. no job can hang for hours") {
    const auto w = workflow();
    REQUIRE(static_cast<bool>(w["jobs"]));
    for (auto& [name, job] : w["jobs"].map) {
        CAPTURE(name);
        const int minutes = std::atoi(job["timeout-minutes"].text.c_str());
        CHECK_MESSAGE((minutes >= 1 && minutes <= 30), "timeout-minutes should be 1 to 30. Without it, it's 6 hours");
    }
}

TEST_CASE("6. the workflow may only read") {
    const auto w = workflow();
    const auto& p = w["permissions"];
    REQUIRE_MESSAGE(static_cast<bool>(p), "there are no permissions at the top level");
    CHECK(p["contents"].text == "read");
    CHECK_MESSAGE(p.map.size() == 1, "nothing else is needed");
}

TEST_CASE("7. a new push cancels the old run of the same branch") {
    const auto w = workflow();
    const auto& c = w["concurrency"];
    CHECK_MESSAGE(c["group"].text.find("github.ref") != std::string::npos, "the group has to contain the branch");
    CHECK(c["cancel-in-progress"].text == "true");
}

TEST_CASE("every action has a fixed version") {
    const auto w = workflow();
    for (auto& [name, job] : w["jobs"].map)
        for (auto& s : job["steps"].list) {
            if (!s["uses"]) continue;
            CAPTURE(s["uses"].text);
            CHECK_MESSAGE(std::regex_search(s["uses"].text, std::regex("@(v[0-9]+[0-9.]*|[0-9a-f]{40})$")), "a branch such as master can change every day");
        }
}
