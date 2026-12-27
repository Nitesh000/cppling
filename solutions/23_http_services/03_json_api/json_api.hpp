// json_api: solution
#pragma once

#include <httplib.h>

#include <algorithm>
#include <charconv>
#include <cstddef>
#include <mutex>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

struct Reply {
    int status = 500;
    nlohmann::json body;
};

class Users {
public:
    Reply create_user(const std::string& body) {
        using nlohmann::json;
        // Broken input is normal for a server, so no exceptions here.
        json j = json::parse(body, nullptr, false);
        if (j.is_discarded()) return error(400, "invalid JSON");
        if (!j.is_object()) return error(400, "expected an object");

        json errors = json::object();
        for (auto& [key, value] : j.items())
            if (key != "name" && key != "age") errors[key] = "unknown field";
        // value(): a missing field becomes null, and null is neither string nor number.
        const json name = j.value("name", json());
        if (!name.is_string() || name.get_ref<const std::string&>().empty() || name.get_ref<const std::string&>().size() > 20)
            errors["name"] = "must be a string of 1 to 20 bytes";
        // Compare as JSON, before any conversion: get<int>() would silently cut
        // 4294967332 down to 36.
        const json age = j.value("age", json());
        if (!age.is_number_integer() || age < 0 || age > 150) errors["age"] = "must be a whole number from 0 to 150";
        if (!errors.empty()) return {422, {{"errors", errors}}};

        // Everything above works on local data. The lock covers only the shared part, and
        // checking and adding happen under one lock: otherwise two threads could both
        // find the name free.
        std::scoped_lock lock(mutex_);
        if (std::ranges::contains(users_, name.get<std::string>(), &User::name)) return error(409, "name is taken");
        users_.push_back({name.get<std::string>(), age.get<int>()});
        return {201, to_json(users_.size())};
    }

    Reply find_user(const std::string& id) const {
        std::size_t n = 0;
        auto [end, problem] = std::from_chars(id.data(), id.data() + id.size(), n);
        std::scoped_lock lock(mutex_);
        if (problem != std::errc{} || end != id.data() + id.size() || n < 1 || n > users_.size()) return error(404, "not found");
        return {200, to_json(n)};
    }

    // Only a thin layer knows about HTTP. The functions above can be tested without
    // a server, and reused behind another one.
    void add_routes(httplib::Server& server) {
        auto send = [](httplib::Response& response, const Reply& reply) {
            response.status = reply.status;
            response.set_content(reply.body.dump(), "application/json");
        };
        server.Post("/users", [this, send](const httplib::Request& request, httplib::Response& response) {
            send(response, create_user(request.body));
        });
        server.Get("/users/:id", [this, send](const httplib::Request& request, httplib::Response& response) {
            send(response, find_user(request.path_params.at("id")));
        });
    }

private:
    struct User {
        std::string name;
        int age = 0;
    };
    static Reply error(int status, const char* text) { return {status, {{"error", text}}}; }

    // Call it with the lock held.
    nlohmann::json to_json(std::size_t id) const {
        const User& u = users_[id - 1];
        return {{"id", id}, {"name", u.name}, {"age", u.age}};
    }

    mutable std::mutex mutex_;
    std::vector<User> users_;  // the user with id 1 is at index 0
};
