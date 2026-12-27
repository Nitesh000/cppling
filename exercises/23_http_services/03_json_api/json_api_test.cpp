#include "json_api.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>
#include <string>
#include <thread>
#include <vector>

#include "running.hpp"

using nlohmann::json;

namespace {
std::string show(const Reply& r) { return std::to_string(r.status) + " " + r.body.dump(-1, ' ', false, json::error_handler_t::replace); }
std::string show(const httplib::Result& r) {
    if (!r) return "no answer: " + httplib::to_string(r.error());
    if (r->get_header_value("Content-Type") != "application/json") return "Content-Type is " + r->get_header_value("Content-Type");
    return std::to_string(r->status) + " " + json::parse(r->body, nullptr, false).dump();
}
const std::string bad_name = "must be a string of 1 to 20 bytes";
const std::string bad_age = "must be a whole number from 0 to 150";
}  // namespace

TEST_CASE("a new user") {
    Users users;
    CHECK(show(users.create_user(R"({"name": "Ada", "age": 36})")) == R"(201 {"age":36,"id":1,"name":"Ada"})");
    CHECK(show(users.create_user(R"({"age": 0, "name": "12345678901234567890"})")) == R"(201 {"age":0,"id":2,"name":"12345678901234567890"})");
    CHECK(users.create_user(R"({"name": "Old", "age": 150})").status == 201);
}

TEST_CASE("gate 1: is it a JSON object?") {
    Users users;
    for (std::string text : {"", "hello", "{\"name\": \"Ada\"", "{'name': 'Ada'}"}) {
        CAPTURE(text);
        CHECK(show(users.create_user(text)) == R"(400 {"error":"invalid JSON"})");
    }
    for (std::string text : {"[]", "42", "null", "\"Ada\""}) {
        CAPTURE(text);
        CHECK(show(users.create_user(text)) == R"(400 {"error":"expected an object"})");
    }
}

TEST_CASE("gate 2: one wrong field") {
    Users users;
    auto with_age = [](const std::string& age) { return R"({"name": "Ada", "age": )" + age + "}"; };
    for (std::string age : {"-1", "151", "36.5", "\"36\"", "null", "true", "4294967332", "18446744073709551615"}) {
        CAPTURE(age);
        CHECK(show(users.create_user(with_age(age))) == "422 " + json{{"errors", {{"age", bad_age}}}}.dump());
    }
    for (std::string name : {"\"\"", "\"123456789012345678901\"", "5", "null", "[\"Ada\"]"}) {
        CAPTURE(name);
        CHECK(show(users.create_user(R"({"age": 1, "name": )" + name + "}")) == "422 " + json{{"errors", {{"name", bad_name}}}}.dump());
    }
}

TEST_CASE("gate 2: all problems are reported together") {
    Users users;
    CHECK(show(users.create_user("{}")) == "422 " + json{{"errors", {{"age", bad_age}, {"name", bad_name}}}}.dump());
    CHECK(show(users.create_user(R"({"nmae": "Ada", "age": 200, "admin": true})")) ==
          "422 " + json{{"errors", {{"age", bad_age}, {"name", bad_name}, {"nmae", "unknown field"}, {"admin", "unknown field"}}}}.dump());
}

TEST_CASE("gate 3: the name is taken") {
    Users users;
    REQUIRE(users.create_user(R"({"name": "Ada", "age": 36})").status == 201);
    CHECK(show(users.create_user(R"({"name": "Ada", "age": 5})")) == R"(409 {"error":"name is taken"})");
    CHECK_MESSAGE(users.create_user(R"({"name": "Bob", "age": 5})").body["id"] == 2, "a refused user must not use up an id");
}

TEST_CASE("over HTTP") {
    Users users;
    Running server([&](httplib::Server& s) { users.add_routes(s); });
    auto c = server.client();
    CHECK(show(c.Post("/users", R"({"name": "Ada", "age": 36})", "application/json")) == R"(201 {"age":36,"id":1,"name":"Ada"})");
    CHECK(show(c.Post("/users", "{", "application/json")) == R"(400 {"error":"invalid JSON"})");
    CHECK(show(c.Get("/users/1")) == R"(200 {"age":36,"id":1,"name":"Ada"})");
    for (std::string id : {"0", "2", "-1", "x", "1x", "99999999999999999999"}) {
        CAPTURE(id);
        CHECK(show(c.Get("/users/" + id)) == R"(404 {"error":"not found"})");
    }
}

TEST_CASE("many threads at once") {
    Users users;
    {
        std::vector<std::jthread> threads;
        for (int t = 0; t < 4; ++t)
            threads.emplace_back([&users, t] {
                for (int i = 0; i < 100; ++i) users.create_user(json{{"name", std::to_string(t) + "-" + std::to_string(i)}, {"age", 1}}.dump());
            });
    }
    CHECK(users.create_user(R"({"name": "last", "age": 1})").body["id"] == 401);
}
