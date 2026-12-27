#include "link_shortener.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include "running.hpp"

using nlohmann::json;

namespace {
const std::string page = "https://example.org/a/long/page?x=1";

struct Service {
    LinkShortener links{"s3cret"};
    Running server{[this](httplib::Server& s) { links.add_routes(s); }};
    httplib::Client c = server.client();
    httplib::Headers token{{"Authorization", "Bearer s3cret"}};

    httplib::Result post(const json& j) { return c.Post("/links", token, j.dump(), "application/json"); }
    void add(const std::string& code) { REQUIRE(status(post({{"url", page}, {"code", code}})) == 201); }

    static int status(const httplib::Result& r) { return r ? r->status : -1; }
    static json body(const httplib::Result& r) {
        REQUIRE(static_cast<bool>(r));
        CHECK_MESSAGE(r->get_header_value("Content-Type") == "application/json", "every body is application/json");
        return json::parse(r->body, nullptr, false);
    }
    static void is_error(const httplib::Result& r, int expected) {
        REQUIRE_MESSAGE(static_cast<bool>(r), "no answer");
        CHECK(r->status == expected);
        auto j = body(r);
        CHECK_MESSAGE((j.is_object() && j.contains("error") && j["error"].is_string()), "errors look like {\"error\": \"text\"}, but got: " << r->body);
    }
};
}  // namespace

TEST_CASE("create a link, use it, look at it, delete it") {
    Service s;
    auto created = s.post({{"url", page}, {"code", "docs"}});
    REQUIRE(Service::status(created) == 201);
    CHECK(Service::body(created) == json{{"code", "docs"}, {"url", page}, {"visits", 0}});
    CHECK(created->get_header_value("Location") == "/docs");

    for (int i = 0; i < 3; ++i) {
        auto visit = s.c.Get("/docs");
        REQUIRE(Service::status(visit) == 302);
        CHECK(visit->get_header_value("Location") == page);
    }
    CHECK(Service::body(s.c.Get("/links/docs", s.token)) == json{{"code", "docs"}, {"url", page}, {"visits", 3}});

    auto deleted = s.c.Delete("/links/docs", s.token);
    CHECK(Service::status(deleted) == 204);
    CHECK(deleted->body == "");
    Service::is_error(s.c.Get("/docs"), 404);
    Service::is_error(s.c.Get("/links/docs", s.token), 404);
    Service::is_error(s.c.Delete("/links/docs", s.token), 404);
}

TEST_CASE("without a code, the service makes one") {
    Service s;
    std::set<std::string> codes;
    for (int i = 0; i < 30; ++i) {
        auto r = s.post({{"url", page}});
        REQUIRE(Service::status(r) == 201);
        std::string code = Service::body(r)["code"];
        CAPTURE(code);
        CHECK(code.size() == 6);
        CHECK(code.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-") == std::string::npos);
        codes.insert(code);
        CHECK(Service::status(s.c.Get("/" + code)) == 302);
    }
    CHECK_MESSAGE(codes.size() == 30, "the same code was given out twice");
}

TEST_CASE("everything under /links needs the token") {
    Service s;
    s.add("docs");
    for (std::string wrong : {"", "s3cret", "Bearer ", "Bearer s3cre", "Bearer s3crets", "bearer s3cret"}) {
        CAPTURE(wrong);
        httplib::Headers h{{"Authorization", wrong}};
        Service::is_error(s.c.Get("/links", h), 401);
        Service::is_error(s.c.Get("/links/docs", h), 401);
        Service::is_error(s.c.Delete("/links/docs", h), 401);
        Service::is_error(s.c.Post("/links", h, "not even JSON", "application/json"), 401);
    }
    Service::is_error(s.c.Get("/links"), 401);
    CHECK_MESSAGE(Service::status(s.c.Get("/docs")) == 302, "visiting is free for everybody, and the link must still be there");
}

TEST_CASE("bodies that make no sense") {
    Service s;
    for (std::string text : {"", "{", "[]", "42", "null"}) {
        CAPTURE(text);
        Service::is_error(s.c.Post("/links", s.token, text, "application/json"), 400);
    }
    Service::is_error(s.c.Post("/links", s.token, std::string(10'001, 'x'), "application/json"), 413);
    CHECK_MESSAGE(Service::status(s.post({{"url", "https://example.org/" + std::string(9'000, 'x')}})) == 201, "9 kB are allowed");
}

TEST_CASE("wrong values") {
    Service s;
    for (json url : std::vector<json>{nullptr, 5, "", "example.org", "ftp://example.org", "javascript:alert(1)", "http://", "https://", "https://a b",
                                      "https://a\r\nSet-Cookie: x=1", "https://a\x7f", " https://a"}) {
        CAPTURE(url.dump());
        Service::is_error(s.post({{"url", url}}), 422);
    }
    Service::is_error(s.post({{"code", "abc"}}), 422);
    for (json code : std::vector<json>{nullptr, 5, "", "Docs", "a b", "a/b", "a_b", "123456789012345678901", "links"}) {
        CAPTURE(code.dump());
        Service::is_error(s.post({{"url", page}, {"code", code}}), 422);
    }
    CHECK(Service::status(s.post({{"url", "http://a"}, {"code", "12345678901234567-20"}})) == 201);
}

TEST_CASE("a code can be used once") {
    Service s;
    s.add("docs");
    Service::is_error(s.post({{"url", "https://other.org"}, {"code", "docs"}}), 409);
    CHECK_MESSAGE(s.c.Get("/docs")->get_header_value("Location") == page, "the old link must not change");
}

TEST_CASE("the list, page by page") {
    Service s;
    CHECK(Service::body(s.c.Get("/links", s.token)) == json{{"links", json::array()}, {"next", nullptr}});
    for (std::string code : {"d", "a", "c", "b"}) s.add(code);
    auto codes = [](const json& j) {
        std::string all;
        for (auto& l : j.at("links")) all += l.at("code").get<std::string>();
        return all;
    };
    auto first = Service::body(s.c.Get("/links?limit=2", s.token));
    CHECK(codes(first) == "ab");
    CHECK(first["next"] == "b");
    CHECK(first["links"][0] == json{{"code", "a"}, {"url", page}, {"visits", 0}});
    auto second = Service::body(s.c.Get("/links?limit=2&after=b", s.token));
    CHECK(codes(second) == "cd");
    CHECK_MESSAGE(second["next"] == nullptr, "this was the last page");
    CHECK(codes(Service::body(s.c.Get("/links?after=bb", s.token))) == "cd");
    for (std::string bad : {"0", "101", "-1", "x", "5x", ""}) {
        CAPTURE(bad);
        Service::is_error(s.c.Get("/links?limit=" + bad, s.token), 422);
    }
}

TEST_CASE("addresses that don't exist") {
    Service s;
    Service::is_error(s.c.Get("/nothing"), 404);
    Service::is_error(s.c.Get("/"), 404);
    Service::is_error(s.c.Get("/a/b/c"), 404);
}

TEST_CASE("many clients at once") {
    Service s;
    s.add("hot");
    std::mutex m;
    std::set<std::string> codes;
    {
        std::vector<std::jthread> threads;
        for (int t = 0; t < 4; ++t)
            threads.emplace_back([&] {
                auto c = s.server.client();
                for (int i = 0; i < 25; ++i) {
                    c.Get("/hot");
                    auto r = c.Post("/links", s.token, json{{"url", page}}.dump(), "application/json");
                    if (!r || r->status != 201) continue;
                    std::scoped_lock lock(m);
                    codes.insert(json::parse(r->body, nullptr, false).value("code", ""));
                }
            });
    }
    CHECK_MESSAGE(codes.size() == 100, "100 links should have 100 different codes");
    CHECK_MESSAGE(Service::body(s.c.Get("/links/hot", s.token))["visits"] == 100, "visits got lost");
}
