// Reads the Dockerfile the way Docker does: comments are ignored, and a line that
// ends with a backslash goes on in the next one.
#include <doctest/doctest.h>

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <fstream>
#include <iterator>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

namespace {

struct Instruction {
    std::string word;  // in capitals: RUN
    std::string args;
    int line = 0;
};
struct Stage {
    std::string image, name;
    std::vector<Instruction> steps;
};

std::string trim(std::string s) {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.pop_back();
    std::size_t i = 0;
    while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) ++i;
    return s.substr(i);
}

std::vector<Stage> read() {
    std::ifstream in("Dockerfile");
    std::vector<Instruction> all;
    std::string line, joined;
    int number = 0, start = 0;
    while (std::getline(in, line)) {
        ++number;
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;
        if (joined.empty()) start = number;
        const bool more = line.back() == '\\';
        if (more) line.pop_back();
        joined += line + " ";
        if (more) continue;
        joined = trim(joined);
        const auto space = std::min(joined.find(' '), joined.size());
        std::string word = joined.substr(0, space);
        std::ranges::transform(word, word.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
        all.push_back({word, trim(joined.substr(space)), start});
        joined.clear();
    }
    std::vector<Stage> stages;
    static const std::regex as(R"((\S+)(\s+[aA][sS]\s+(\S+))?)");
    for (auto& i : all) {
        if (i.word == "FROM") {
            std::string args = std::regex_replace(i.args, std::regex(R"(--platform=\S+\s+)"), "");
            std::smatch m;
            if (std::regex_match(args, m, as)) stages.push_back({m[1], m[3], {}});
            else stages.push_back({args, "", {}});
        } else if (!stages.empty()) {
            stages.back().steps.push_back(i);
        }
    }
    return stages;
}

bool has(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }
bool is_builder(const std::string& image) { return std::regex_search(image, std::regex("(^|/)(gcc|clang|silkeh/clang|buildpack-deps|cmake)")); }

}  // namespace

TEST_CASE("1. there is a stage for building and one for running") {
    const auto s = read();
    REQUIRE_MESSAGE(s.size() >= 2, "found ", s.size(), " FROM line(s), a multi-stage build has at least two");
    CHECK_MESSAGE(!s.front().name.empty(), "give the first stage a name: FROM image AS name");
    CHECK_MESSAGE(!is_builder(s.back().image), "the last stage starts from ", s.back().image, ", which brings a whole compiler");
    for (auto& i : s.back().steps) {
        CAPTURE(i.line);
        CHECK_MESSAGE(!(i.word == "RUN" && std::regex_search(i.args, std::regex(R"(\b(cmake|ninja|make|g\+\+|gcc|clang)\b)"))), "nothing is built in the last stage");
    }
}

TEST_CASE("2. every image has a fixed version") {
    const auto stages = read();
    for (auto& s : stages) {
        const bool earlier = std::ranges::any_of(stages, [&](auto& o) { return o.name == s.image; });
        if (earlier || s.image == "scratch") continue;
        CAPTURE(s.image);
        const auto tag = s.image.find(':', s.image.rfind('/') == std::string::npos ? 0 : s.image.rfind('/'));
        CHECK_MESSAGE((tag != std::string::npos || has(s.image, "@sha256:")), "without a tag you get whatever is the newest today");
        CHECK_MESSAGE(!s.image.ends_with(":latest"), "\"latest\" is another image next month");
    }
}

TEST_CASE("3. the image gets the finished program and nothing else") {
    const auto s = read();
    REQUIRE(s.size() >= 2);
    int copies = 0;
    for (auto& i : s.back().steps) {
        if (i.word != "COPY" && i.word != "ADD") continue;
        CAPTURE(i.line);
        CAPTURE(i.args);
        std::smatch m;
        REQUIRE_MESSAGE(std::regex_search(i.args, m, std::regex(R"(--from=(\S+)\s+(\S+))")), "copy from the build stage with --from, not from your computer");
        const std::string from = m[1], what = m[2];
        CHECK_MESSAGE(std::ranges::any_of(s, [&](auto& o) { return !o.name.empty() && o.name == from; }), "there is no stage with this name");
        CHECK_MESSAGE(has(what, "server"), "only the program is needed: the file build/server");
        ++copies;
    }
    CHECK_MESSAGE(copies >= 1, "the program has to get from the first stage into the last one: COPY --from=...");
}

TEST_CASE("4. a change in the source code doesn't install the packages again") {
    const auto s = read();
    REQUIRE_FALSE(s.empty());
    int install = 0, first_copy = 0, src_copy = 0, build = 0, src_copies = 0;
    for (auto& i : s.front().steps) {
        if (i.word == "RUN" && has(i.args, "apt-get install")) install = i.line;
        if (i.word == "COPY" || i.word == "ADD") {
            if (!first_copy) first_copy = i.line;
            src_copy = i.line;
            ++src_copies;
            CHECK_MESSAGE((has(i.args, "src") || src_copies == 1), "after src nothing else should be copied, line ", i.line);
        }
        if (i.word == "RUN" && has(i.args, "cmake") && !has(i.args, "apt-get") && !build) build = i.line;
    }
    REQUIRE_MESSAGE(install, "the first stage has to install cmake with apt-get install");
    REQUIRE_MESSAGE(first_copy, "the first stage needs the source code");
    REQUIRE_MESSAGE(build, "the first stage has to run cmake");
    CHECK_MESSAGE(install < first_copy, "line ", first_copy, " changes with every commit, so all layers after it are built again");
    CHECK_MESSAGE(src_copy < build, "the source code has to be there before the build");
}

TEST_CASE("5. apt-get is used in one clean step") {
    for (auto& s : read())
        for (auto& i : s.steps) {
            if (i.word != "RUN" || !has(i.args, "apt-get")) continue;
            CAPTURE(i.line);
            CHECK_MESSAGE((has(i.args, "apt-get update") && has(i.args, "apt-get install")), "update and install belong in the same RUN");
            CHECK_MESSAGE(has(i.args, "--no-install-recommends"), "recommended packages are rarely needed");
            CHECK_MESSAGE(has(i.args, "rm -rf /var/lib/apt/lists"), "deleting the lists in a later RUN doesn't make the image smaller");
        }
}

TEST_CASE("6. it is a release build") {
    const auto s = read();
    REQUIRE_FALSE(s.empty());
    bool release = false, builds = false;
    for (auto& i : s.front().steps) {
        release = release || (i.word == "RUN" && has(i.args, "-DCMAKE_BUILD_TYPE=Release"));
        builds = builds || (i.word == "RUN" && has(i.args, "cmake --build"));
    }
    CHECK_MESSAGE(release, "without a build type CMake doesn't optimise");
    CHECK_MESSAGE(builds, "the program has to be built with cmake --build");
}

TEST_CASE("7. there are no secrets in any layer") {
    static const std::regex secret("(PASSWORD|PASSWD|SECRET|TOKEN|API_?KEY|hunter2)", std::regex::icase);
    for (auto& s : read())
        for (auto& i : s.steps) {
            CAPTURE(i.line);
            CHECK_MESSAGE(!std::regex_search(i.args, secret), "hand secrets over when the container starts, not when the image is built");
        }
}

TEST_CASE("8. the program doesn't run as root") {
    const auto s = read();
    REQUIRE_FALSE(s.empty());
    std::string user;
    for (auto& i : s.back().steps)
        if (i.word == "USER") user = i.args;
    CHECK_MESSAGE(!user.empty(), "the last stage needs a USER");
    CHECK_MESSAGE(!std::regex_match(user, std::regex("(root|0)(:.*)?")), "USER ", user, " is the administrator");
}

TEST_CASE("9. the program gets the signals itself") {
    const auto s = read();
    REQUIRE_FALSE(s.empty());
    std::string entry;
    for (auto& i : s.back().steps)
        if (i.word == "ENTRYPOINT") entry = i.args;
    CAPTURE(entry);
    REQUIRE_MESSAGE(!entry.empty(), "the last stage needs an ENTRYPOINT");
    CHECK_MESSAGE(std::regex_match(entry, std::regex(R"re(\[\s*"[^"]+"(\s*,\s*"[^"]*")*\s*\])re")), "use the JSON form, with double quotes");
    CHECK_MESSAGE(has(entry, "server"), "it should start the server");
    CHECK_MESSAGE(!std::regex_search(entry, std::regex(R"("(/bin/)?(ba)?sh")")), "a shell in between keeps the signals for itself");
}
