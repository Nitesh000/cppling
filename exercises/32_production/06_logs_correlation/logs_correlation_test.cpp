#include "logs_correlation.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <string>
#include <thread>
#include <vector>

namespace {
struct Out {
    std::vector<std::string> lines;
    Logger log{Level::Info, [this](const std::string& l) { lines.push_back(l); }};
    std::string last() const { return lines.empty() ? "(nothing was written)" : lines.back(); }
};
}  // namespace

TEST_CASE("json_text escapes what JSON doesn't allow") {
    CHECK(json_text("hi") == R"("hi")");
    CHECK(json_text("a\"b\\c") == R"("a\"b\\c")");
    CHECK(json_text("1\n2\r3\t4") == R"("1\n2\r3\t4")");
    CHECK(json_text(std::string("\x01\x1f\0", 3)) == R"("\u0001\u001f\u0000")");
    CHECK_MESSAGE(json_text("gr\xc3\xbc\xc3\x9f") == "\"gr\xc3\xbc\xc3\x9f\"", "UTF-8 text stays as it is");
}

TEST_CASE("one line with level, message and fields") {
    Out o;
    o.log.info("paid", {{"cents", 1200}, {"by", "ada"}, {"new", true}, {"rate", 0.5}});
    CHECK(o.last() == R"({"level":"info","msg":"paid","cents":1200,"by":"ada","new":true,"rate":0.5})");
    o.log.error("oh \"no\"");
    CHECK(o.last() == R"({"level":"error","msg":"oh \"no\""})");
}

TEST_CASE("nobody can forge a second log line") {
    Out o;
    o.log.warn("login failed", {{"user", "eve\n{\"level\":\"info\",\"msg\":\"login ok\"}"}});
    REQUIRE(o.lines.size() == 1);
    CHECK(o.last().find('\n') == std::string::npos);
    CHECK(nlohmann::json::accept(o.last()));
}

TEST_CASE("the context is added while its scope lives") {
    Out o;
    {
        LogContext a("request", std::string("r-17"));
        {
            LogContext b("step", 2L);
            o.log.info("x", {{"n", 1}});
            CHECK(o.last() == R"({"level":"info","msg":"x","request":"r-17","step":2,"n":1})");
        }
        o.log.info("y");
        CHECK(o.last() == R"({"level":"info","msg":"y","request":"r-17"})");
    }
    o.log.info("z");
    CHECK(o.last() == R"({"level":"info","msg":"z"})");
}

TEST_CASE("the inner value wins, and names are never doubled") {
    Out o;
    LogContext a("user", std::string("ada"));
    LogContext b("step", 1L);
    {
        LogContext c("user", std::string("bob"));
        o.log.info("x", {{"step", 9}, {"level", "fake"}, {"msg", "fake"}});
        CHECK(o.last() == R"({"level":"info","msg":"x","user":"bob","step":9})");
    }
    o.log.info("y");
    CHECK_MESSAGE(o.last() == R"({"level":"info","msg":"y","user":"ada","step":1})", "after the inner scope, the old value is back");
}

TEST_CASE("lines below the minimum are not written") {
    Out o;
    o.log.debug("noise");
    CHECK(o.lines.empty());
}

TEST_CASE("each thread has its own context, unless it is handed over") {
    Out o;
    LogContext a("request", std::string("r-1"));
    const Fields fields = LogContext::capture();
    std::thread([&] {
        o.log.info("alone");
        LogContext handed_over(fields);
        o.log.info("together");
        LogContext more("part", 1L);
        o.log.info("more");
    }).join();
    REQUIRE(o.lines.size() == 3);
    CHECK(o.lines[0] == R"({"level":"info","msg":"alone"})");
    CHECK(o.lines[1] == R"({"level":"info","msg":"together","request":"r-1"})");
    CHECK(o.lines[2] == R"({"level":"info","msg":"more","request":"r-1","part":1})");
}

TEST_CASE("many threads share one logger") {
    Out o;
    std::vector<std::thread> threads;
    for (int i = 0; i < 4; ++i)
        threads.emplace_back([&o, i] {
            LogContext c("thread", static_cast<long>(i));
            for (int n = 0; n < 100; ++n) o.log.info("tick", {{"n", n}});
        });
    for (auto& t : threads) t.join();
    REQUIRE(o.lines.size() == 400);
    for (auto& l : o.lines) REQUIRE(nlohmann::json::parse(l).contains("thread"));
}
