#include "logstat_cli.hpp"

#include <doctest/doctest.h>
#include <unistd.h>

#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>
#include <sstream>
#include <string>
#include <vector>

namespace {

struct Result {
    int code;
    std::string out;
    std::string err;
};

Result logstat(std::vector<std::string> args, const std::string& input) {
    args.insert(args.begin(), "logstat");
    std::vector<const char*> argv;
    for (const auto& a : args) argv.push_back(a.c_str());
    std::istringstream in(input);
    std::ostringstream out, err;
    int code = run(static_cast<int>(argv.size()), argv.data(), in, out, err);
    return {code, out.str(), err.str()};
}

// A configuration file that disappears at the end of the test.
struct ConfigFile {
    std::filesystem::path path;
    explicit ConfigFile(const std::string& text) {
        static int n = 0;
        path = std::filesystem::temp_directory_path() /
               ("cppling-logstat-" + std::to_string(getpid()) + "-" + std::to_string(++n) + ".toml");
        std::ofstream(path) << text;
    }
    ~ConfigFile() {
        std::error_code ignored;
        std::filesystem::remove(path, ignored);
    }
    ConfigFile(const ConfigFile&) = delete;
    std::string name() const { return path.string(); }
};

const std::string sample =
    R"({"level": "error", "service": "shop", "ms": 120}
{"level": "debug", "service": "mail", "ms": 2}
{"level": "WARNING", "service": "shop", "ms": 100}
this is not JSON

{"level": "warning", "service": "mail", "ms": 7.5}
{"level": "info", "service": "healthcheck"}
{"level": "info", "service": "shop"}
)";

}  // namespace

TEST_CASE("without any settings, everything is counted") {
    auto r = logstat({}, sample);
    CHECK(r.code == 0);
    CHECK(r.err == "");
    CHECK(r.out ==
          "shop            3     110.0 ms\n"
          "mail            2       4.8 ms\n"
          "healthcheck     1         -\n"
          "1 line skipped\n");
}

TEST_CASE("the command line sets the minimum level") {
    CHECK(logstat({"--min-level", "warning"}, sample).out ==
          "shop            2     110.0 ms\n"
          "mail            1       7.5 ms\n"
          "1 line skipped\n");
    CHECK(logstat({"-m", "Error"}, sample).out == "shop            1     120.0 ms\n1 line skipped\n");
}

TEST_CASE("the configuration file, and the command line wins") {
    ConfigFile config("min_level = \"info\"\nformat = \"text\"\nignore = [\"healthcheck\", \"cron\"]\n");
    CHECK(logstat({"--config", config.name()}, sample).out ==
          "shop            3     110.0 ms\n"
          "mail            1       7.5 ms\n"
          "1 line skipped\n");
    CHECK_MESSAGE(logstat({"-c", config.name(), "-m", "debug"}, sample).out ==
                      "shop            3     110.0 ms\n"
                      "mail            2       4.8 ms\n"
                      "1 line skipped\n",
                  "--min-level debug was given explicitly, so it must win, even though debug is also the default");
}

TEST_CASE("the report as JSON") {
    auto expected = nlohmann::json::parse(R"({"services": [{"name": "shop", "count": 2, "average_ms": 110.0},
                                                            {"name": "mail", "count": 1, "average_ms": 7.5}], "skipped": 1})");
    auto r = logstat({"--format", "json", "-m", "warning"}, sample);
    REQUIRE_MESSAGE(nlohmann::json::accept(r.out), "this is not JSON: " << r.out);
    CHECK(nlohmann::json::parse(r.out) == expected);

    ConfigFile config("format = \"json\"\n");
    r = logstat({"-c", config.name()}, "{\"level\": \"info\", \"service\": \"a\"}\n");
    REQUIRE_MESSAGE(nlohmann::json::accept(r.out), "this is not JSON: " << r.out);
    auto j = nlohmann::json::parse(r.out);
    CHECK(j.at("services").at(0).at("average_ms").is_null());
    CHECK(j.at("skipped") == 0);

    r = logstat({"-f", "json"}, "");
    CHECK_MESSAGE(nlohmann::json::parse(r.out, nullptr, false) == nlohmann::json::parse(R"({"services": [], "skipped": 0})"),
                  "services must be an empty list, not null");
}

TEST_CASE("lines that make no sense are skipped, not fatal") {
    auto r = logstat({}, R"([1, 2]
42
{"service": "a"}
{"level": "info"}
{"level": "loud", "service": "a"}
{"level": 3, "service": "a"}
{"level": "info", "service": null}
{"level": "info", "service": "a", "ms": "fast"}
{"level": "info", "service": "a", "ms": 1, "extra": {"is": "fine"}}
)");
    CHECK(r.code == 0);
    CHECK(r.out == "a               1       1.0 ms\n8 lines skipped\n");
}

TEST_CASE("equal counts are sorted by name") {
    CHECK(logstat({}, R"({"level": "info", "service": "b"}
{"level": "info", "service": "c"}
{"level": "info", "service": "a"}
{"level": "info", "service": "c"})")
              .out ==
          "c               2         -\n"
          "a               1         -\n"
          "b               1         -\n");
    CHECK(logstat({}, "").out == "");
}

TEST_CASE("mistakes on the command line") {
    for (std::vector<std::string> args : {std::vector<std::string>{"--min-level", "loud"}, {"--format", "xml"}, {"--colour"}}) {
        CAPTURE(args[0]);
        auto r = logstat(args, sample);
        CHECK(r.code != 0);
        CHECK(r.out == "");
        CHECK_MESSAGE(r.err.find(args[0]) != std::string::npos, "err should mention the option, but it is: " << r.err);
    }
}

TEST_CASE("a bad configuration file") {
    for (const char* text : {"min_level = \"loud\"\n", "min_level = 3\n", "format = \"xml\"\n", "ignore = \"cron\"\n",
                             "ignore = [1]\n", "min_level = \n"}) {
        CAPTURE(text);
        ConfigFile config(text);
        auto r = logstat({"--config", config.name()}, sample);
        CHECK(r.code == 2);
        CHECK(r.out == "");
        CHECK(r.err != "");
    }
    auto r = logstat({"--config", "/no/such/file.toml"}, sample);
    CHECK(r.code == 2);
    CHECK(r.err != "");
}

TEST_CASE("--help explains the options") {
    auto r = logstat({"--help"}, "");
    CHECK(r.code == 0);
    std::string text = r.out + r.err;
    for (const char* option : {"--config", "--min-level", "--format"}) {
        CAPTURE(option);
        CHECK(text.find(option) != std::string::npos);
    }
}
