// http_pagination: A million rows, please
//
// "GET /events" is fine with ten events. With a million, the server needs gigabytes for the
// answer, and the browser gives up. Two ways out:
//
// 1. Pages. The simple way is "page 7, 100 per page". But if something is added or deleted
//    while the user turns the pages, events come twice or are missed. And databases are slow
//    at skipping. Better is a *cursor*: "100 events after number 731".
//
//        GET /events?limit=2            {"events":[...], "next":"731"}
//        GET /events?limit=2&after=731  {"events":[...], "next":null}      <- the end
//
//    How do you know whether there is more? Ask the store for one event more than you need.
//
// 2. Streaming, for an export of everything. The body is sent in *chunks* while it is being
//    made, so only a small part is in memory at any time. In httplib:
//
//        response.set_chunked_content_provider("text/plain",
//            [](std::size_t offset, httplib::DataSink& sink) {
//                sink.write(data, size);     // returns false if the client has gone
//                sink.done();                // nothing more will come
//                return true;                // false: break the connection off
//            });
//
//    The function is called again and again until done(). It runs *after* your route has
//    returned! Whatever it needs to remember between the calls must live in the lambda (with
//    `mutable`) or in a shared_ptr.
//
// YOUR TASK: write `add_routes`.
//
// * GET /events as above, application/json. An event is {"id":731,"text":"..."}. `limit` is 1
//   to 100, the default is 20, larger numbers count as 100. `after` is a number of 0 or more,
//   the default is 0. Anything else: 400 with {"error":"..."} (choose the text).
// * GET /export: every event as one line of JSON (application/x-ndjson), read from the store in
//   pieces of 100 at most.
//
// Check it:  ./cppling check http_pagination
// Stuck?     ./cppling hint http_pagination
#pragma once

#include <httplib.h>

#include <nlohmann/json.hpp>
#include <string>

#include "event_store.hpp"

// The store lives longer than the server.
inline void add_routes(httplib::Server& server, const EventStore& store) {
    // TODO
    (void)server;
    (void)store;
}
