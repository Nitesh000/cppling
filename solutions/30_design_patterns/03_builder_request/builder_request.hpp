// builder_request: solution

#pragma once

#include <algorithm>
#include <cctype>
#include <chrono>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

inline bool same_header(std::string_view a, std::string_view b) {
    // Header names are ASCII, so tolower is enough. The cast matters: tolower
    // with a negative char is undefined behaviour.
    return std::ranges::equal(a, b, [](unsigned char x, unsigned char y) { return std::tolower(x) == std::tolower(y); });
}

class Request {
public:
    class Builder;

    const std::string& method() const { return method_; }
    const std::string& url() const { return url_; }
    const std::string& body() const { return body_; }
    std::chrono::milliseconds timeout() const { return timeout_; }
    const std::vector<std::pair<std::string, std::string>>& headers() const { return headers_; }

    std::optional<std::string> header(std::string_view name) const {
        for (auto& [n, value] : headers_)
            if (same_header(n, name)) return value;
        return std::nullopt;
    }

private:
    Request() = default;  // only the builder makes requests

    std::string method_ = "GET";
    std::string url_;
    std::string body_;
    std::chrono::milliseconds timeout_{30'000};
    std::vector<std::pair<std::string, std::string>> headers_;
};

// The builder keeps an unfinished Request and hands out copies. That avoids
// writing the list of members twice. It may touch the private members, because
// a nested class is a member of the class around it.
class Request::Builder {
public:
    // What is always needed belongs in the constructor: nobody can forget it.
    explicit Builder(std::string url) { request_.url_ = std::move(url); }

    Builder& method(std::string m) {
        request_.method_ = std::move(m);
        return *this;
    }

    Builder& header(std::string name, std::string value) {
        for (auto& [n, v] : request_.headers_) {
            if (same_header(n, name)) {
                v = std::move(value);
                return *this;
            }
        }
        request_.headers_.emplace_back(std::move(name), std::move(value));
        return *this;
    }

    Builder& body(std::string text) {
        request_.body_ = std::move(text);
        return *this;
    }

    Builder& json(std::string text) { return header("Content-Type", "application/json").body(std::move(text)); }

    Builder& timeout(std::chrono::milliseconds t) {
        request_.timeout_ = t;
        return *this;
    }

    // The rules are checked here and not in the steps, because the order of
    // the steps is free: body() may come before method("POST").
    Request build() const {
        std::string problems;
        auto add = [&](const std::string& p) { problems += (problems.empty() ? "" : "; ") + p; };

        const auto& r = request_;
        if (!r.url_.starts_with("http://") && !r.url_.starts_with("https://")) add("url must start with http:// or https://");
        const bool bodyless = r.method_ == "GET" || r.method_ == "HEAD" || r.method_ == "DELETE";
        if (bodyless && !r.body_.empty()) add(r.method_ + " can't have a body");
        if (r.timeout_ <= std::chrono::milliseconds::zero()) add("timeout must be positive");

        // One message with everything saves the caller three rounds of "fix, run".
        if (!problems.empty()) throw std::invalid_argument(problems);
        return r;
    }

private:
    Request request_;
};
