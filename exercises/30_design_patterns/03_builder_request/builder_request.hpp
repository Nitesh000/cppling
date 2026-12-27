// builder_request: One step at a time
//
// What does this mean?   Request("POST", url, {}, body, 30, true, false, 3)
// Nobody knows without looking it up. A BUILDER collects the settings one by
// one, with names, and creates the finished object at the end:
//
//     auto pizza = Pizza::Builder("large").cheese().topping("olives").build();
//
// Every step returns the builder itself (`return *this;`), so the calls can be
// chained. `build` is the one place that checks everything together. The object
// that comes out is complete, valid, and can't be changed any more.
//
// For few settings that don't depend on each other you don't need a builder: a
// struct with default values and designated initialisers does the job. A builder
// earns its place when the settings have RULES, as they have here.
//
// YOUR TASK: write the builder.
//   - the method is GET unless something else is set
//   - header() with a name that is already there replaces the value. HTTP header
//     names ignore upper and lower case: "accept" and "Accept" are the same.
//     The first spelling stays
//   - json(text) sets the body, and Content-Type to application/json
//   - build() checks the rules below and throws std::invalid_argument. The text
//     has ALL problems, in this order, separated by "; ":
//         url must start with http:// or https://
//         GET can't have a body                    (also for HEAD and DELETE,
//                                                   with that name in front)
//         timeout must be positive
//   - a builder can be used again after build()
//
// Check it:  ./cppling check builder_request
// Stuck?     ./cppling hint builder_request

#pragma once

#include <chrono>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

class Request {
public:
    class Builder;

    const std::string& method() const { return method_; }
    const std::string& url() const { return url_; }
    const std::string& body() const { return body_; }
    std::chrono::milliseconds timeout() const { return timeout_; }
    const std::vector<std::pair<std::string, std::string>>& headers() const { return headers_; }

    // The value of a header, or nothing. Upper and lower case are the same.
    std::optional<std::string> header(std::string_view name) const {
        // TODO
        return {};
    }

private:
    Request() = default;  // only the builder makes requests

    std::string method_ = "GET";
    std::string url_;
    std::string body_;
    std::chrono::milliseconds timeout_{30'000};
    std::vector<std::pair<std::string, std::string>> headers_;
};

class Request::Builder {
public:
    explicit Builder(std::string url) {
        // TODO
    }

    Builder& method(std::string m) {
        // TODO
        return *this;
    }

    Builder& header(std::string name, std::string value) {
        // TODO
        return *this;
    }

    Builder& body(std::string text) {
        // TODO
        return *this;
    }

    Builder& json(std::string text) {
        // TODO
        return *this;
    }

    Builder& timeout(std::chrono::milliseconds t) {
        // TODO
        return *this;
    }

    Request build() const {
        // TODO
        return request_;
    }

private:
    Request request_;
};
