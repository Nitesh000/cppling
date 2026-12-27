// http_retry: solution
#pragma once

#include <httplib.h>

#include <algorithm>
#include <charconv>
#include <chrono>
#include <functional>
#include <map>
#include <optional>
#include <string>

struct Call {
    std::string method = "GET";
    std::string path = "/";
    std::map<std::string, std::string> headers = {};
    std::string body = {};
};

struct Answer {
    int status = 0;
    std::string body = {};
    std::map<std::string, std::string> headers = {};
};

using Milliseconds = std::chrono::milliseconds;
using Transport = std::function<std::optional<Answer>(const Call&)>;  // std::nullopt: no answer
using Sleep = std::function<void(Milliseconds)>;

struct Policy {
    int attempts = 4;
    Milliseconds first_delay{100};
    Milliseconds max_delay{2000};
};

inline bool may_repeat(const Call& call) {
    if (call.headers.contains("Idempotency-Key")) return true;
    for (const char* method : {"GET", "HEAD", "PUT", "DELETE", "OPTIONS"})
        if (call.method == method) return true;
    return false;
}

inline bool worth_repeating(const std::optional<Answer>& answer) {
    if (!answer) return true;
    // 500 isn't in the list: it is usually a bug, and the bug will still be there.
    int s = answer->status;
    return s == 429 || s == 502 || s == 503 || s == 504;
}

// The wish of the server, already limited to `most`.
inline std::optional<Milliseconds> retry_after(const std::optional<Answer>& answer, Milliseconds most) {
    if (!answer) return std::nullopt;
    auto it = answer->headers.find("Retry-After");
    if (it == answer->headers.end()) return std::nullopt;
    const std::string& text = it->second;
    long seconds = 0;
    auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), seconds);
    // The header may also contain a date. Then we fall back to our own plan.
    if (error != std::errc{} || end != text.data() + text.size() || seconds < 0) return std::nullopt;
    // Compare in seconds: seconds * 1000 could overflow, the number comes from outside.
    if (seconds >= most.count() / 1000 + 1) return most;
    return std::min<Milliseconds>(std::chrono::seconds(seconds), most);
}

inline std::optional<Answer> send_with_retry(const Transport& send, const Call& call, const Policy& policy, const Sleep& sleep) {
    // `sleep` comes from outside, so the tests need no real time.
    Milliseconds delay = std::min(policy.first_delay, policy.max_delay);
    for (int attempt = 1;; ++attempt) {
        auto answer = send(call);
        if (!worth_repeating(answer) || !may_repeat(call) || attempt >= policy.attempts) return answer;
        sleep(retry_after(answer, policy.max_delay).value_or(delay));
        // Limit in every step: then the number can never grow until it overflows.
        delay = std::min(delay * 2, policy.max_delay);
    }
    // In production, add "jitter": sleep a random part of the delay, so that a thousand
    // clients don't all come back in the same millisecond.
}

// Real HTTP for the function above.
inline Transport http_transport(std::string host, int port, Milliseconds timeout) {
    return [=](const Call& call) -> std::optional<Answer> {
        httplib::Client client(host, port);
        // The defaults of httplib are 300 s for connecting and 5 s for reading. Hardly any
        // library has defaults that fit your service: always set them.
        client.set_connection_timeout(timeout);
        client.set_read_timeout(timeout);
        client.set_write_timeout(timeout);
        httplib::Request request;
        request.method = call.method;
        request.path = call.path;
        request.body = call.body;
        for (auto& [name, value] : call.headers) request.set_header(name, value);
        auto result = client.send(request);
        if (!result) return std::nullopt;
        Answer answer{result->status, result->body};
        for (auto& [name, value] : result->headers) answer.headers[name] = value;
        return answer;
    };
}
