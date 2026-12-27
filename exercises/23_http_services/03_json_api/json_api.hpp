// json_api: JSON in, JSON out
//
// Most services today talk JSON. Input from outside passes three gates, and each has
// its own answer:
//
//     bytes --> [is it JSON?] --> [right fields and values?] --> [possible now?] --> 201
//                   no: 400              no: 422                    no: 409
//
//     201 Created, 400 Bad Request, 422 Unprocessable Content, 409 Conflict
//
// With nlohmann::json, parsing without exceptions looks like this:
//
//     auto j = nlohmann::json::parse(text, nullptr, false);      // no callback, no exceptions
//     if (j.is_discarded()) ...                                  // it wasn't JSON
//     if (j.contains("size") && j["size"].is_number_integer()) ...
//
// A good API reports *all* wrong fields at once. Think of a form on a website that
// shows you only one mistake per attempt!
//
// YOUR TASK: write `create_user`, the function behind POST /users. The body is such as
//
//     {"name": "Ada", "age": 36}
//
// * Not JSON: 400 {"error": "invalid JSON"}. JSON, but no object: 400 {"error": "expected an object"}
// * name: a string of 1 to 20 bytes, otherwise the message "must be a string of 1 to 20 bytes"
// * age: a whole number from 0 to 150, otherwise "must be a whole number from 0 to 150"
// * any other field: "unknown field". (It is often a typing mistake: better say it than ignore it.)
//   All problems together: 422 {"errors": {"age": "must be ...", "nmae": "unknown field"}}
// * The name exists already: 409 {"error": "name is taken"}
// * Otherwise 201 with the new user: {"id": 1, "name": "Ada", "age": 36}. The ids count from 1.
//
// Then write `add_routes`: POST /users calls it. GET /users/:id answers 200 with the user, or
// 404 {"error": "not found"}. All answers are application/json. httplib uses several
// threads, so the class has a mutex.
//
// Check it:  ./cppling check json_api
// Stuck?     ./cppling hint json_api
#pragma once

#include <httplib.h>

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
        // TODO
        (void)body;
        return {};
    }

    // `id` comes from the address, so it may be any text.
    Reply find_user(const std::string& id) const {
        // TODO
        (void)id;
        return {};
    }

    void add_routes(httplib::Server& server) {
        // TODO
        (void)server;
    }

private:
    struct User {
        std::string name;
        int age = 0;
    };
    mutable std::mutex mutex_;
    std::vector<User> users_;  // the user with id 1 is at index 0
};
