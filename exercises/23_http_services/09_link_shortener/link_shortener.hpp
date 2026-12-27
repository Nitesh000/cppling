// link_shortener: Checkpoint: a link shortener
//
// A complete little service: long addresses in, short ones out. It has everything a real one
// has: routes, JSON, checks of the input, a token for administrators, paging and threads.
//
//     POST   /links          {"url": "https://...", "code": "docs"}     needs the token
//                            201 {"code": "docs", "url": "...", "visits": 0}
//                            and a header "Location: /docs"
//     GET    /links          200 {"links": [...], "next": "docs"}       needs the token
//     GET    /links/docs     200 {"code": ..., "url": ..., "visits": 3} needs the token
//     DELETE /links/docs     204 without a body                        needs the token
//     GET    /docs           302, header "Location: https://...", counts one visit
//
// The rules:
//
//  1. Every body is application/json. Every error is {"error": "some text"}: 400 (not a JSON
//     object), 401 (no or a wrong token), 404, 409 (the code exists), 413 (the body is larger
//     than 10'000 bytes), 422 (a value is wrong).
//  2. The token comes as "Authorization: Bearer <token>". It is checked before anything else
//     under /links, also before the body.
//  3. "url": a string that starts with http:// or https://, has something after it, and contains
//     no space and no control character (codes below 32, and 127). A "\r\n" in a header would let
//     an attacker add headers of their own!
//  4. "code" is optional: 1 to 20 characters from a-z, 0-9 and '-'. "links" is reserved: 422. If it
//     is missing, make one of 6 characters that isn't in use.
//  5. GET /links is sorted by code. "limit" is 1 to 100 with the default 20 (otherwise 422), and
//     "after" is the last code of the page before. "next" is null on the last page.
//  6. All of it is called by several threads at once. No visit may get lost, and no code be given
//     out twice.
//
// YOUR TASK: write it. Separate two things: a class for the links that knows nothing about HTTP,
// and the thin layer of routes. That makes it easier to think about, and to test.
//
// server.set_payload_max_length(...) makes httplib refuse large bodies. And
// `set_error_handler` is a good place for answers that httplib gives by itself (404, 413).
//
// Check it:  ./cppling check link_shortener
// Stuck?     ./cppling hint link_shortener
#pragma once

#include <httplib.h>

#include <mutex>
#include <nlohmann/json.hpp>
#include <string>

class LinkShortener {
public:
    explicit LinkShortener(std::string token) : token_(std::move(token)) {}

    // The object lives longer than the server.
    void add_routes(httplib::Server& server) {
        // TODO
        (void)server;
    }

private:
    std::string token_;
};
