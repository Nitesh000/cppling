// http_middleware: Onion layers
//
// Checking who is asking, writing logs, catching exceptions: every request needs that,
// and it has nothing to do with the actual work. *Middleware* is a function that takes a
// handler and returns a new handler, wrapped around the old one like a layer of an onion:
//
//     request --> [ recover [ log [ auth [ handler ] ] ] ] --> response
//
//     Handler loud(Handler next) {
//         return [next](const Request& request) {
//             Response response = next(request);     // before and after this line: our layer
//             response.body += "!!!";
//             return response;
//         };
//     }
//
// The code below shows how it looks without layers. Every handler repeats everything, and
// as usual with copies, one of them has already been forgotten in one place.
//
// YOUR TASK: refactor.
//
// * Write the four middlewares and `chain`. The comments say what each one does.
// * `make_app` then has short handlers that contain only their own work, and wraps the whole
//   router in all of the layers. "/health" is the only address that needs no token.
//
// Check it:  ./cppling check http_middleware
// Stuck?     ./cppling hint http_middleware
#pragma once

#include <exception>
#include <functional>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

#include "http.hpp"

using Log = std::function<void(const std::string&)>;

// chain({a, b, c}, h) is a(b(c(h))): the first one sees the request first.
inline Handler chain(const std::vector<Middleware>& layers, Handler handler) {
    // TODO
    (void)layers;
    return handler;
}

// If the handler throws, whatever it is: log "error: <what()>" ("error: unknown" if it isn't a
// std::exception) and answer 500 "internal error".
inline Middleware recover(Log log) {
    // TODO
    (void)log;
    return [](Handler next) { return next; };
}

// Gives each request an id: the header "X-Request-Id" if there is one, otherwise new_id(). The
// handler finds it in the request's headers, the client in the response's.
inline Middleware request_id(std::function<std::string()> new_id) {
    // TODO
    (void)new_id;
    return [](Handler next) { return next; };
}

// Logs "GET /path 200" after the handler has answered.
inline Middleware access_log(Log log) {
    // TODO
    (void)log;
    return [](Handler next) { return next; };
}

// Answers 401 "unauthorized" without calling the handler, unless the header "Authorization" is
// "Bearer <token>" or the path is in `open`.
inline Middleware require_token(std::string token, std::vector<std::string> open) {
    // TODO
    (void)token;
    (void)open;
    return [](Handler next) { return next; };
}

// The order of the layers is up to you, but: every answer has an id, is logged, and nothing
// that throws gets out. Not even if it is the log of a refused request.
inline Handler make_app(std::string token, std::function<std::string()> new_id, Log log) {
    std::map<std::string, Handler> routes;
    routes["/health"] = [=](const Request& request) {
        Response response{200, "ok"};
        auto id = request.headers.find("X-Request-Id");
        response.headers["X-Request-Id"] = id == request.headers.end() ? new_id() : id->second;
        log(request.method + " " + request.path + " 200");
        return response;
    };
    routes["/time"] = [=](const Request& request) {
        auto id = request.headers.find("X-Request-Id");
        std::string the_id = id == request.headers.end() ? new_id() : id->second;
        auto given = request.headers.find("Authorization");
        if (given == request.headers.end() || given->second != "Bearer " + token) {
            log(request.method + " " + request.path + " 401");
            return Response{401, "unauthorized", {{"X-Request-Id", the_id}}};
        }
        log(request.method + " " + request.path + " 200");
        return Response{200, "noon", {{"X-Request-Id", the_id}}};
    };
    routes["/report"] = [=](const Request& request) -> Response {
        auto id = request.headers.find("X-Request-Id");
        std::string the_id = id == request.headers.end() ? new_id() : id->second;
        log(request.method + " " + request.path + " 200");
        throw std::runtime_error("the printer is on fire");
    };
    return [routes](const Request& request) {
        auto it = routes.find(request.path);
        if (it == routes.end()) return Response{404, "not found"};
        return it->second(request);
    };
}
