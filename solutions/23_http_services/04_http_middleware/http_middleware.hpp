// http_middleware: solution
#pragma once

#include <algorithm>
#include <exception>
#include <functional>
#include <map>
#include <ranges>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "http.hpp"

using Log = std::function<void(const std::string&)>;

// chain({a, b, c}, h) is a(b(c(h))). The innermost layer goes on first, so we walk
// through the list backwards.
inline Handler chain(const std::vector<Middleware>& layers, Handler handler) {
    for (const auto& layer : layers | std::views::reverse) handler = layer(std::move(handler));
    return handler;
}

inline Middleware recover(Log log) {
    // Two lambdas: the outer one is the middleware, the inner one the new handler. They
    // capture copies, because both live much longer than this function call.
    return [log](Handler next) -> Handler {
        return [log, next](const Request& request) -> Response {
            std::string what = "unknown";
            try {
                return next(request);
            } catch (const std::exception& e) {
                what = e.what();
            } catch (...) {
            }
            try {
                log("error: " + what);
            } catch (...) {
                // Perhaps the log itself is the problem. This layer is the last one, so
                // nothing may get out of it.
            }
            return {500, "internal error"};
        };
    };
}

inline Middleware request_id(std::function<std::string()> new_id) {
    return [new_id](Handler next) -> Handler {
        return [new_id, next](const Request& request) {
            // Our own copy of the request, with the header added.
            Request copy = request;
            auto it = copy.headers.find("X-Request-Id");
            if (it == copy.headers.end()) it = copy.headers.emplace("X-Request-Id", new_id()).first;
            Response response = next(copy);
            response.headers["X-Request-Id"] = it->second;
            return response;
        };
    };
}

inline Middleware access_log(Log log) {
    return [log](Handler next) -> Handler {
        return [log, next](const Request& request) {
            Response response = next(request);
            log(request.method + " " + request.path + " " + std::to_string(response.status));
            return response;
        };
    };
}

inline Middleware require_token(std::string token, std::vector<std::string> open) {
    return [expected = "Bearer " + token, open](Handler next) -> Handler {
        return [expected, open, next](const Request& request) -> Response {
            auto it = request.headers.find("Authorization");
            bool allowed = it != request.headers.end() && it->second == expected;
            // Closed by default: a new route is protected unless somebody opens it.
            // (Comparing secrets with == has a weakness. See signed_tokens, soon.)
            if (!allowed && std::ranges::find(open, request.path) == open.end()) return {401, "unauthorized"};
            return next(request);
        };
    };
}

inline Handler make_app(std::string token, std::function<std::string()> new_id, Log log) {
    // Each handler shows only what is special about it.
    std::map<std::string, Handler> routes;
    routes["/health"] = [](const Request&) { return Response{200, "ok"}; };
    routes["/time"] = [](const Request&) { return Response{200, "noon"}; };
    routes["/report"] = [](const Request&) -> Response { throw std::runtime_error("the printer is on fire"); };

    Handler router = [routes](const Request& request) {
        auto it = routes.find(request.path);
        if (it == routes.end()) return Response{404, "not found"};
        return it->second(request);
    };
    // recover appears twice. The inner one turns the exception of a handler into a 500 that
    // still passes the log on its way out. The outer one catches failures of our own layers.
    return chain({request_id(new_id), recover(log), access_log(log), recover(log), require_token(token, {"/health"})}, router);
}
