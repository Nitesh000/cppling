#include "http_middleware.hpp"

#include <doctest/doctest.h>

#include <stdexcept>
#include <string>
#include <vector>

namespace {
Middleware tag(const std::string& name) {
    return [name](Handler next) -> Handler {
        return [name, next](const Request& r) {
            auto response = next(r);
            response.body = name + "(" + response.body + ")";
            return response;
        };
    };
}
struct Lines {
    std::vector<std::string> all;
    Log log() {
        return [this](const std::string& s) { all.push_back(s); };
    }
};
Response call(const Handler& h, const Request& r) {
    try {
        return h(r);
    } catch (...) {
        return {0, "an exception got out"};
    }
}
Request get(std::string path, std::map<std::string, std::string> headers = {}) { return {"GET", std::move(path), std::move(headers)}; }
const Handler hello = [](const Request&) { return Response{200, "hello"}; };
}  // namespace

TEST_CASE("chain: the first layer is the outermost") {
    CHECK(call(chain({tag("a"), tag("b"), tag("c")}, hello), get("/")).body == "a(b(c(hello)))");
    CHECK(call(chain({}, hello), get("/")).body == "hello");
}

TEST_CASE("recover turns exceptions into 500") {
    Lines lines;
    Handler bad = [](const Request&) -> Response { throw std::runtime_error("secret"); };
    Handler worse = [](const Request&) -> Response { throw 42; };
    auto r = call(recover(lines.log())(bad), get("/"));
    CHECK(r.status == 500);
    CHECK(r.body == "internal error");
    CHECK(call(recover(lines.log())(worse), get("/")).status == 500);
    CHECK(call(recover(lines.log())(hello), get("/")).body == "hello");
    CHECK(lines.all == std::vector<std::string>{"error: secret", "error: unknown"});
}

TEST_CASE("request_id") {
    int made = 0;
    auto layer = request_id([&] { return "new" + std::to_string(++made); });
    Handler show = [](const Request& r) {
        auto it = r.headers.find("X-Request-Id");
        return Response{200, it == r.headers.end() ? "(none)" : it->second};
    };
    auto fresh = call(layer(show), get("/"));
    CHECK_MESSAGE(fresh.body == "new1", "the handler should find the id in the headers of its request");
    CHECK(fresh.headers["X-Request-Id"] == "new1");
    auto given = call(layer(show), get("/", {{"X-Request-Id", "abc"}}));
    CHECK(given.body == "abc");
    CHECK(given.headers["X-Request-Id"] == "abc");
    CHECK_MESSAGE(made == 1, "no new id is needed when the client sent one");
}

TEST_CASE("access_log writes the status that was really sent") {
    Lines lines;
    Handler missing = [](const Request&) { return Response{404, "?"}; };
    call(access_log(lines.log())(hello), get("/a"));
    call(access_log(lines.log())(missing), {"POST", "/b"});
    CHECK(lines.all == std::vector<std::string>{"GET /a 200", "POST /b 404"});
}

TEST_CASE("require_token") {
    int calls = 0;
    Handler counting = [&](const Request&) { return Response{200, std::to_string(++calls)}; };
    auto h = require_token("s3cret", {"/open"})(counting);
    CHECK(call(h, get("/")).status == 401);
    CHECK(call(h, get("/")).body == "unauthorized");
    for (std::string wrong : {"", "s3cret", "Bearer", "Bearer ", "Bearer s3cre", "Bearer s3cret2", "Basic s3cret"}) {
        CAPTURE(wrong);
        CHECK(call(h, get("/", {{"Authorization", wrong}})).status == 401);
    }
    CHECK_MESSAGE(calls == 0, "the handler must not run for a refused request");
    CHECK(call(h, get("/", {{"Authorization", "Bearer s3cret"}})).status == 200);
    CHECK(call(h, get("/open")).status == 200);
    CHECK_MESSAGE(call(h, get("/open/../secret")).status == 401, "only exactly this path is open");
}

TEST_CASE("the app: every answer has an id and a line in the log") {
    Lines lines;
    int n = 0;
    auto app = make_app("t", [&] { return "id" + std::to_string(++n); }, lines.log());
    const std::map<std::string, std::string> token{{"Authorization", "Bearer t"}};
    struct Case {
        std::string path;
        bool with_token;
        int status;
        std::string body;
    };
    for (const auto& c : std::vector<Case>{{"/health", false, 200, "ok"},
                                           {"/time", true, 200, "noon"},
                                           {"/time", false, 401, "unauthorized"},
                                           {"/report", true, 500, "internal error"},
                                           {"/report", false, 401, "unauthorized"},
                                           {"/nothing", true, 404, "not found"},
                                           {"/nothing", false, 401, "unauthorized"}}) {
        CAPTURE(c.path);
        CAPTURE(c.with_token);
        lines.all.clear();
        auto r = call(app, get(c.path, c.with_token ? token : std::map<std::string, std::string>{}));
        CHECK(r.status == c.status);
        CHECK(r.body == c.body);
        CHECK_MESSAGE(r.headers["X-Request-Id"] == "id" + std::to_string(n), "the response has no id, or a wrong one");
        std::string expected = "GET " + c.path + " " + std::to_string(c.status);
        int found = 0;
        for (auto& l : lines.all) found += l == expected;
        CHECK_MESSAGE(found == 1, "expected exactly one line \"" << expected << "\" in the log, found " << found);
    }
}

TEST_CASE("the app survives a log that throws") {
    bool full = false;
    auto app = make_app("t", [] { return "id"; }, [&](const std::string&) {
        if (full) throw std::runtime_error("disk full");
    });
    CHECK(call(app, get("/health")).status == 200);
    full = true;
    CHECK_MESSAGE(call(app, get("/health")).status == 500, "an exception from the log came out of the app, or got lost");
}
