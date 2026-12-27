#include "use_after_move.hpp"

#include <doctest/doctest.h>

#include <string>
#include <utility>
#include <vector>

namespace {
const std::string long_text = "a text that is long enough to live on the heap, so that moving it really takes it away";

struct Inbox {
    std::vector<Mail> mails;
    int failures = 0;  // so many deliveries fail first

    Server server() {
        return [this](Mail m) {
            if (failures > 0) {
                --failures;
                return false;
            }
            mails.push_back(std::move(m));
            return true;
        };
    }
};
}  // namespace

TEST_CASE("a mail arrives as it was written") {
    Inbox in;
    Outbox out(in.server());
    out.add({"ada@example.com", long_text});
    CHECK(out.waiting() == 1);
    CHECK(out.send() == 1);
    CHECK(out.waiting() == 0);
    REQUIRE(in.mails.size() == 1);
    CHECK(in.mails[0].to == "ada@example.com");
    CHECK(in.mails[0].body == long_text);
}

TEST_CASE("the log names the recipient") {
    Inbox in;
    Outbox out(in.server());
    out.add({"somebody.with.a.long.address@example.com", "hi"});
    out.add({"bob@example.com", "hi"});
    REQUIRE(out.log().size() == 2);
    CHECK(out.log()[0] == "queued: somebody.with.a.long.address@example.com");
    CHECK(out.log()[1] == "queued: bob@example.com");
}

TEST_CASE("every recipient gets the whole body") {
    Inbox in;
    Outbox out(in.server());
    out.add_for_all({"a", "b", "c"}, long_text);
    CHECK(out.send() == 3);
    REQUIRE(in.mails.size() == 3);
    for (const auto& m : in.mails) {
        CAPTURE(m.to);
        CHECK(m.body == long_text);
    }
}

TEST_CASE("nobody to write to is fine") {
    Inbox in;
    Outbox out(in.server());
    out.add_for_all({}, long_text);
    CHECK(out.waiting() == 0);
    CHECK(out.send() == 0);
}

TEST_CASE("a mail that failed is complete at the next try") {
    Inbox in;
    in.failures = 2;
    Outbox out(in.server());
    out.add({"first@example.com", long_text});
    out.add({"second@example.com", "short"});
    out.add({"third@example.com", "third"});
    CHECK(out.send() == 1);
    CHECK(out.waiting() == 2);
    CHECK(out.send() == 2);
    REQUIRE(in.mails.size() == 3);
    CHECK_MESSAGE(in.mails[1].to == "first@example.com", "the failed mail lost its address");
    CHECK_MESSAGE(in.mails[1].body == long_text, "the failed mail lost its text");
    CHECK(in.mails[2].to == "second@example.com");
    CHECK(in.mails[2].body == "short");
}
