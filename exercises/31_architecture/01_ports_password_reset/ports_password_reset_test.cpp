#include "ports_password_reset.hpp"

#include <doctest/doctest.h>

#include <chrono>
#include <string>
#include <vector>

using namespace std::chrono_literals;

namespace {

struct Outbox : Mailer {
    std::vector<std::string> mails;
    void send(const std::string& to, const std::string& text) override { mails.push_back(to + ": " + text); }
};
struct FakeClock : Clock {
    Seconds t = 1000s;
    Seconds now() const override { return t; }
};
struct Counter : TokenSource {
    int n = 0;
    std::string next() override { return "t" + std::to_string(++n); }
};

struct World {
    MemoryUsers users;
    Outbox mail;
    FakeClock clock;
    Counter tokens;
    ResetService service{users, mail, clock, tokens};

    World() {
        users.save({"ada@x.org", "old password"});
        users.save({"bob@x.org", "bobs password"});
    }
    std::string password(const std::string& email) {
        auto u = users.find(email);
        return u ? u->password : "(no such user)";
    }
};

}  // namespace

TEST_CASE("MemoryUsers finds what was saved") {
    MemoryUsers u;
    CHECK_FALSE(u.find("ada").has_value());
    u.save({"ada", "1"});
    u.save({"ada", "2"});
    u.save({"bob", "3"});
    REQUIRE(u.find("ada").has_value());
    CHECK(u.find("ada")->password == "2");
    CHECK(u.find("bob")->password == "3");
}

TEST_CASE("the normal way: ask, get a mail, set a new password") {
    World w;
    w.service.request("ada@x.org");
    REQUIRE(w.mail.mails.size() == 1);
    CHECK(w.mail.mails[0] == "ada@x.org: Your code: t1");
    CHECK(w.service.redeem("t1", "a new password") == ResetResult::Ok);
    CHECK(w.password("ada@x.org") == "a new password");
    CHECK(w.password("bob@x.org") == "bobs password");
}

TEST_CASE("nobody gets a mail for an unknown address") {
    World w;
    w.service.request("eve@x.org");
    CHECK(w.mail.mails.empty());
    CHECK(w.password("eve@x.org") == "(no such user)");
}

TEST_CASE("a code works only once") {
    World w;
    w.service.request("ada@x.org");
    CHECK(w.service.redeem("t1", "first password") == ResetResult::Ok);
    CHECK(w.service.redeem("t1", "second password") == ResetResult::InvalidCode);
    CHECK(w.password("ada@x.org") == "first password");
}

TEST_CASE("an invented code doesn't work") {
    World w;
    CHECK(w.service.redeem("t1", "some password") == ResetResult::InvalidCode);
    CHECK(w.service.redeem("", "some password") == ResetResult::InvalidCode);
    CHECK_MESSAGE(w.service.redeem("nope", "short") == ResetResult::InvalidCode, "without a valid code, the password doesn't matter");
}

TEST_CASE("a code expires after 15 minutes") {
    World w;
    w.service.request("ada@x.org");
    w.service.request("bob@x.org");
    w.clock.t += 14min + 59s;
    CHECK(w.service.redeem("t1", "just in time") == ResetResult::Ok);
    w.clock.t += 1s;
    CHECK(w.service.redeem("t2", "one second late") == ResetResult::InvalidCode);
    CHECK(w.password("bob@x.org") == "bobs password");
}

TEST_CASE("a new code replaces the older one of the same user only") {
    World w;
    w.service.request("ada@x.org");
    w.service.request("bob@x.org");
    w.service.request("ada@x.org");
    CHECK(w.service.redeem("t1", "with the old code") == ResetResult::InvalidCode);
    CHECK(w.service.redeem("t2", "bobs new password") == ResetResult::Ok);
    CHECK(w.service.redeem("t3", "adas new password") == ResetResult::Ok);
    CHECK(w.password("ada@x.org") == "adas new password");
}

TEST_CASE("a weak password doesn't use up the code") {
    World w;
    w.service.request("ada@x.org");
    CHECK(w.service.redeem("t1", "1234567") == ResetResult::WeakPassword);
    CHECK(w.password("ada@x.org") == "old password");
    CHECK(w.service.redeem("t1", "12345678") == ResetResult::Ok);
}
