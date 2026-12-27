// link_shortener: solution
#pragma once

#include <httplib.h>

#include <algorithm>
#include <charconv>
#include <cstddef>
#include <map>
#include <mutex>
#include <nlohmann/json.hpp>
#include <optional>
#include <random>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

struct Link {
    std::string code;
    std::string url;
    long visits = 0;
};

// The links. No HTTP, no JSON. Every public function takes the lock once and does its whole job
// under it, and returns copies: a reference would let others read without the lock.
class Links {
public:
    // std::nullopt if the code exists. Without a code it makes one.
    std::optional<Link> add(std::string url, std::optional<std::string> code) {
        std::scoped_lock lock(mutex_);
        if (!code) {
            do code = random_code();
            while (links_.contains(*code));
        }
        auto [it, is_new] = links_.try_emplace(*code, Link{*code, std::move(url)});
        if (!is_new) return std::nullopt;
        return it->second;
    }

    std::optional<Link> find(const std::string& code) const {
        std::scoped_lock lock(mutex_);
        auto it = links_.find(code);
        return it == links_.end() ? std::nullopt : std::optional(it->second);
    }

    std::optional<std::string> visit(const std::string& code) {
        std::scoped_lock lock(mutex_);
        auto it = links_.find(code);
        if (it == links_.end()) return std::nullopt;
        ++it->second.visits;
        return it->second.url;
    }

    bool remove(const std::string& code) {
        std::scoped_lock lock(mutex_);
        return links_.erase(code) > 0;
    }

    std::vector<Link> list(const std::string& after, std::size_t limit) const {
        std::scoped_lock lock(mutex_);
        std::vector<Link> page;
        for (auto it = links_.upper_bound(after); it != links_.end() && page.size() < limit; ++it) page.push_back(it->second);
        return page;
    }

private:
    std::string random_code() {
        static constexpr std::string_view letters = "abcdefghijklmnopqrstuvwxyz0123456789";
        std::uniform_int_distribution<std::size_t> pick(0, letters.size() - 1);
        std::string code;
        for (int i = 0; i < 6; ++i) code += letters[pick(random_)];
        return code;
    }

    mutable std::mutex mutex_;
    std::map<std::string, Link> links_;  // sorted by code, which gives us the paging
    std::mt19937_64 random_{std::random_device{}()};
};

class LinkShortener {
public:
    explicit LinkShortener(std::string token) : token_(std::move(token)) {}

    void add_routes(httplib::Server& server) {
        server.set_payload_max_length(10'000);

        // Everything that ends with an error and has no body yet gets one here, also the
        // answers that httplib gives by itself.
        server.set_error_handler([](const httplib::Request&, httplib::Response& response) {
            if (response.body.empty()) error(response, response.status, httplib::status_message(response.status));
        });

        // One wrapper instead of one check per route: nobody can forget it. `httplib::Server` also
        // has set_pre_routing_handler for this.
        auto admin = [this](void (LinkShortener::*handler)(const httplib::Request&, httplib::Response&)) {
            return [this, handler](const httplib::Request& request, httplib::Response& response) {
                if (!allowed(request.get_header_value("Authorization"))) return error(response, 401, "wrong or missing token");
                (this->*handler)(request, response);
            };
        };
        server.Post("/links", admin(&LinkShortener::create));
        server.Get("/links", admin(&LinkShortener::list));
        server.Get("/links/:code", admin(&LinkShortener::show));
        server.Delete("/links/:code", admin(&LinkShortener::remove));

        server.Get("/:code", [this](const httplib::Request& request, httplib::Response& response) {
            auto url = links_.visit(request.path_params.at("code"));
            if (!url) return error(response, 404, "no such link");
            // 302, not 301: a browser remembers 301 forever, and we would count no more visits.
            response.set_redirect(*url, 302);
        });
    }

private:
    using json = nlohmann::json;

    static void send(httplib::Response& response, int status, const json& body) {
        response.status = status;
        response.set_content(body.dump(), "application/json");
    }
    static void error(httplib::Response& response, int status, const std::string& text) { send(response, status, {{"error", text}}); }
    static json to_json(const Link& l) { return {{"code", l.code}, {"url", l.url}, {"visits", l.visits}}; }

    // In constant time, as in signed_tokens.
    bool allowed(const std::string& header) const {
        const std::string expected = "Bearer " + token_;
        if (header.size() != expected.size()) return false;
        int difference = 0;
        for (std::size_t i = 0; i < header.size(); ++i) difference |= header[i] ^ expected[i];
        return difference == 0;
    }

    static bool good_url(const json& j) {
        if (!j.is_string()) return false;
        std::string_view url = j.get_ref<const std::string&>();
        // A list of what is allowed. Forbidding "javascript:" would be a list that is never complete.
        auto scheme = url.starts_with("https://") ? 8u : url.starts_with("http://") ? 7u : 0u;
        if (scheme == 0 || url.size() == scheme) return false;
        return std::ranges::none_of(url, [](unsigned char c) { return c <= ' ' || c == 127; });
    }
    static bool good_code(const json& j) {
        if (!j.is_string()) return false;
        const auto& code = j.get_ref<const std::string&>();
        return !code.empty() && code.size() <= 20 && code != "links" &&
               code.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-") == std::string::npos;
    }

    void create(const httplib::Request& request, httplib::Response& response) {
        json j = json::parse(request.body, nullptr, false);
        if (!j.is_object()) return error(response, 400, "the body must be a JSON object");
        if (!good_url(j.value("url", json()))) return error(response, 422, "url must start with http:// or https:// and contain no spaces");
        std::optional<std::string> code;
        if (j.contains("code")) {
            if (!good_code(j["code"])) return error(response, 422, "code must have 1 to 20 characters from a-z, 0-9 and '-'");
            code = j["code"].get<std::string>();
        }
        auto link = links_.add(j["url"].get<std::string>(), code);
        if (!link) return error(response, 409, "this code exists already");
        response.set_header("Location", "/" + link->code);
        send(response, 201, to_json(*link));
    }

    void list(const httplib::Request& request, httplib::Response& response) {
        std::size_t limit = 20;
        if (request.has_param("limit")) {
            std::string text = request.get_param_value("limit");
            auto [end, problem] = std::from_chars(text.data(), text.data() + text.size(), limit);
            if (problem != std::errc{} || end != text.data() + text.size() || limit < 1 || limit > 100)
                return error(response, 422, "limit must be a number from 1 to 100");
        }
        auto page = links_.list(request.get_param_value("after"), limit + 1);
        json body{{"links", json::array()}, {"next", nullptr}};
        if (page.size() > limit) {
            page.pop_back();
            body["next"] = page.back().code;
        }
        for (auto& l : page) body["links"].push_back(to_json(l));
        send(response, 200, body);
    }

    void show(const httplib::Request& request, httplib::Response& response) {
        auto link = links_.find(request.path_params.at("code"));
        if (!link) return error(response, 404, "no such link");
        send(response, 200, to_json(*link));
    }

    void remove(const httplib::Request& request, httplib::Response& response) {
        if (!links_.remove(request.path_params.at("code"))) return error(response, 404, "no such link");
        response.status = 204;
    }

    std::string token_;
    Links links_;
};

// After a restart all links are gone. The next chapter changes that. The class Links is the only
// part that will have to change.
