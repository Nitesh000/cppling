// etag_tests: solution
#include <doctest/doctest.h>

#include <string>

#include "conditional_get.hpp"

// Check the whole reply each time, not only the status: half of the bugs are in the rest.
TEST_CASE("a client without a copy gets the whole document") {
    Document page{"hello", 7};
    auto r = conditional_get(page, "");
    CHECK(r.status == 200);
    CHECK(r.body == "hello");
    CHECK(r.etag == R"("v7")");
}

// A table makes it cheap to add one more case, and the names show up when one fails.
TEST_CASE("the client has this version already") {
    Document page{"hello", 7};
    for (std::string header : {R"("v7")", R"("v5", "v7")", R"("v7", "v5")", R"("v5","v7","v9")", R"(W/"v7")", R"("v5", W/"v7")", R"("v5" , "v7" )", "*"}) {
        CAPTURE(header);
        auto r = conditional_get(page, header);
        CHECK(r.status == 304);
        CHECK(r.body == "");
        CHECK(r.etag == R"("v7")");
    }
}

// The dangerous direction: a wrong 304 leaves the user with an old page.
TEST_CASE("the client has another version, or something strange") {
    Document page{"hello", 7};
    for (std::string header : {R"("v6")", R"("v8")", R"("v5", "v6")", R"("v77")", R"("v")", R"(v7)", R"(W/"v6")", "**", R"("*")", ","}) {
        CAPTURE(header);
        auto r = conditional_get(page, header);
        CHECK(r.status == 200);
        CHECK(r.body == "hello");
        CHECK(r.etag == R"("v7")");
    }
}

TEST_CASE("a new version has a new label") {
    CHECK(conditional_get({"hello", 7}, "").etag != conditional_get({"hello", 8}, "").etag);
}
