// etag_tests: Nothing new? Then say so
//
// A page is loaded a thousand times, but changes once a week. Sending it each time is a
// waste. HTTP has a neat trick: the server gives each version a label, the *ETag*. The
// client keeps page and label, and the next time it asks: "give me the page, unless it is
// still this version".
//
//     client                                        server
//       | GET /page                                    |
//       |--------------------------------------------->|
//       |<---------- 200, ETag: "v7", the whole page --|
//       |                                              |
//       | GET /page                                    |
//       | If-None-Match: "v7"                          |
//       |--------------------------------------------->|
//       |<---------- 304, ETag: "v7", no body ---------|   take your copy
//
// A mistake here is nasty: users see an old page for days, and it works fine for the
// developer, who has nothing stored yet. Reason enough for good tests.
//
// YOUR TASK: write tests for `conditional_get`. Read its comment first. `cppling` runs your
// tests on the correct code and on versions with planted bugs, and they must catch each one.
// Raw strings save you from escaping quotes:  R"("v7")"  is the text  "v7"  with quotes.
//
// Check it:  ./cppling check etag_tests
// Stuck?     ./cppling hint etag_tests
#include <doctest/doctest.h>

#include <string>

#include "conditional_get.hpp"

TEST_CASE("a client without a copy gets the whole document") {
    Document page{"hello", 7};
    CHECK(conditional_get(page, "").status == 200);
}

// TODO: more tests
