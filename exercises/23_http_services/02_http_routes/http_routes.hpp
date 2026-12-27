// http_routes: Your first routes
//
// cpp-httplib is a small library for HTTP servers and clients. A *route* connects a
// method and a path with a function. It gets the request and fills in the response:
//
//     server.Get("/ping", [](const httplib::Request& request, httplib::Response& response) {
//         response.status = 200;                          // 200 is the default
//         response.set_content("pong", "text/plain");     // body and its type
//     });
//     server.Get("/users/:id", ...)     // request.path_params.at("id")
//     server.Post("/users", ...)        // request.body
//
// What stands behind the '?' of an address are parameters: /search?q=cats gives
// request.has_param("q") and request.get_param_value("q").
//
// The first digit of the status says who has to act:  2xx fine, 4xx the client made a
// mistake, 5xx the server did. Two functions of the server catch what the routes don't:
//
//     server.set_error_handler([](const auto& request, auto& response) {...})
//                     // called for every response with a status of 400 or more
//     server.set_exception_handler([](const auto& request, auto& response, std::exception_ptr e) {...})
//                     // called if a route throws
//
// YOUR TASK: write `add_routes`:
//
//     GET /hello?name=Ada     200 "Hello, Ada!". Without a name, or with an empty one: "Hello, world!"
//     GET /square/12          200 "144". Not a whole number from -10000 to 10000: 400
//     POST /reverse           200, the body backwards. An empty body: 400
//     GET /crash              throws a std::runtime_error (given)
//
// All of these answers are text/plain. Every error has the type application/json and
// the body {"error":404} with the right number. When a route throws, answer 500. The
// text of the exception must not reach the client: it could contain secrets.
//
// Check it:  ./cppling check http_routes
// Stuck?     ./cppling hint http_routes
#pragma once

#include <httplib.h>

#include <stdexcept>
#include <string>

inline void add_routes(httplib::Server& server) {
    server.Get("/crash", [](const httplib::Request&, httplib::Response&) {
        throw std::runtime_error("cannot open database with password 1234");
    });
    // TODO
}
