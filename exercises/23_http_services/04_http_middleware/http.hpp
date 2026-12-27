// A tiny model of HTTP, so that this exercise needs no server. You don't edit this file.
#pragma once

#include <functional>
#include <map>
#include <string>

struct Request {
    std::string method = "GET";
    std::string path = "/";
    std::map<std::string, std::string> headers = {};
};

struct Response {
    int status = 200;
    std::string body = {};
    std::map<std::string, std::string> headers = {};
};

using Handler = std::function<Response(const Request&)>;
using Middleware = std::function<Handler(Handler)>;
