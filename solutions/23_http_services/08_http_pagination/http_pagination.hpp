// http_pagination: solution
#pragma once

#include <httplib.h>

#include <algorithm>
#include <charconv>
#include <cstddef>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>

#include "event_store.hpp"

// A parameter of the address as a number: `fallback` if it is missing, std::nullopt if it is
// nonsense or too small.
inline std::optional<long> number_param(const httplib::Request& request, const char* name, long fallback, long smallest) {
    if (!request.has_param(name)) return fallback;
    std::string text = request.get_param_value(name);
    long n = 0;
    auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), n);
    if (error != std::errc{} || end != text.data() + text.size() || n < smallest) return std::nullopt;
    return n;
}

inline nlohmann::json to_json(const Event& e) { return {{"id", e.id}, {"text", e.text}}; }

inline void add_routes(httplib::Server& server, const EventStore& store) {
    server.Get("/events", [&store](const httplib::Request& request, httplib::Response& response) {
        auto limit = number_param(request, "limit", 20, 1);
        auto after = number_param(request, "after", 0, 0);
        if (!limit || !after) {
            response.status = 400;
            response.set_content(R"({"error":"limit must be a number from 1, after a number from 0"})", "application/json");
            return;
        }
        // Never let the client decide how much work one request makes.
        auto size = static_cast<std::size_t>(std::min(*limit, 100L));
        // One more than needed: if we get it, there is a next page. The alternative, a
        // separate COUNT, costs a second query and is wrong a moment later.
        auto events = store.read(*after, size + 1);
        nlohmann::json page{{"events", nlohmann::json::array()}, {"next", nullptr}};
        for (std::size_t i = 0; i < std::min(events.size(), size); ++i) page["events"].push_back(to_json(events[i]));
        // The cursor is a string, so that clients don't calculate with it. Then we can put
        // something else into it later. Many APIs even encode it to make that clear.
        if (events.size() > size) page["next"] = std::to_string(events[size - 1].id);
        response.set_content(page.dump(), "application/json");
    });

    server.Get("/export", [&store](const httplib::Request&, httplib::Response& response) {
        // `after` belongs to the lambda, so each request has its own. A reference to a local
        // variable would dangle: this function has returned when the lambda runs.
        response.set_chunked_content_provider("application/x-ndjson", [&store, after = 0L](std::size_t, httplib::DataSink& sink) mutable {
            auto events = store.read(after, 100);
            if (events.empty()) {
                sink.done();
                return true;
            }
            std::string lines;
            for (auto& e : events) lines += to_json(e).dump() + "\n";
            after = events.back().id;
            // One JSON document per line: the client can also work with it piece by piece. If the
            // client has gone, write returns false, and we stop working for nobody.
            return sink.write(lines.data(), lines.size());
        });
    });
}
