// http_routes: solution
#pragma once

#include <httplib.h>

#include <charconv>
#include <exception>
#include <stdexcept>
#include <string>

inline void add_routes(httplib::Server& server) {
    server.Get("/crash", [](const httplib::Request&, httplib::Response&) {
        throw std::runtime_error("cannot open database with password 1234");
    });

    server.Get("/hello", [](const httplib::Request& request, httplib::Response& response) {
        // For a missing parameter this is an empty string: both cases in one.
        std::string name = request.get_param_value("name");
        response.set_content("Hello, " + (name.empty() ? "world" : name) + "!", "text/plain");
    });

    server.Get("/square/:number", [](const httplib::Request& request, httplib::Response& response) {
        const std::string& text = request.path_params.at("number");
        int n = 0;
        auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), n);
        if (error != std::errc{} || end != text.data() + text.size() || n < -10000 || n > 10000) {
            response.status = 400;  // the error handler writes the body
            return;
        }
        response.set_content(std::to_string(n * n), "text/plain");
    });

    server.Post("/reverse", [](const httplib::Request& request, httplib::Response& response) {
        if (request.body.empty()) {
            response.status = 400;
            return;
        }
        response.set_content(std::string(request.body.rbegin(), request.body.rend()), "text/plain");
    });

    // One place for all errors, so that clients can rely on one format.
    server.set_error_handler([](const httplib::Request&, httplib::Response& response) {
        response.set_content("{\"error\":" + std::to_string(response.status) + "}", "application/json");
    });

    // Without this, httplib puts the exception's text into a header. Here a real server
    // writes the text to its log, where only the team can read it.
    server.set_exception_handler([](const httplib::Request&, httplib::Response& response, std::exception_ptr) {
        response.status = 500;
    });
}
