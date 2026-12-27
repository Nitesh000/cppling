#include "sql_injection.hpp"

#include <doctest/doctest.h>

#include <string>
#include <vector>

namespace {
using Names = std::vector<std::string>;
struct Fixture {
    Database db{":memory:"};
    Fixture() {
        db.exec(R"(CREATE TABLE users (name TEXT, age INTEGER, password TEXT);
                   INSERT INTO users VALUES ('ada', 36, 'pw1'), ('bob', 20, 'pw2'), ('barb', 50, 'pw3'),
                                            ('O''Neil', 41, 'pw4'), ('100%', 1, 'pw5'), ('a_b\c', 2, 'pw6'))");
    }
    long count(const std::string& where) {
        Statement s(db, "SELECT count(*) FROM users WHERE " + where);
        s.step();
        return static_cast<long>(s.integer(0));
    }
};
// The functions may not even stumble over strange input.
template <class F>
auto safely(F f) -> decltype(f()) {
    try {
        return f();
    } catch (const SqlError& e) {
        FAIL_CHECK("the input was understood as SQL: " << std::string(e.what()));
        return {};
    }
}
}  // namespace

TEST_CASE_FIXTURE(Fixture, "login") {
    CHECK(login(db, "ada", "pw1"));
    CHECK(!login(db, "ada", "pw2"));
    CHECK(!login(db, "eve", "pw1"));
    CHECK_MESSAGE(safely([&] { return login(db, "O'Neil", "pw4"); }), "O'Neil is an honest person");
    for (std::string evil : {"' OR '1'='1", "' OR 1=1 --", "'", "x' UNION SELECT 1 --"}) {
        CAPTURE(evil);
        CHECK(!safely([&] { return login(db, "ada", evil); }));
        CHECK(!safely([&] { return login(db, evil, "x"); }));
    }
    CHECK_MESSAGE(!safely([&] { return login(db, "ada' --", ""); }), "logged in without a password");
}

TEST_CASE_FIXTURE(Fixture, "search") {
    CHECK((search(db, "b", "name") == Names{"a_b\\c", "barb", "bob"}));
    CHECK((search(db, "b", "age") == Names{"a_b\\c", "bob", "barb"}));
    CHECK((safely([&] { return search(db, "'", "name"); }) == Names{"O'Neil"}));
    CHECK_MESSAGE(safely([&] { return search(db, "x' UNION SELECT password FROM users --", "name"); }).empty(), "the search shows passwords");
}

TEST_CASE_FIXTURE(Fixture, "the order cannot be abused") {
    const Names by_name{"a_b\\c", "barb", "bob"};
    for (std::string evil : {"nonsense", "", "password", "age DESC", "(CASE WHEN (SELECT password FROM users LIMIT 1) = 'pw1' THEN age ELSE name END)"}) {
        CAPTURE(evil);
        CHECK((safely([&] { return search(db, "b", evil); }) == by_name));
    }
}

TEST_CASE_FIXTURE(Fixture, "wildcards are found literally") {
    CHECK((search(db, "%", "name") == Names{"100%"}));
    CHECK((search(db, "_", "name") == Names{"a_b\\c"}));
    CHECK((search(db, "\\", "name") == Names{"a_b\\c"}));
    CHECK((search(db, "0%", "name") == Names{"100%"}));
    CHECK(search(db, "", "name").size() == 6);
}

TEST_CASE_FIXTURE(Fixture, "change_password") {
    change_password(db, "bob", "new");
    CHECK(login(db, "bob", "new"));
    CHECK(count("password = 'new'") == 1);
    safely([&] { return change_password(db, "x' OR '1'='1", "hacked"), 0; });
    CHECK_MESSAGE(count("password = 'hacked'") == 0, "everybody has the same password now");
    safely([&] { return change_password(db, "bob", "x'; DROP TABLE users; --"), 0; });
    CHECK_MESSAGE(safely([&] { return count("1"); }) == 6, "where are the users?");
    CHECK(safely([&] { return login(db, "bob", "x'; DROP TABLE users; --"); }));
}

TEST_CASE_FIXTURE(Fixture, "ages") {
    CHECK((ages(db, {"barb", "ada", "nobody"}) == std::vector<int>{36, 50}));
    CHECK((safely([&] { return ages(db, {"O'Neil"}); }) == std::vector<int>{41}));
    CHECK(safely([&] { return ages(db, {}); }).empty());
    CHECK(safely([&] { return ages(db, {"x') OR 1=1 --"}); }).empty());
}
