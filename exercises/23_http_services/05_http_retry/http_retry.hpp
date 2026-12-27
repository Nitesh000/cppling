// http_retry: When the other side hiccups
//
// Networks fail for a moment, servers restart. Trying again often helps, so every client
// has a loop for it. A careless loop does harm, though:
//
//   * POST /payments timed out. Did the payment happen? You can't know. Try again, and the
//     customer may pay twice. Safe to repeat are the *idempotent* methods, where twice is
//     the same as once: GET, HEAD, PUT, DELETE, OPTIONS. A POST may be repeated only if it
//     has an "Idempotency-Key" header, by which the server recognises the repetition.
//   * 404 stays 404. Only some answers are worth another try: 429 (too many requests), 502,
//     503 and 504. And no answer at all.
//   * A thousand clients that repeat at once keep a weak server down. So wait, and double
//     the time after each attempt ("exponential backoff"): 100 ms, 200 ms, 400 ms, ...
//   * Without a time limit, one server that never answers makes your program hang.
//
// An httplib client gives a `Result`, which is false if there was no answer:
//
//     httplib::Client client("127.0.0.1", 8080);
//     client.set_read_timeout(std::chrono::seconds(5));       // also connection and write
//     if (auto result = client.Get("/")) use(result->status, result->body);
//
// YOUR TASK: repair both functions.
//
// * `send_with_retry` follows the rules above, and `policy`: at most `attempts` calls in all,
//   waiting `first_delay`, doubled each time, never more than `max_delay`. If the answer has a
//   header "Retry-After" with a number of seconds, wait that long instead (also at most
//   max_delay). It returns the last answer. No waiting after the last attempt.
// * `http_transport` works, but it waits much too long. Connecting, reading and writing may
//   each take `timeout`.
//
// Check it:  ./cppling check http_retry
// Stuck?     ./cppling hint http_retry
#pragma once

#include <httplib.h>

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

inline std::optional<Answer> send_with_retry(const Transport& send, const Call& call, const Policy& policy, const Sleep& sleep) {
    while (true) {
        auto answer = send(call);
        if (answer && answer->status == 200) return answer;
        sleep(policy.first_delay);
    }
}

// Real HTTP for the function above.
inline Transport http_transport(std::string host, int port, Milliseconds timeout) {
    return [=](const Call& call) -> std::optional<Answer> {
        (void)timeout;
        httplib::Client client(host, port);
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
